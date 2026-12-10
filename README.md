# Huffman File Compressor

A lossless file compression and decompression tool written in **C++17**, featuring both a standalone **command-line interface (CLI)** and an optional **Qt 6 Widgets desktop GUI** for Windows.

---

## Project Overview

Huffman File Compressor encodes and decodes arbitrary files at the byte level using canonical-style deterministic Huffman coding and stores compressed data in a custom `HUF1` binary container format.

The core compression engine lives in a single header (`include/HuffmanCompressor.h`) and is shared directly by both the CLI and the Qt 6 GUI. The GUI target is optional in CMake (`BUILD_GUI=OFF` by default), allowing the CLI to build with zero external dependencies.

---

## Features

- **Lossless Byte-Level Compression & Decompression** — Supports both text and binary files (e.g., `.txt`, `.pdf`, `.png`, etc.).
- **Custom `HUF1` Binary Format** — Embeds magic signature, original file size, and serialized Huffman tree for self-contained decompression.
- **Standalone CLI** — Fast command-line compression and decompression with no Qt dependency.
- **Qt 6 Widgets Desktop GUI (Optional)**:
  - Clean, minimal Windows interface.
  - Mode toggle for **Compress File** and **Decompress File**.
  - Native file dialogs for input selection and output destination.
  - Background processing via `QThread` so the UI stays responsive.
  - Indeterminate progress indicator and clear status feedback.
  - Displays original size, compressed size, compression ratio, and space saved (%).
  - Pre-execution path validation (missing files, identical input/output paths, invalid directories) and graceful error reporting.

---

## Technology Stack

- **Language:** C++17
- **Algorithm:** Static Huffman Coding (byte-level)
- **GUI Framework:** Qt 6 Widgets (optional)
- **Build System:** CMake (3.16+) & Ninja
- **Compiler / Toolchain:** MSYS2 MinGW64 (`g++`)

---

## Application Screenshots

### Main Window
![Main Window](assets/screenshots/main-window.png)

### Successful Compression
![Successful Compression](assets/screenshots/compression-success.png)

### Successful Decompression
![Successful Decompression](assets/screenshots/decompression-success.png)

---

## How Huffman Coding Works

Huffman coding is an entropy-encoding algorithm that assigns shorter bit sequences to frequently occurring bytes and longer bit sequences to less frequent bytes. Because no code is a prefix of another (prefix-free property), the bit stream can be decoded unambiguously.

### Compression Pipeline

```text
Input File
  → Frequency Counting (256-byte histogram)
  → Huffman Tree Construction (min-heap priority queue)
  → Code Generation (prefix-free binary codes)
  → Bit Packing (8 bits per output byte)
  → HUF1 File
```

### Decompression Pipeline

```text
HUF1 File
  → Header Validation ("HUF1", originalSize, treeSize)
  → Huffman Tree Deserialization
  → Bit Unpacking & Tree Traversal
  → Byte-Count Verification
  → Restored Original File
```

*Note: Byte-level Huffman coding depends heavily on the statistical distribution of bytes in the input. Files with repeated patterns (such as plain text, logs, or uncompressed documents) compress well, whereas already-compressed formats (e.g., `.zip`, `.jpg`, `.mp4`) or very small files may not shrink—and small files can become larger due to `HUF1` header and tree metadata overhead.*

---

## Project Architecture

```text
Compressor/
├── CMakeLists.txt              # Build configuration (BUILD_GUI option)
├── include/
│   └── HuffmanCompressor.h     # Core C++17 Huffman engine & HUF1 I/O
├── src/
│   └── main.cpp                # CLI entry point (compress / decompress)
├── gui/
│   ├── main_gui.cpp            # Qt 6 application entry point
│   ├── MainWindow.h / .cpp     # Qt 6 Widgets UI and state management
│   └── CompressionWorker.h/.cpp# QThread worker, path validation, cout guard
├── input/
│   └── input.txt               # Sample text input
├── assets/
│   └── screenshots/            # GUI screenshots
├── LICENSE
├── CHANGELOG.md
├── CONTRIBUTING.md
└── .editorconfig
```

- **Engine Decoupling:** `gui/CompressionWorker` invokes `huffman::compressFile()` and `huffman::decompressFile()` directly on a worker `QThread` and uses an exception-safe RAII `std::cout` redirect guard to surface engine diagnostics to the UI without modifying the core engine.

---

## `HUF1` File Format

Every `.huf` file produced by this compressor follows a little-endian binary layout:

| Offset | Size (Bytes) | Field | Description |
| :--- | :--- | :--- | :--- |
| `0` | `4` | Magic Signature | ASCII `"HUF1"` (`0x48 0x55 0x46 0x31`) |
| `4` | `8` | Original File Size | `uint64_t` (little-endian) byte count of the original file |
| `12` | `4` | Tree Size | `uint32_t` (little-endian) byte length of serialized tree (max `1024`) |
| `16` | `treeSize` | Serialized Tree | Pre-order traversal (`0` = internal node, `1` + `byte` = leaf node) |
| `16 + treeSize` | Variable | Encoded Payload | Bit-packed Huffman-encoded data (MSB-first per byte, zero-padded at EOF) |

---

## Installation Prerequisites (Windows / MSYS2 MinGW64)

1. Install [MSYS2](https://www.msys2.org/).
2. Open the **MSYS2 MinGW64** terminal and install the toolchain:
   ```bash
   pacman -S --needed mingw-w64-x86_64-gcc mingw-w64-x86_64-cmake mingw-w64-x86_64-ninja
   ```
3. *(Optional, for GUI)* Install Qt 6 Base (includes Qt 6 Widgets and `windeployqt6`):
   ```bash
   pacman -S --needed mingw-w64-x86_64-qt6-base
   ```
4. Add `C:\msys64\mingw64\bin` to your Windows `PATH` if building from PowerShell or Command Prompt.

---

## Building the CLI

`BUILD_GUI` is `OFF` by default, so the CLI builds without Qt:

```powershell
cmake -S . -B build-cli -G Ninja
cmake --build build-cli
```

Or compile directly with `g++`:

```powershell
g++ -std=c++17 -Iinclude src/main.cpp -o main.exe
```

---

## Building the Qt 6 GUI

Enable `BUILD_GUI=ON` when configuring CMake:

```powershell
cmake -S . -B build-gui -G Ninja -DBUILD_GUI=ON
cmake --build build-gui
```

### Deploying for Standalone Execution (Outside MSYS2)

To run `HuffmanCompressorGUI.exe` without `C:\msys64\mingw64\bin` in `PATH`, deploy Qt plugins and copy the required MinGW64 runtime DLLs into `build-gui\`:

```powershell
windeployqt6.exe .\build-gui\HuffmanCompressorGUI.exe
```

In an MSYS2 MinGW64 shell, copy the transitive MinGW64 DLLs (e.g., `libgcc_s_seh-1.dll`, `libstdc++-6.dll`, `libwinpthread-1.dll`, ICU, HarfBuzz, etc.) resolved by `ldd`:

```bash
ldd build-gui/HuffmanCompressorGUI.exe build-gui/*.dll build-gui/*/*.dll \
  | grep -io '/mingw64/bin/[^ ]*' | sort -u \
  | xargs -I{} cp -u '{}' build-gui/
```

---

## Running the Application

### GUI
```powershell
.\build-gui\HuffmanCompressorGUI.exe
```

### CLI
```powershell
.\build-cli\main.exe compress <input_file> <output_file.huf>
.\build-cli\main.exe decompress <input_file.huf> <output_file>
```

---

## Compression & Decompression Examples

```powershell
# Compress the included sample file
.\build-cli\main.exe compress input\input.txt sample.huf

# Decompress it back
.\build-cli\main.exe decompress sample.huf restored.txt
```

---

## Testing and Verification

Verified on Windows 11 (MSYS2 MinGW64, GCC 15.2.0, CMake 4.2.2, Ninja 1.13.2, Qt 6.10.1):

- **CLI (`BUILD_GUI=OFF`):** Built `build-cli\main.exe` without Qt and verified compress/decompress roundtrip on `input/input.txt` with matching SHA-256 hashes.
- **GUI (`BUILD_GUI=ON`):** Built `build-gui\HuffmanCompressorGUI.exe` and verified:
  - Text file compression and decompression with SHA-256 byte-for-byte match.
  - Binary PDF compression and decompression with SHA-256 byte-for-byte match.
  - Graceful error handling for missing input files, identical input/output paths, missing output directories, and invalid non-`HUF1` files.
  - Standalone DLL resolution via `ldd` outside the MSYS2 `PATH`.

---

## Sample Compression Results

The following results were directly observed using this implementation:

| File | Type | Original Size | Compressed Size | Ratio | Space Saved | Notes |
| :--- | :--- | :--- | :--- | :--- | :--- | :--- |
| `input/input.txt` | Plain Text | 233 B | 304 B | — | -30.5% | Small file; `HUF1` header + tree overhead exceeds payload savings |
| `gui_test_sample.pdf` | Test PDF | 3,131 B | 2,038 B | 1.54 : 1 | 34.9% | Generated test PDF with repeated stream data |
| `TUTORIAL11MATHS.pdf` | Real PDF | 6,030,438 B (5.75 MB) | 4,910,810 B (4.68 MB) | 1.23 : 1 | 18.6% | Observed in GUI screenshot |

---

## Limitations

- **In-Memory Processing:** Reads the entire input and encoded data into memory; not suited for multi-gigabyte files on memory-constrained systems.
- **Indeterminate Progress:** Because `huffman::compressFile` and `huffman::decompressFile` do not expose byte-level progress callbacks, the GUI displays an indeterminate busy indicator rather than a percentage.
- **Static Byte-Level Model:** Does not perform dictionary matching (LZ77/LZ78) or block-streaming, so compression ratios on already-compressed media will be minimal or negative.

---

## Future Improvements

- Streaming chunked I/O for large files with lower memory usage.
- Optional progress callback interface for deterministic percentage progress in the GUI.
- Drag-and-drop file support in the Qt 6 main window.
- Automated unit test suite (CTest) integrated into CMake.

---

## License & Acknowledgements

- **Project License:** This project's source code is licensed under the [MIT License](LICENSE).
- **Third-Party Dependencies:** The optional GUI uses **Qt 6** (`Qt6::Widgets`), which is a separate third-party framework licensed under its own terms (LGPLv3 / GPLv3 / Commercial) and is not covered by this repository's MIT License.
