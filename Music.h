#pragma once
#include <Arduino.h>
#include <math.h>
#include "SynthConfig.h"

/**
 * @file Music.h
 * @brief Music-related math utilities for MIDI note, frequency, and phase increment conversions.
 *
 * These helpers are defined as `static inline` so they can live entirely in the header:
 * - Avoids needing a separate .cpp file for tiny functions.
 * - Allows the compiler to inline them for performance (critical in audio ISR code).
 *
 * They are *pure functions* (no side effects) and safe to call from ISR or main loop.
 */

/**
 * @brief Map a float value from one range to another.
 *
 * Equivalent to Arduino's map() but works with floats instead of integers.
 *
 * @param x        Input value.
 * @param in_min   Minimum value of input range.
 * @param in_max   Maximum value of input range.
 * @param out_min  Minimum value of output range.
 * @param out_max  Maximum value of output range.
 * @return         Mapped value in the output range.
 */
static inline float mapf(float x, float in_min, float in_max, float out_min, float out_max) {
  return (x - in_min) * (out_max - out_min) / (in_max - in_min) + out_min;
}

/**
 * @brief Convert a MIDI note number to its frequency in Hertz.
 *
 * Formula: f = 440 * 2^((midi - 69)/12)
 * - MIDI note 69 = A4 = 440 Hz
 * - 12 semitones per octave
 *
 * @param midi   MIDI note number (e.g., 69 for A4).
 * @return       Frequency in Hz as float.
 */
static inline float midiToFreq(float midi) {
  return 440.0f * powf(2.0f, (midi - 69.0f) / 12.0f);
}

/**
 * @brief Convert frequency in Hz to a DDS phase increment value.
 *
 * Direct Digital Synthesis (DDS) uses a phase accumulator that increments
 * by a fixed amount each sample. The top bits of the accumulator index into
 * a waveform lookup table.
 *
 * Formula: phaseIncr = freq * (2^32 / SAMPLE_RATE)
 *
 * - `2^32` represents the full cycle range of the 32-bit phase accumulator.
 * - Clamped to [1, 2^32 - 1] to avoid underflow/overflow.
 *
 * @param freq   Frequency in Hz.
 * @return       32-bit phase increment value.
 */
static inline uint32_t freqToPhaseIncr(float freq) {
  double incr = (double)freq * (4294967296.0 / (double)SAMPLE_RATE); // 2^32 = 4294967296
  if (incr < 1.0) incr = 1.0;
  if (incr > 4294967295.0) incr = 4294967295.0;
  return (uint32_t)incr;
}
