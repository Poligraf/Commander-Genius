// Where the game picture goes on the screen (the GPU scales it). Pure code, unit-tested.
#pragma once

#include <string.h>

namespace pdx {

struct Placement
{
    int x, y, w, h;
    const char *mode;   // "integer", "fit" or "stretch"
    int factor;         // integer mode only
};

// wantInteger and aspX:aspY are the game's own menu settings; env is CG_SCALE (may be null).
inline Placement place(int outW, int outH, int gameW, int gameH,
                       bool wantInteger, int aspX, int aspY, const char *env)
{
    const int fw = outW / gameW, fh = outH / gameH;
    const int n = fw < fh ? fw : fh;
    bool stretch = aspX <= 0 || aspY <= 0;
    bool integer = wantInteger && !stretch && n >= 1 && !(n == 1 && gameH * 10 < outH * 6);
    if (env && !strcmp(env, "integer")) { integer = n >= 1; stretch = false; }
    if (env && !strcmp(env, "fit")) { integer = false; stretch = false; if (aspX <= 0 || aspY <= 0) { aspX = 4; aspY = 3; } }
    if (env && !strcmp(env, "stretch")) { integer = false; stretch = true; }

    Placement p = {0, 0, outW, outH, "stretch", 0};
    if (integer)
    {
        p.mode = "integer";
        p.factor = n;
        p.w = n * gameW;
        p.h = n * gameH;
    }
    else if (!stretch)
    {
        p.mode = "fit";
        p.w = outH * aspX / aspY;
        if (p.w > outW) { p.w = outW; p.h = outW * aspY / aspX; }
    }
    p.x = (outW - p.w) / 2;
    p.y = (outH - p.h) / 2;
    return p;
}

}
