#ifndef PIXAQ_MODE_CTL_H
#define PIXAQ_MODE_CTL_H
// ---------------------------------------------------------------------------
// mode_ctl.h — what decides between the tank and the Christmas tree, kept free
// of any hardware so it can be tested on a PC: the two modes, clamping of what
// comes back out of NVS, and the BOOT button's short / long press.
// ---------------------------------------------------------------------------
#include <Arduino.h>
#include "tree.h"

enum : uint8_t { MODE_TANK = 0, MODE_TREE = 1 };

// NVS can hold anything (an older build, a corrupt sector): fall back to the tank
inline uint8_t clampMode(uint8_t m) { return m == MODE_TREE ? MODE_TREE : MODE_TANK; }
inline uint8_t clampTheme(uint8_t t) { return t < TT_COUNT ? t : TT_MULTI; }

// The BOOT button (GPIO0, active low). update() once a frame with whether it is
// down; it returns 1 for a short press (on release, 30..600 ms held), 2 for a
// long press (once, as it reaches 1000 ms held - releasing it after that is not
// a short press), else 0. A level has to hold for 30 ms to count, which is the
// debounce.
struct ButtonFSM {
  static const uint32_t DEBOUNCE_MS = 30, SHORT_MAX_MS = 600, LONG_MS = 1000;
  bool raw = false, stable = false, longFired = false;
  uint32_t rawSince = 0, pressStart = 0;

  uint8_t update(bool pressed, uint32_t now) {
    if (pressed != raw) { raw = pressed; rawSince = now; }
    if (raw != stable && now - rawSince >= DEBOUNCE_MS) {
      stable = raw;
      if (stable) {
        pressStart = rawSince;
        longFired = false;
      } else if (!longFired) {
        const uint32_t held = rawSince - pressStart;
        if (held >= DEBOUNCE_MS && held < SHORT_MAX_MS) return 1;
      }
    }
    if (stable && !longFired && now - pressStart >= LONG_MS) {
      longFired = true;
      return 2;
    }
    return 0;
  }
};

#endif // PIXAQ_MODE_CTL_H
