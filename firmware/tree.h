#ifndef PIXAQ_TREE_H
#define PIXAQ_TREE_H
// ---------------------------------------------------------------------------
// tree.h — the Christmas tree mode: a 3D particle tree that grows up out of a
// ring of light on the floor, then turns slowly, with strings of lights, baubles,
// a star on top and snow. Drawn straight into FB (gfx.h), the whole frame every
// frame, additively on black so it floats inside the prism.
// ---------------------------------------------------------------------------
#include <Arduino.h>

enum : uint8_t { TT_MULTI = 0, TT_ICE = 1, TT_GOLD = 2, TT_COUNT = 3 };

void        treeInit();                    // lay out the particles, once
void        treeStart();                   // play the growing-up from the start
void        treeStep(float dt);
void        treeDraw();                    // clear FB, draw a frame, fbDirtyAll()
void        treeSetTheme(uint8_t t);       // out of range -> TT_MULTI
uint8_t     treeTheme();
// Auto: the theme moves on by itself every 15 s, with a 2 s crossfade. On by
// default; treeSetTheme() restarts the 15 s, it does not turn auto off.
void        treeSetAuto(bool on);
bool        treeAuto();

// for the host tests: fireworks in the air on one side of the tree (0 left,
// 1 right), and how many have gone up since treeInit()
int         treeFwActive(int side);
uint32_t    treeFwLaunches();
void        treeFwLastBurst(float& x, float& y, float& r);   // the last one's aim and radius
const char* treeThemeName(uint8_t t);      // "MULTI" / "ICE" / "GOLD"
int         treeThemeParse(const char* s); // case-insensitive; -1 if unknown
float       treeGrowth();                  // 0..1

#endif // PIXAQ_TREE_H
