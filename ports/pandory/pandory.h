// Pandory DX additions to Commander Genius: cabinet keys, screen placement, sound device, diagnostics.
#pragma once

#include <SDL.h>
#include "pandory_keys.h"
#include "pandory_scale.h"

namespace pdx {

void startup();                                   // crash note, version and switches in the log
void logRenderer(SDL_Renderer *renderer);
void logDisplay(const Placement &p, int outW, int outH, int gameW, int gameH);
int  openAudio(int freq, Uint16 format, int channels, int chunk, int allowed);   // 0 or -1
// One main loop pass: logic ticks run, and the time spent in logic, drawing and waiting (ms).
void profile(int ticks, float logicMs, float drawMs, float waitMs);

#ifdef CG_TEST
// PC test build only: scripted cabinet keys, a state probe and screenshots
void testInput();
void testPlayer(int player, int x, int y, int ammo);
bool testKillOnSave();   // CG_TEST_KILL=n: true at the n-th quicksave, to kill the player right then
void testShot(SDL_Renderer *renderer);
#endif

}
