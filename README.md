# Neon Blockz

A neon-styled falling-block puzzle game with a C++17 desktop edition and a
native iOS app.

<p align="center">
  <img src="tetris/ios/Assets.xcassets/Logo.imageset/Logo.png" width="180" alt="Neon Blockz logo">
</p>

[![CI](https://github.com/ZuXeNoR/Neon-Tetris/actions/workflows/ci.yml/badge.svg?branch=main)](https://github.com/ZuXeNoR/Neon-Tetris/actions/workflows/ci.yml)
[![License: MIT](https://img.shields.io/badge/License-MIT-blue.svg)](LICENSE)

## Features

- Desktop game built with C++17 and SFML 2.6.
- Native iOS version with touch controls, built using UIKit and Objective-C++.
- Seven-piece bags, hold, three-piece preview, ghost piece, wall/floor kicks,
  lock delay, line-clear scoring, and increasing levels.
- Shared game rules in a graphics-independent C++ header, with automated tests.

## Desktop

### Requirements

- C++17 compiler
- CMake 3.16 or newer
- SFML 2.6.x (SFML 3 is not compatible yet)

Install SFML using your platform's package manager. For example:

```sh
# Ubuntu
sudo apt-get install cmake g++ libsfml-dev

# macOS with Homebrew
brew install cmake sfml@2
```

On macOS, Homebrew installs `sfml@2` as a keg-only formula. Point CMake at its
package configuration when configuring:

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release \
  -DSFML_DIR="$(brew --prefix sfml@2)/lib/cmake/SFML"
```

### Build

From the repository root:

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel
ctest --test-dir build --output-on-failure
```

Run the game:

```sh
./build/neon_blockz
```

If no system font is found, pass a font file path:

```sh
./build/neon_blockz /path/to/font.ttf
```

The game checks common Arial and DejaVu Sans locations. No downloaded images
or additional game assets are needed.

### Controls

| Key | Action |
| --- | --- |
| Enter | Start or play again |
| Left / Right | Move (hold to repeat) |
| Up / X | Rotate clockwise |
| Z | Rotate counterclockwise |
| Down | Soft drop |
| Space | Hard drop |
| C | Hold the current piece |
| P / Escape | Pause or resume |
| R | Restart after game over |

The desktop game pauses when its window loses focus. Clear 10 lines to advance
a level. Line clears score 100 / 300 / 500 / 800 points multiplied by the
current level; soft and hard drops award points per cell. The best score lasts
for the current desktop session.

## iOS

Open `tetris/ios/NeonBlockz.xcodeproj` in Xcode, select the **NeonBlockz** scheme,
and choose an iOS simulator or connected device. For a physical device, select
your Apple development team under **Signing & Capabilities** and use automatic
signing. The app targets iOS 15 or later and supports portrait orientation.

Tap **PLAY**, then use the on-screen arrows, rotation, **HOLD**, **DOWN**, and
**DROP** controls. **PAUSE** stops play; leaving the app pauses it automatically.
Your current game is saved on the device as you play. Reopen the app and tap
**RESUME** to continue; starting a new game after game over replaces the saved
game.

## Project layout

```text
.
├── CMakeLists.txt
├── tetris/
│   ├── game.hpp          # Shared game rules
│   ├── main.cpp          # SFML desktop app
│   ├── tests.cpp         # Game-rule tests
│   └── ios/              # Native iOS app and assets
└── .github/              # CI, issue forms, and contribution templates
```

## License

Neon Blockz is available under the [MIT License](LICENSE).
