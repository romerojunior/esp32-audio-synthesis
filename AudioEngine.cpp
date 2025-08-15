#include "AudioEngine.h"
#include "Music.h"

namespace AudioEngine {

// ============================================================================
// Internal State
// ============================================================================

// 8-bit sine wave lookup table (0..255)
// - Values are centered at 128 (mid-scale), so 128 = silence/DC.
// - Used by DDS to generate the waveform.
static uint8_t s_sine[256];

// DDS phase accumulators for each voice (root, third, fifth).
// - 0 = root note
// - 1 = third interval (major/minor)
// - 2 = fifth interval
static volatile uint32_t s_phaseAcc[3]  = {0,0,0};

// DDS phase increments for each voice, computed from frequency.
static volatile uint32_t s_phaseIncr[3] = {0,0,0};

// Bit mask indicating which voices are active:
// bit0 = root, bit1 = third, bit2 = fifth
// Root is always considered ON internally, even if not in the mask.
static volatile uint8_t  s_activeMask   = 0x01;

// Global mute flag (true = silence output)
static volatile bool     s_muted        = false;

// Hardware timer used for precise sample rate ISR calls
static hw_timer_t*   s_timer   = nullptr;

// Mutex for synchronizing access between ISR and main loop
static portMUX_TYPE  s_timerMux = portMUX_INITIALIZER_UNLOCKED;

// ============================================================================
// Internal Helpers
// ============================================================================

/**
 * @brief Precompute a 256-sample sine wave table.
 *
 * This is called once during init() and stored in s_sine[].
 * Values are 0..255 with midpoint at 128 for easy signed mixing.
 */
static void buildSine() {
  for (int i = 0; i < 256; ++i) {
    float s = sinf(2.0f * PI * (float)i / 256.0f);
    int v = (int)lroundf(128.0f + 127.0f * s);
    if (v < 0) v = 0;
    if (v > 255) v = 255;
    s_sine[i] = (uint8_t)v;
  }
}

/**
 * @brief Audio ISR - runs at SAMPLE_RATE Hz.
 *
 * This is called by the hardware timer and:
 * 1. Increments phase accumulators for active voices.
 * 2. Looks up each voice's sample in the sine table.
 * 3. Mixes active voices by averaging their signed values.
 * 4. Converts back to unsigned (0..255) and writes to DAC.
 *
 * Output scaling:
 * - Voices are mixed in signed form (-128..+127), then averaged to prevent clipping.
 */
static void IRAM_ATTR onSample() {
  uint8_t sample = 128; // default mid-scale (silence)

  if (!s_muted) {
    int sum = 0;   // signed mix accumulator
    int count = 0; // number of active voices

    // --- Root voice (always on) ---
    s_phaseAcc[0] += s_phaseIncr[0];
    uint8_t idx0 = (uint8_t)(s_phaseAcc[0] >> 24);
    sum += (int)s_sine[idx0] - 128;
    count++;

    // --- Third ---
    if (s_activeMask & 0x02) {
      s_phaseAcc[1] += s_phaseIncr[1];
      uint8_t idx1 = (uint8_t)(s_phaseAcc[1] >> 24);
      sum += (int)s_sine[idx1] - 128;
      count++;
    }

    // --- Fifth ---
    if (s_activeMask & 0x04) {
      s_phaseAcc[2] += s_phaseIncr[2];
      uint8_t idx2 = (uint8_t)(s_phaseAcc[2] >> 24);
      sum += (int)s_sine[idx2] - 128;
      count++;
    }

    // Average the mixed value to keep output within safe range
    int mixed = (count > 0) ? (sum / count) : 0;

    // Convert back to unsigned and clamp to [0, 255]
    int out = mixed + 128;
    if (out < 0) out = 0;
    if (out > 255) out = 255;
    sample = (uint8_t)out;
  }

  // Output the sample to the ESP32 DAC (8-bit)
  dacWrite(PIN_DAC, sample);
}

// ============================================================================
// Public API
// ============================================================================

/**
 * @brief Initialize the audio engine.
 *
 * - Builds the sine wave table.
 * - Configures the hardware timer for SAMPLE_RATE interrupts.
 * - Attaches the audio ISR (onSample).
 */
void init() {
  buildSine();

  // Set timer tick to 1 MHz so alarm values are in microseconds.
  // ESP32 Arduino v3 API: timerBegin(frequencyHz)
  s_timer = timerBegin(1000000);

  // Attach ISR
  timerAttachInterrupt(s_timer, &onSample);

  // Set timer alarm period for the target sample rate.
  uint64_t period_us = 1000000ULL / SAMPLE_RATE;
  if (period_us == 0) period_us = 1;

  // Enable repeating alarm (0 = unlimited reloads)
  timerAlarm(s_timer, period_us, true, 0);
}

/**
 * @brief Mute or unmute the audio output.
 *
 * Thread-safe: protects shared variable with portENTER_CRITICAL().
 *
 * @param muted  true = silence output, false = resume audio
 */
void setMuted(bool muted) {
  portENTER_CRITICAL(&s_timerMux);
  s_muted = muted;
  portEXIT_CRITICAL(&s_timerMux);
}

/**
 * @brief Update the DDS frequencies and which voices are active.
 *
 * Called from the main loop whenever the root/third/fifth notes change.
 *
 * Thread-safe: updates are done inside a critical section so the ISR
 * never reads inconsistent data.
 *
 * @param freqRoot   Frequency of root note in Hz
 * @param freqThird  Frequency of third interval in Hz
 * @param freqFifth  Frequency of fifth interval in Hz
 * @param activeMask Bits: bit1=third, bit2=fifth (root is always ON)
 */
void updateFrequencies(float freqRoot, float freqThird, float freqFifth, uint8_t activeMask) {
  portENTER_CRITICAL(&s_timerMux);

  // Root always gets updated
  s_phaseIncr[0] = freqToPhaseIncr(freqRoot);

  // Only update third/fifth if they are active
  if (activeMask & 0x02) s_phaseIncr[1] = freqToPhaseIncr(freqThird);
  if (activeMask & 0x04) s_phaseIncr[2] = freqToPhaseIncr(freqFifth);

  // Root always active internally
  s_activeMask = (uint8_t)(0x01 | (activeMask & 0x06));

  portEXIT_CRITICAL(&s_timerMux);
}

} // namespace AudioEngine
