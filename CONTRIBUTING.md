# Contributing

Contributions, bug reports, and suggestions are welcome.

## Development Setup

### Prerequisites
- A C++17 compiler (`g++`, Clang, or MSVC)
- [CMake](https://cmake.org/) 3.16 or later
- [Ninja](https://ninja-build.org/) (recommended) or Make
- [Qt 6](https://www.qt.io/) (`Widgets` module) — required only when building with `-DBUILD_GUI=ON`

### Building Locally

**CLI only (no Qt required):**
```powershell
cmake -S . -B build-cli -G Ninja
cmake --build build-cli
```

**CLI + Qt 6 Desktop GUI:**
```powershell
cmake -S . -B build-gui -G Ninja -DBUILD_GUI=ON
cmake --build build-gui
```

## Guidelines
1. Keep the core compression engine (`include/HuffmanCompressor.h`) and GUI (`gui/`) decoupled.
2. Follow the formatting rules in `.editorconfig` (4-space indentation, UTF-8, LF/CRLF consistency).
3. Verify both CLI (`BUILD_GUI=OFF`) and GUI (`BUILD_GUI=ON`) builds and test a compress/decompress roundtrip before opening a pull request.
