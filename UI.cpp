#include "UI.h"
#include "SynthConfig.h"
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SH110X.h>

/**
 * @file UI.cpp
 * @brief Minimal UI layer for the SH1106 128×64 OLED.
 *
 * Responsibilities:
 *  - Initialize I²C and the display controller.
 *  - Render the current synth state (root frequency, note, intervals).
 *  - Keep all drawing code in one place so the main loop stays clean.
 *
 * Performance notes:
 *  - We redraw the full screen each frame for simplicity. At ~60 FPS (delay ~15 ms)
 *    this is fine for a 128×64 monochrome buffer on ESP32.
 *  - If you later add animations/heavier widgets, consider partial updates.
 */

// -----------------------------------------------------------------------------
// Local display instance
// -----------------------------------------------------------------------------

// SH1106: 128×64 pixels; reset pin = -1 (shared reset not used)
static Adafruit_SH1106G display(128, 64, &Wire, -1);

// -----------------------------------------------------------------------------
// Graphics assets
// -----------------------------------------------------------------------------

// 8×8 pixel music note icon (white on black).
// Centered around top-left at (x,y). Fits the text baseline in our layout.
static const unsigned char PROGMEM noteBitmap[] = {
  0b00000110,
  0b00000110,
  0b00000110,
  0b00000110,
  0b00000110,
  0b00111110,
  0b01111110,
  0b00111100
};

// -----------------------------------------------------------------------------
// Internal helpers
// -----------------------------------------------------------------------------

/**
 * @brief Draw the note icon and the root note label (e.g., "A4"),
 *        and indicate active intervals ("3rd", "5th").
 *
 * Layout:
 *   [♪]  C4        3rd 5th
 *    ^   ^          ^
 *    |   root       interval indicators (shown only if active)
 *
 * @param noteName  Root note label (C, C#, D, ...)
 * @param octave    Octave number (e.g., 4 for middle C octave)
 * @param add3rd    Whether the third is active (button pressed)
 * @param add5th    Whether the fifth is active (button pressed)
 * @param min3rd    Whether the third is dropped half step (button pressed)
 */
static void drawNoteWithIcon(const char* noteName, int octave, bool add3rd, bool add5th, bool min3rd) {
  // Icon position chosen to align with other UI elements on a 64 px tall screen.
  const int xIcon = 0;
  const int yIcon = 40;

  // Draw the 8×8 note icon
  display.drawBitmap(xIcon, yIcon, noteBitmap, 8, 8, SH110X_WHITE);

  // Text sits 2px to the right of the icon.
  const int xText = xIcon + 8 + 2;
  const int yText = yIcon;

  // Root note label (e.g., "A4")
  display.setCursor(xText, yText);
  display.print(noteName);
  display.print(octave);

  // Simple interval flags at a fixed column so they don't jump around
  display.setCursor(80, yText);
  if (add3rd && min3rd) display.print("3min ");
  if (add3rd && !min3rd) display.print("3rd ");
  if (add5th) display.print("5th");
}

// -----------------------------------------------------------------------------
// Public API
// -----------------------------------------------------------------------------

/**
 * @brief Initialize I²C and the SH1106 display.
 *
 * - Uses pins from SynthConfig.h (I2C_SDA/I2C_SCL).
 * - Keeps I²C at 100 kHz by default for robustness; you can bump
 *   to 400 kHz once the wiring is proven solid.
 * - Clears the buffer and pushes a blank frame so the screen starts clean.
 */
void uiInit() {
  Wire.begin(I2C_SDA, I2C_SCL);
  Wire.setClock(100000); // Safe default; increase to 400000 if needed.

  if (!display.begin(I2C_ADDR, true)) {
    // If the display isn't found, halt here. In products, prefer a visible error.
    while (1) {}
  }

  display.clearDisplay();
  display.display();
}

/**
 * @brief Render the current synthesizer state.
 *
 * @param freqRoot        Root note frequency in Hz (displayed with 0.1 precision)
 * @param midiNote        Root MIDI note (used for position bar)
 * @param noteName        Root note name string ("C", "C#", ...)
 * @param octave          Root note octave number
 * @param pressedThird    Whether the 3rd interval is active
 * @param pressedFifth    Whether the 5th interval is active
 * @param pressedThirdMin Whether the 3rd interval is dropped half step
 */
void uiRender(float freqRoot, int midiNote, const char* noteName, int octave,
              bool pressedThird, bool pressedFifth, bool pressedThirdMin) {
  // Start a new frame
  display.clearDisplay();
  display.setTextColor(SH110X_WHITE);

  // ---- Title ----
  display.setTextSize(1);
  display.setCursor(0, 0);
  display.println("POC SYNTH");

  // ---- Frequency readout (root) ----
  // Big enough to be readable; one decimal place is a good balance.
  display.setTextSize(2);
  display.setCursor(0, 14);
  display.print(freqRoot, 1);
  display.println(" Hz");

  // ---- Note + interval indicators ----
  display.setTextSize(1);
  drawNoteWithIcon(noteName, octave, pressedThird, pressedFifth, pressedThirdMin);

  // ---- Position bar (visualizes MIDI range position) ----
  // Maps MIDI_MIN..MIDI_MAX → 0..BAR_W
  int pos = (int)map((long)midiNote, (long)MIDI_MIN, (long)MIDI_MAX, 0L, (long)BAR_W);
  display.drawRect(BAR_X, BAR_Y, BAR_W, BAR_H, SH110X_WHITE);
  display.fillRect(BAR_X, BAR_Y, pos, BAR_H, SH110X_WHITE);

  // Push the frame to the display
  display.display();
}
