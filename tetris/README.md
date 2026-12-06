# Neon Tetris

## iPhone (Xcode)

Open `ios/NeonTetris.xcodeproj` in Xcode. Choose the **NeonTetris** scheme
and an iPhone simulator, then press Run.

To run on your iPhone:

1. Connect the iPhone to your Mac and select it as the run destination.
2. In the NeonTetris target's **Signing & Capabilities**, select your Apple
   development team and leave automatic signing enabled. Change the bundle
   identifier if Xcode says it is unavailable.
3. Follow Xcode's device setup prompts (including Developer Mode if required),
   then press Run.

The iPhone version targets iOS 15 or later, in portrait orientation. It shares
`game.hpp` with the desktop game; `ios/main.mm` is the Objective-C++ layer for
native drawing and touch controls. It does not need SFML or extra assets.

The iOS window is created by `SceneDelegate`, with its configuration registered
in `Info.plist`. Keep both when changing startup: current iOS SDKs require the
scene lifecycle. The bundled neon logo appears on the start screen and app icon;
its generation prompt is recorded in `ios/LOGO.md`.

Device smoke check after startup changes: cold-launch the app, verify the logo
and PLAY button appear, start a game, then background and reopen it to check pause.

Tap PLAY, then use the on-screen arrows, rotation, HOLD, DOWN and DROP buttons.
Hold an arrow or DOWN to repeat. PAUSE stops play, and leaving the app pauses
it automatically. This version includes the neon board, ghost, three previews,
hold, scoring and levels; desktop particles and session-best display remain
desktop-only. Progress resets when the app process closes.

If Xcode reports an out-of-date CoreSimulator framework, complete Xcode's
component setup and install a compatible iOS simulator runtime before using
the simulator.

## Desktop

A C++17 / SFML 2.6 arcade game. Neon blocks, ghost landing preview,
hold, three upcoming pieces, seven-piece bags, line-clear sparks and increasing speed.
Rotation includes simple wall/floor kicks and a short lock delay.

## Build and play

Open the root `CMakeLists.txt` in CLion, then run **neon_tetris**.
SFML 2.6 is already installed in `/opt/homebrew` on this machine.

From a terminal with CMake on PATH:

```sh
cmake -S . -B build
cmake --build build
ctest --test-dir build --output-on-failure
./build/neon_tetris
```

On another machine, install SFML **2.6** development libraries first.
The game looks for Arial on macOS/Windows or DejaVu Sans on Linux.
You can also pass a font explicitly: `./build/neon_tetris /path/to/font.ttf`.
No downloaded images or other assets are needed.

## Controls

| Key | Action |
| --- | --- |
| Enter | Start / play again |
| Left / Right | Move (hold to repeat) |
| Up / X | Rotate clockwise |
| Z | Rotate counterclockwise |
| Down | Soft drop |
| Space | Hard drop |
| C | Hold once per piece |
| P / Escape | Pause / resume |
| R | Restart after game over |

The game pauses when its window loses focus. Clear 10 lines to level up.
Single/double/triple/four-line clears award 100/300/500/800 points times the
current level; drops award 1/2 points per cell. Best score lasts for the session.

`game.hpp` contains the game rules without graphics dependencies;
`main.cpp` handles input and drawing; `tests.cpp` checks the core rules.
