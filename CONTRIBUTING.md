# Contributing

Bug reports, feature requests, and pull requests are welcome. For substantial
changes, open an issue first so the approach can be discussed before work begins.

## Build and test

The desktop game requires a C++17 compiler, CMake 3.16 or newer, and SFML 2.6.
From the repository root:

```sh
cmake -S . -B build
cmake --build build --parallel
ctest --test-dir build --output-on-failure
```

The iOS app can be opened from `tetris/ios/NeonTetris.xcodeproj` in Xcode.
See the root [README](README.md) for platform-specific setup and gameplay
instructions.

## Pull requests

- Keep changes focused and explain user-visible behavior in the pull request.
- Add or update tests when changing game rules.
- Run the relevant build and tests before submitting.
- Do not commit generated build products, Xcode user data, credentials, or
  machine-specific configuration.
- Follow the existing C++ style and keep documentation in sync with behavior.
