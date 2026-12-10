# Changelog

All notable changes to this project will be documented in this file.

## [1.0.0] - 2026-12-10

### Added
- Lossless byte-level Huffman file compression and decompression engine (`include/HuffmanCompressor.h`).
- Custom `HUF1` binary container format with 4-byte magic signature, 64-bit original file size, 32-bit serialized tree size, serialized Huffman tree, and bit-packed payload.
- Command-line interface (`src/main.cpp`) supporting `compress` and `decompress` operations.
- Optional Qt 6 Widgets desktop GUI (`gui/`) with `QThread` background execution, file dialogs, compression statistics, indeterminate progress indicator, and input/output path validation.
- CMake build configuration (`CMakeLists.txt`) with `BUILD_GUI` option (`OFF` by default) so the CLI builds independently without Qt.
