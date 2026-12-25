// The cabinet's Start keys. Pure code: no SDL, so tests/unit_test.cpp can check it.
// Start (keyboard 1, player 2: 2) opens/closes the menu when it is RELEASED; holding Start and
// pressing button 4 (D, player 2: N) quits the program.
#pragma once

namespace pdx {

// SDL scancodes of the cabinet keys
enum { SC_START1 = 30, SC_START2 = 31, SC_BUTTON4_P1 = 7 /*D*/, SC_BUTTON4_P2 = 17 /*N*/ };

enum class StartAct { PASS, SWALLOW, MENU, QUIT };

struct StartKeys
{
    bool held[2] = {false, false};
    bool used[2] = {false, false};

    // Returns what to do with this key event. player receives the player of a MENU action.
    StartAct key(int scancode, bool down, int &player)
    {
        const int start = scancode == SC_START1 ? 0 : scancode == SC_START2 ? 1 : -1;
        if (start >= 0)
        {
            player = start;
            if (down)
            {
                if (!held[start]) { held[start] = true; used[start] = false; }
                return StartAct::SWALLOW;
            }
            const bool tap = held[start] && !used[start];
            held[start] = false;
            return tap ? StartAct::MENU : StartAct::SWALLOW;
        }
        if (down)
        {
            const int p = scancode == SC_BUTTON4_P1 ? 0 : scancode == SC_BUTTON4_P2 ? 1 : -1;
            if (p >= 0 && held[p]) { used[p] = true; player = p; return StartAct::QUIT; }
        }
        return StartAct::PASS;
    }
};

}
