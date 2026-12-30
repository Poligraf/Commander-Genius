Commander Genius for Pandory DX (Commander Keen 1-6 and Keen Dreams)
Upstream: https://github.com/gerstrong/Commander-Genius (v3.6.4)

YOUR GAMES
  Put one folder per game in  <card>/pandory/cgenius/games/  , for example
  games/keen1/ , games/keen4/ , games/keen5/ . No game files are included.
  Coming from the older Pandory package? Your game folders are in
  pandory/CGenius-package/home/.CommanderGenius/games/ : move them to
  pandory/cgenius/games/ . Old saves are not read by this version's folder
  unless you also move .CommanderGenius/save to pandory/cgenius/save (untested).

PICKING A GAME
  Up / Down choose the game, A starts it. Left / Right reach the buttons
  around the list (x = leave, O = settings).

QUICKSAVE
  E saves, F loads. Nothing is saved while Keen is dying. A quicksave made by
  an older copy of this package at that moment stays broken when loaded:
  press E again in a level to replace it.

CONTROLS (player 1 / player 2)
  Arrows / Home End PageUp PageDown   move, move in menus
  A / K       jump, choose in menus
  B / L       pogo                 (Keen Dreams: throw flower power)
  C / M       shoot                (Keen Dreams: throw flower power)
  D / N       run                  (Keen Dreams: nothing)
  E / O       quicksave            (Keen Dreams: nothing)
  F / P       quickload            (Keen Dreams: nothing)
  Select I/9  status screen (needs a Select button; without one there is no
              other button for it)
  Start 1/2   open and close the menu (save, load, options, Quit)
  Hold Start + button 4 (D / N)     quit at once, without saving

SOUND
  The volume knob may not act on this program; see the log line "volume:".

PICTURE
  Whole-number scaling: 640x480 is 2x, 1280x720 is 3x. It can be changed in
  the Display menu, or with CG_SCALE=integer|fit|stretch in the launcher.

FILES IT WRITES (in this folder)
  cgenius.cfg  settings and buttons (delete to reset)
  games.cfg    the list of games
  save/        saved games
  cgenius.log  the log; an empty file named "nolog" here turns it off

libs/ holds SDL2_image for the Pandora Box DX 1.1, which does not have it.
Every other box uses its own. Leave the folder there.

Licence: GPL v2 (LICENSE.txt); libraries in licenses/.
Built with Linaro GCC 6.3.1 against the device's SDL 2.0.7.
