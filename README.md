# Coil Clash

2026 Programming (I) Final C/C++ Assignment

## Getting started

Extract the Windows bundle and run CoilClash.exe beside the assets folder.
In the source checkout, run `build.bat`, then open `build/CoilClash.exe`.

## LAN duel

1. On the first PC, choose **Host Game**, set the board size and target, then
   press Enter. Leave the preview open and share the displayed IPv4 address
   on the network both players use.
2. On the second PC, choose **Join Game**, type that address and press Enter.
   The game uses TCP port 27015. For two windows on one PC, use 127.0.0.1.
3. Both players press Enter in the preview to toggle Ready. The host can
   press E to edit settings. Confirming a new map clears both Ready votes.
4. After the countdown, use WASD or the arrow keys on either PC.
   The host controls P1 and the guest controls P2. Only the host runs the
   simulation. The guest receives 20 full snapshots per second.
5. Both players can select Rematch to draw a fresh map and ready up again.
   Esc leaves the preview or opens the in-game exit menu. A disconnect or
   five seconds without a valid message returns you to the main menu.

## Local duel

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
