# Standalone Windows Deployment Guide

When `HuffmanCompressorGUI.exe` is built with MSYS2 MinGW64 (`-DBUILD_GUI=ON`), it dynamically links against Qt 6 DLLs and MinGW-w64 runtime libraries. Running the executable outside an MSYS2 shell (or on another Windows PC without MSYS2 in `PATH`) requires bundling those runtime dependencies next to the executable.

---

## 1. Deploy Qt 6 Runtime & Plugins

From a terminal with `C:\msys64\mingw64\bin` in `PATH`, run `windeployqt6.exe` on the built GUI executable:

```powershell
windeployqt6.exe .\build-gui\HuffmanCompressorGUI.exe
```

This copies core Qt 6 libraries (`Qt6Core.dll`, `Qt6Gui.dll`, `Qt6Widgets.dll`, `Qt6Network.dll`) and required Qt plugins (`platforms\qwindows.dll`, `styles\qmodernwindowsstyle.dll`, `imageformats\`, etc.) into `build-gui\`.

---

## 2. Copy MinGW-w64 & Transitive Runtime DLLs

`windeployqt6.exe` does not copy MinGW-w64 compiler runtime DLLs (`libgcc_s_seh-1.dll`, `libstdc++-6.dll`, `libwinpthread-1.dll`) or transitive third-party libraries required by Qt 6 (such as ICU, HarfBuzz, FreeType, PCRE2, GLib, zlib, and zstd).

In an **MSYS2 MinGW64** shell (`C:\msys64\mingw64.exe`), collect and copy every `/mingw64/bin/*.dll` dependency resolved by `ldd`:

```bash
ldd build-gui/HuffmanCompressorGUI.exe build-gui/*.dll build-gui/*/*.dll \
  | grep -io '/mingw64/bin/[^ ]*' \
  | sort -u \
  | xargs -I{} cp -u '{}' build-gui/
```

---

## 3. Verify Standalone Execution

Confirm that all DLLs resolve from `build-gui\` or `C:\Windows\System32\` without `C:\msys64\mingw64\bin` in `PATH`:

```bash
PATH="/c/Users/<username>/Desktop/Compressor/build-gui:/c/Windows/System32:/c/Windows" \
  /usr/bin/ldd build-gui/HuffmanCompressorGUI.exe
```

Or test launching directly from PowerShell with a minimal `PATH`:

```powershell
$env:PATH = "C:\Windows\System32;C:\Windows"
.\build-gui\HuffmanCompressorGUI.exe
```

Once verified, the `build-gui\` folder is self-contained and can be zipped or distributed to other 64-bit Windows machines.
