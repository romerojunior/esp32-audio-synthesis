#include <Arduino.h>
#include "SynthConfig.h"
#include "Music.h"
#include "Input.h"
#include "AudioEngine.h"
#include "UI.h"

// Median-of-5 read to reject spikes from the ADC
// only required because we're reading the input from a potentiometer, which can be unstable.
static int readPotMedian5() {
  int a[5];
  a[0] = analogRead(POT_PIN);
  a[1] = analogRead(POT_PIN);
  a[2] = analogRead(POT_PIN);
  a[3] = analogRead(POT_PIN);
  a[4] = analogRead(POT_PIN);
  // tiny insertion sort (5 elems)
  for (int i = 1; i < 5; ++i) {
    int key = a[i], j = i - 1;
    while (j >= 0 && a[j] > key) { a[j+1] = a[j]; --j; }
    a[j+1] = key;
  }
  return a[2]; // median
}

// Hysteresis helper to stabilize note label
static int s_currentMidi = (int)MIDI_MIN;

static int quantizeMidiWithHysteresis(float midiCont, float margin = 0.05f) {
  float lowerEdge = (float)s_currentMidi - 0.5f + margin;
  float upperEdge = (float)s_currentMidi + 0.5f - margin;

  if (midiCont < lowerEdge) {
    s_currentMidi = (int)floorf(midiCont + 0.5f); // move down
  } else if (midiCont > upperEdge) {
    s_currentMidi = (int)floorf(midiCont + 0.5f); // move up
  }
  if (s_currentMidi < (int)MIDI_MIN) s_currentMidi = (int)MIDI_MIN;
  if (s_currentMidi > (int)MIDI_MAX) s_currentMidi = (int)MIDI_MAX;
  return s_currentMidi;
}

void setup() {
  // ADC
  analogReadResolution(12);                       // 0..4095
  analogSetPinAttenuation(POT_PIN, ADC_11db);     // ~0..3.3V full scale

  // Buttons
  initButtons();

  // UI
  uiInit();

  // Audio
  AudioEngine::init();
  AudioEngine::setMuted(false);
}

void loop() {
  // ----- Read & smooth the potentiometer -----
  int raw = readPotMedian5(); // median filter
  static float filt = raw;
  filt = 0.90f * filt + 0.10f * raw; // smoothing

  // Map to continuous MIDI range
  float midiCont = mapf(filt, 0.0f, 4095.0f, MIDI_MIN, MIDI_MAX);
  if (midiCont < MIDI_MIN) midiCont = MIDI_MIN;
  if (midiCont > MIDI_MAX) midiCont = MIDI_MAX;

  // Quantize to nearest semitone
  int midiNote = quantizeMidiWithHysteresis(midiCont, 0.12f); // try 0.10–0.15
  // if (midiNote < (int)MIDI_MIN) midiNote = (int)MIDI_MIN;
  // if (midiNote > (int)MIDI_MAX) midiNote = (int)MIDI_MAX;

  float freqRoot = midiToFreq((float)midiNote);

  // ----- Buttons -----
  bool pressedThird = false, pressedFifth = false, pressedThirdMin = false;
  readButtons(pressedThird, pressedFifth, pressedThirdMin);

  // Compute interval notes
  int midiThird = midiNote + THIRD_SEMITONES;
  if (pressedThirdMin) midiThird = midiNote + THIRD_SEMITONES - 1;
  if (midiThird > (int)MIDI_MAX) midiThird = (int)MIDI_MAX;
  int midiFifth = midiNote + FIFTH_SEMITONES;
  if (midiFifth > (int)MIDI_MAX) midiFifth = (int)MIDI_MAX;

  float freqThird = midiToFreq((float)midiThird);
  float freqFifth = midiToFreq((float)midiFifth);

  // Active mask for voices (root forced on in engine)
  uint8_t mask = 0;
  if (pressedThird) mask |= 0x02;
  if (pressedFifth) mask |= 0x04;

  // Update engine (atomic inside)
  AudioEngine::updateFrequencies(freqRoot, freqThird, freqFifth, mask);

  // UI labels for the root
  int noteClass = midiNote % 12;
  int octave    = (midiNote / 12) - 1;
  const char* noteName = NOTE_NAMES[noteClass];

  uiRender(freqRoot, midiNote, noteName, octave, pressedThird, pressedFifth, pressedThirdMin);

  delay(15);
}
