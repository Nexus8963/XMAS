# Silent Night — 100% AI-Generated 3D Christmas Demo (C++ / Vulkan & DirectX 12)

A 100% code-generated Christmas demo / demoscene intro written in C++17:
- **Linux**: Native **Vulkan** (4x MSAA, X11, PulseAudio/PipeWire)
- **Windows**: Native **DirectX 12** (DXGI Flip-Discard, Win32, winmm audio)
- **3D Golden Carousel**: Rotating golden carousel in the center with twisted columns, canopy, Christmas lights, star topper, **Santa Claus in his sleigh**, **3 reindeer (including Rudolph with a glowing red nose)**, a decorated mini Christmas tree, and plenty of **wrapped presents**.
- **3D Crystal Snowflakes**: 4 different procedural 3D 6-pointed snowflake crystals with beveled facets drifting and rotating close past the camera and in depth.
- **Bottom Scroller with Snow-Capped Font**: Classic demoscene sine scroller with a procedural retro font, snow cap on top of the letters, and small icicles (supports Danish characters `Æ Ø Å`).
- **8-bit Chiptune "Silent Night"**: Built-in 4-channel + stereo echo 8-bit synth (pulse lead with vibrato, C64-style chord arpeggios, NES triangle bass, music-box bells in verse 2, and LFSR sleigh-bell rhythm).

---

## Editing the Scroller Text

Open [include/config.hpp](include/config.hpp) and edit `SCROLLER_TEXT` (Danish characters `Æ`, `Ø`, `Å` work directly!).  
You can also test new text without recompiling via `--text`:
```bash
./build/xmas_demo --text "   *** MERRY CHRISTMAS TO EVERYONE! ***   "
```

---

## Build & Run on Linux (Vulkan)

Only requires `g++`/`clang++`, `cmake`, `libvulkan-dev`, and `libx11-dev` (SPIR-V shaders are already embedded in `shaders/spv/shaders_spv.hpp`, so `glslangValidator` is only needed if you modify the `.vert`/`.frag` files).

```bash
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j
./build/xmas_demo
```

If you edit the GLSL shaders in `shaders/glsl/`, recompile the SPIR-V header with:
```bash
python3 tools/embed_spv.py
```

---

## Build & Run on Windows (DirectX 12 / Visual Studio 2026)

Only requires Visual Studio 2026 with *Desktop development with C++* (Windows 10/11 SDK) — no external libraries or `d3dx12.h` are needed, and the HLSL shaders are embedded in `shaders/hlsl/shaders_hlsl.hpp`.

**Method 1 — Open directly in Visual Studio 2026 (easiest):**
1. Double-click `xmas_demo.slnx` (or the classic `xmas_demo.sln`).
2. Select `Release` + `x64` in the toolbar and press `F5` (or `Ctrl+F5`).

**Method 2 — Open the folder with CMake (`CMakePresets.json`) or from a terminal:**
```powershell
cmake -B build-win -G "Visual Studio 18 2026" -A x64
cmake --build build-win --config Release
.\build-win\Release\xmas_demo.exe
```

If you edit the HLSL shaders in `shaders/hlsl/`, update the embedded header with:
```powershell
python tools/embed_hlsl.py
```

---

## Keyboard Shortcuts & CLI Flags

- `ESC` or `Q`: Exit
- `F` or `F11`: Toggle fullscreen
- `SPACE`: Pause / resume animation
- `--no-audio`: Run without audio
- `--width 1920 --height 1080`: Set resolution
- `--export-wav silent_night.wav --seconds 30`: Export the 8-bit chiptune music to a `.wav` file
- `--screenshot frame.ppm --time 3.0`: Render a single frame offscreen (Linux Vulkan)
