#pragma once
#include <Arduino.h>

// ------------------ Pins & Display ------------------
constexpr int   POT_PIN   = 34;      // ADC1 pin (input-only)
constexpr float VREF      = 3.3f;
constexpr uint8_t I2C_ADDR = 0x3C;   // SH1106 I2C address (0x3C or 0x3D)

constexpr int I2C_SDA = 21;
constexpr int I2C_SCL = 22;

// Harmony buttons (active LOW with pull-ups)
constexpr int BTN_THIRD = 18;        // adds 3rd while pressed
constexpr int BTN_FIFTH = 19;        // adds 5th while pressed
constexpr int BTN_THIRD_MIN = 23;    // lowers the 3rd half step (minor) while pressed

// ------------------ Audio / DDS ------------------
constexpr uint8_t  PIN_DAC      = 25;     // DAC1 (GPIO25)
constexpr uint32_t SAMPLE_RATE  = 40000;  // 40 kHz ISR

// ------------------ Music scale mapping ------------------
// MIDI note numbers: A4 = 69 -> 440 Hz; C2 = 36; C6 = 84
constexpr float MIDI_MIN = 36.0f;    // C2
constexpr float MIDI_MAX = 84.0f;    // C6

// Intervals (semitones)
constexpr int THIRD_SEMITONES = 4;   // set to 3 for minor third
constexpr int FIFTH_SEMITONES = 7;

// UI
constexpr int BAR_X = 4;
constexpr int BAR_Y = 54;
constexpr int BAR_W = 120;
constexpr int BAR_H = 8;

// Note names
static const char* NOTE_NAMES[12] = {
  "C","C#","D","D#","E","F","F#","G","G#","A","A#","B"
};
