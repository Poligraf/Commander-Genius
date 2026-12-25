// g++ -std=c++14 -I.. unit_test.cpp -o /tmp/unit && /tmp/unit
#include "pandory_keys.h"
#include "pandory_scale.h"
#include <stdio.h>

using namespace pdx;
static int fails = 0;
#define CHECK(c) do { if (!(c)) { ++fails; printf("FAIL line %d: %s\n", __LINE__, #c); } } while (0)

static void keys()
{
    StartKeys k;
    int p = -1;
    // a tap: nothing at key-down, the menu at key-up
    CHECK(k.key(SC_START1, true, p) == StartAct::SWALLOW);
    CHECK(k.key(SC_START1, true, p) == StartAct::SWALLOW);   // key repeat
    CHECK(k.key(SC_START1, false, p) == StartAct::MENU && p == 0);
    CHECK(k.key(SC_START2, true, p) == StartAct::SWALLOW);
    CHECK(k.key(SC_START2, false, p) == StartAct::MENU && p == 1);
    // button 4 without Start is just button 4
    CHECK(k.key(SC_BUTTON4_P1, true, p) == StartAct::PASS);
    // Start pressed while button 4 is already held: no quit
    CHECK(k.key(SC_START1, true, p) == StartAct::SWALLOW);
    CHECK(k.key(SC_BUTTON4_P1, false, p) == StartAct::PASS);
    CHECK(k.key(SC_START1, false, p) == StartAct::MENU);
    // hold Start + button 4: quit, and no menu afterwards
    CHECK(k.key(SC_START1, true, p) == StartAct::SWALLOW);
    CHECK(k.key(SC_BUTTON4_P1, true, p) == StartAct::QUIT);
    CHECK(k.key(SC_START1, false, p) == StartAct::SWALLOW);
    CHECK(k.key(SC_START2, true, p) == StartAct::SWALLOW);
    CHECK(k.key(SC_BUTTON4_P1, true, p) == StartAct::PASS);  // the other player's button
    CHECK(k.key(SC_BUTTON4_P2, true, p) == StartAct::QUIT && p == 1);
    CHECK(k.key(SC_START2, false, p) == StartAct::SWALLOW);
    // a release that never had a press does nothing
    CHECK(k.key(SC_START1, false, p) == StartAct::SWALLOW);
}

static void expect(Placement p, const char *mode, int x, int y, int w, int h, int line)
{
    if (strcmp(p.mode, mode) || p.x != x || p.y != y || p.w != w || p.h != h)
    {
        ++fails;
        printf("FAIL line %d: %s %d,%d %dx%d\n", line, p.mode, p.x, p.y, p.w, p.h);
    }
}
#define PLACE(mode, x, y, w, h, ...) expect(place(__VA_ARGS__), mode, x, y, w, h, __LINE__)

static void scale()
{
    PLACE("integer", 0, 40, 640, 400, 640, 480, 320, 200, true, 4, 3, nullptr);
    PLACE("integer", 0, 0, 640, 480, 640, 480, 320, 240, true, 4, 3, nullptr);
    PLACE("integer", 160, 60, 960, 600, 1280, 720, 320, 200, true, 4, 3, nullptr);
    PLACE("integer", 160, 0, 960, 720, 1280, 720, 320, 240, true, 4, 3, nullptr);
    PLACE("fit", 0, 0, 640, 480, 640, 480, 320, 200, false, 4, 3, nullptr);
    PLACE("fit", 0, 0, 640, 480, 640, 480, 320, 200, true, 4, 3, "fit");
    PLACE("fit", 160, 0, 960, 720, 1280, 720, 320, 200, false, 4, 3, nullptr);
    PLACE("stretch", 0, 0, 640, 480, 640, 480, 320, 200, true, 0, 0, nullptr);
    PLACE("stretch", 0, 0, 1280, 720, 1280, 720, 320, 200, true, 4, 3, "stretch");
    // 1x would leave a small picture: fit instead
    PLACE("fit", 0, 0, 640, 480, 640, 480, 384, 224, true, 4, 3, nullptr);
    PLACE("integer", 128, 128, 384, 224, 640, 480, 384, 224, true, 4, 3, "integer");
}

int main()
{
    keys();
    scale();
    printf(fails ? "unit: %d FAILED\n" : "unit: all passed\n", fails);
    return fails != 0;
}
