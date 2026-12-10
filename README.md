# Huffman File Compressor

A lossless file compression and decompression tool written in **C++17**, featuring a standalone **command-line interface (CLI)** and an optional **Qt 6 Widgets desktop GUI** for Windows.

---

## Project Overview

Huffman File Compressor encodes and decodes arbitrary files at the byte level using **deterministic byte-level Huffman coding** and stores compressed data in a custom `HUF1` binary container format.

The core compression engine lives in a single header ([`include/HuffmanCompressor.h`](include/HuffmanCompressor.h)) and is shared directly by both the CLI and the Qt 6 GUI. The GUI target is optional in CMake (`BUILD_GUI=OFF` by default), allowing the CLI to build with zero external dependencies.

---

## Features

- **Lossless Byte-Level Compression & Decompression** — Supports both text and binary files.
- **Deterministic Huffman Tree Construction** — Breaks equal-frequency ties using the subtree's minimum byte value (`minSymbol`).
- **Custom `HUF1` Binary Format** — Embeds magic signature, original file size, and serialized Huffman tree for self-contained decompression.
- **Standalone CLI** — Command-line compression and decompression with no Qt dependency.
- **Qt 6 Widgets Desktop GUI (Optional)**:
  - Clean, minimal Windows interface with **Compress File** and **Decompress File** modes.
  - Native file dialogs for input selection and output destination.
  - Background execution via `QThread` so the UI remains responsive.
  - Indeterminate progress indicator and clear status feedback.
  - Displays original size, compressed size, compression ratio, and space saved (%).
  - Pre-execution path validation (missing files, identical input/output paths, invalid directories) and graceful error reporting.

---

## Technology Stack

- **Language:** C++17
- **Algorithm:** Deterministic byte-level Huffman coding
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

Huffman coding assigns shorter bit sequences to frequently occurring byte values and longer bit sequences to less frequent bytes. Because no generated code is a prefix of another, the bit stream can be decoded unambiguously.

### Compression Pipeline

```text
Input File
  → Frequency Counting (256-byte histogram)
  → Huffman Tree Construction (min-heap priority queue, minSymbol tie-breaking)
  → Code Generation (prefix-free binary codes)
  → Bit Packing (8 bits per output byte, MSB-first)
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

### Compression Metrics Formulas

The GUI calculates compression statistics from the original and compressed byte counts as follows:

- **Compression Ratio:** $\text{Original Size} / \text{Compressed Size}$ (formatted as `X.XX : 1`, or `N/A` if either size is `0` bytes)
- **Space Saved (%):** $\left(1 - \frac{\text{Compressed Size}}{\text{Original Size}}\right) \times 100\%$ (or `0.0%` if either size is `0` bytes)

*Note: Byte-level Huffman coding depends on the frequency distribution of bytes in the input. Files with repeated patterns (such as plain text, logs, or uncompressed documents) compress well, whereas already-compressed formats (e.g., `.zip`, `.jpg`, `.mp4`) or very small files may grow due to `HUF1` header and tree metadata overhead.*

---

## Project Architecture

```text
Compressor/
├── CMakeLists.txt                   # Build configuration (BUILD_GUI option, OFF by default)
├── include/
│   ├── HuffmanCompressor.h          # Integrated C++17 Huffman engine & HUF1 I/O
│   ├── BitPacker.h                  # Earlier modular/experimental header
│   ├── Decoder.h                    # Earlier modular/experimental header
│   ├── Encoder.h                    # Earlier modular/experimental header
│   ├── FileReader.h                 # Earlier modular/experimental header
│   ├── FileWriter.h                 # Earlier modular/experimental header
│   ├── HuffmanEncoder.h             # Earlier modular/experimental header
│   ├── HuffmanNode.h                # Earlier modular/experimental header
│   ├── HuffmanTree.h                # Earlier modular/experimental header
│   └── MinHeap.h                    # Earlier modular/experimental header
├── src/
│   ├── main.cpp                     # CLI entry point (compress / decompress)
│   └── test_tree.cpp                # Earlier standalone tree test
├── gui/
│   ├── main_gui.cpp                 # Qt 6 application entry point
│   ├── MainWindow.h / .cpp          # Qt 6 Widgets UI, dialogs, and metrics display
│   └── CompressionWorker.h / .cpp   # QThread worker, path validation, RAII std::cout guard
├── input/
│   └── input.txt                    # Sample text input
├── docs/
│   └── WINDOWS_DEPLOYMENT.md        # Standalone Windows DLL deployment guide
├── assets/
│   └── screenshots/                 # GUI screenshots
├── CHANGELOG.md
├── CONTRIBUTING.md
├── LICENSE
└── .editorconfig
```

- **Engine Decoupling:** `gui/CompressionWorker` calls `huffman::compressFile()` and `huffman::decompressFile()` directly on a worker `QThread` and uses an exception-safe RAII `std::cout` redirect guard to surface engine messages in the UI without modifying `include/HuffmanCompressor.h`.
- **Integrated vs. Experimental Files:** Both the CLI (`src/main.cpp`) and GUI (`gui/`) use `include/HuffmanCompressor.h`. The remaining headers in `include/` and `src/test_tree.cpp` are earlier modular/experimental components kept intact for reference.

---

## `HUF1` File Format

Every `.huf` file produced by this compressor uses a little-endian binary layout:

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
2. Open the **MSYS2 MinGW64** terminal and install the build toolchain:
   ```bash
   pacman -S --needed mingw-w64-x86_64-gcc mingw-w64-x86_64-cmake mingw-w64-x86_64-ninja
   ```
3. *(Optional, for GUI)* Install Qt 6 Base (includes Qt 6 Widgets and `windeployqt6`):
   ```bash
   pacman -S --needed mingw-w64-x86_64-qt6-base
   ```
4. Add `C:\msys64\mingw64\bin` to your Windows `PATH` if building from PowerShell or Command Prompt.

---

## Building

### CLI Only (Default, No Qt Required)

```powershell
cmake -S . -B build-cli -G Ninja
cmake --build build-cli
```

Or compile directly with `g++`:

```powershell
g++ -std=c++17 -Iinclude src/main.cpp -o main.exe
```

### CLI + Qt 6 Desktop GUI

```powershell
cmake -S . -B build-gui -G Ninja -DBUILD_GUI=ON
cmake --build build-gui
```

For distributing `HuffmanCompressorGUI.exe` outside an MSYS2 environment, see [docs/WINDOWS_DEPLOYMENT.md](docs/WINDOWS_DEPLOYMENT.md).

---

## Running & Examples

### Desktop GUI

```powershell
.\build-gui\HuffmanCompressorGUI.exe
```

### Command-Line Interface

```powershell
# Compress a file
.\build-cli\main.exe compress input\input.txt sample.huf

# Decompress a .huf file
.\build-cli\main.exe decompress sample.huf restored.txt
```

---

## Testing and Verification

Verified on Windows 11 (MSYS2 MinGW64, GCC 15.2.0, CMake 4.2.2, Ninja 1.13.2, Qt 6.10.1).

### Byte-for-Byte Verification (SHA-256)

Lossless roundtrip correctness is verified by comparing the SHA-256 cryptographic hash of the original input file against the decompressed output file (`Get-FileHash` in PowerShell / `QCryptographicHash::Sha256` in Qt). An identical hash confirms zero byte loss or corruption.

### Verified Test Cases

| Test Case | Interface | Input Size | Compressed Size | Ratio / Space Saved | Result |
| :--- | :--- | :--- | :--- | :--- | :--- |
| Empty file (`0` bytes) | CLI | 0 B | 16 B | N/A | Decompressed to `0` B; SHA-256 match |
| Single-character file (`'A'` × 1,000) | CLI | 1,000 B | 143 B | 6.99 : 1 (85.7% saved) | Decompressed to 1,000 B; SHA-256 match |
| All 256 byte values (`0x00`–`0xFF` × 4) | CLI | 1,024 B | 1,807 B | 0.57 : 1 (-76.5%) | Decompressed to 1,024 B; SHA-256 match |
| Plain text (`input/input.txt`) | CLI & GUI | 233 B | 304 B | 0.77 : 1 (-30.5%) | Decompressed to 233 B; SHA-256 match |
| Generated test PDF | GUI | 3,131 B | 2,038 B | 1.54 : 1 (34.9% saved) | Decompressed; SHA-256 match |
| Real PDF (`TUTORIAL11MATHS.pdf`) | GUI | 6,030,438 B (5.75 MB) | 4,910,810 B (4.68 MB) | 1.23 : 1 (18.6% saved) | Observed in GUI screenshots |
| Missing input / identical paths / bad output dir | GUI | — | — | — | Blocked before execution with error message |
| Non-`HUF1` file passed to decompress | GUI | — | — | — | Rejected cleanly (`Invalid Huffman file.`) |

---

## Limitations

1. **Compression is not guaranteed to reduce file size:** Small files, uniform-byte files, and already-compressed formats may expand due to the `HUF1` header and serialized Huffman tree overhead.
2. **Entire-file and intermediate data are loaded into memory:** `compressFile` and `decompressFile` buffer the full input, bit-string/decoded bytes, and packed output in RAM, making multi-gigabyte files unsuitable on memory-constrained systems.
3. **No streaming compression:** Files are read completely before encoding or decoding begins rather than processed in chunks.
4. **No automatic raw-storage fallback:** When Huffman coding produces a larger output than the input, the compressor still writes the `HUF1` compressed representation.
5. **No checksum-based integrity verification in `HUF1`:** The `HUF1` header validates the `"HUF1"` signature, tree structure, and `originalSize`, but does not store a CRC32 or hash checksum to detect silent bit flips that still form valid codes.
6. **Original file metadata is not preserved:** Original filename, extension, timestamps, and file permissions are not stored in `HUF1`.
7. **Indeterminate GUI progress:** Because the core engine does not expose byte-level progress callbacks, the GUI displays an indeterminate busy indicator while running.
8. **No batch or multi-file compression support:** Both the CLI and GUI operate on one input file and one output file per invocation.

---

## Roadmap

- [ ] Streaming chunked I/O to reduce memory usage on large files
- [ ] Optional progress callback interface for deterministic percentage progress in the GUI
- [ ] Integrity checksum (e.g., CRC32) in a future container version
- [ ] Raw-storage fallback flag when compressed output exceeds input size
- [ ] Drag-and-drop file support in the Qt 6 main window
- [ ] Batch / multi-file queue support
- [ ] Automated CTest suite integrated into CMake

---

## License & Acknowledgements

- **Project License:** This project's source code is licensed under the [MIT License](LICENSE).
- **Third-Party Dependencies:** The optional GUI uses **Qt 6** (`Qt6::Widgets`), which is a separate third-party framework licensed under its own terms (LGPLv3 / GPLv3 / Commercial) and is not covered by this repository's MIT License.
