#pragma once
#include <Arduino.h>
#include "SynthConfig.h"

namespace AudioEngine {

// Call once in setup()
void init();

// Mute/unmute all output
void setMuted(bool muted);

// Update the 3 voice frequencies and which voices are active
// activeMask bits: bit0 root (always considered ON here), bit1 third, bit2 fifth
void updateFrequencies(float freqRoot, float freqThird, float freqFifth, uint8_t activeMask);

} // namespace
