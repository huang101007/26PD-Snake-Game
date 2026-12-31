# Coil Clash

2026 Programming (I) Final C/C++ Assignment

## S3 local duel

Extract the Windows bundle and run CoilClash.exe beside the assets folder.
In the source checkout, run `build.bat`, then open `build/CoilClash.exe`.

Select Local Duel and edit width, height and target by typing or dragging.
Press Enter for a preview. P1 presses W and P2 presses Up to ready up.
After the countdown, P1 turns with WASD and P2 with the arrow keys.
Only apples score. Boxes grant speed, shorter length or a shield.
Head-on collisions hit both snakes even if only one moves. Each shield
blocks one hit. Hitting a body or tail hurts only the incoming snake.
Death costs one point (minimum zero). Respawn takes three seconds.
While flashing, snakes pass through opponents. Apples and boxes stay on the board
during both respawn protection (2s) and shield-break protection (1s).
Esc opens the exit menu while the duel continues. Play Again redraws the map
and requires both players to ready up again.

Classic accepts both control sets. Every pickup scores. Space pauses play.

## Development

Windows x64, MinGW-w64 g++ 15.2, C++17 and raylib 5.5.
Extract the [raylib MinGW archive](https://github.com/raysan5/raylib/releases/download/5.5/raylib-5.5_win64_mingw-w64.zip)
under build/ or set RAYLIB_SRC to the folder containing raylib.h.
Keep libraylib.a there or in the sibling lib folder. Put g++ on PATH.

Run test.bat core for headless simulation tests without raylib.
Run test.bat for both simulation and menu/input tests. Run build.bat for the game.
S3 extends the existing C++ codebase from fbd4495. Human three-match playtesting is pending.
