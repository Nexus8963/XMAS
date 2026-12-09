# Silent Night — 3D Christmas Demo (Linux Vulkan & Windows DirectX 12)

![Silent Night — 3D Christmas Demo](screenshot.png)

A 100% AI-generated, procedural 3D Christmas demo / demoscene presentation written in **C++17** with no external 3D models, textures, or audio files — all geometry, lighting, fonts, animation, and music are generated directly in code.

---

## Folder Contents

```text
XMAS/
├── Linux/
│   └── xmas_demo          # Prebuilt Linux binary (Vulkan + X11 + PulseAudio/PipeWire)
├── Windows/
│   └── xmas_demo.exe      # Prebuilt Windows binary (DirectX 12 + Win32 + winmm)
├── src/                   # Complete source code, shaders, and build files (CMake + Visual Studio)
├── screenshot.png         # Screenshot from the demo
└── README.md
```

---

## What's Inside the Demo?

- **Two native graphics backends**:
  - **Linux**: Native **Vulkan** (4x MSAA, X11, PulseAudio/PipeWire audio).
  - **Windows**: Native **DirectX 12** (DXGI Flip-Discard, Win32, winmm audio).
- **Golden 3D Christmas carousel on a cobblestone square**:
  - Rotating carousel with twisted brass poles, string lights, a golden star on top, presents, a small Christmas tree, **Santa Claus in his sleigh**, and **3 reindeer** (including Rudolph with a glowing red nose).
  - Surrounded by Nordic wooden houses with plank siding, warm lit windows, smoke rising from the chimney on the left house, street lamps, and a dense multi-layered winter forest behind the houses.
- **Life on the square**:
  - Children walking around throwing snowballs at each other, adults out for a stroll, a Christmas stall serving **hot cocoa and gingerbread men**, two people sitting on the bench drinking steaming hot cocoa — plus **Emil** decorating the Christmas tree next to the house on the left.
- **Story-synchronized Christmas star in the sky**:
  - The bright star in the night sky follows the story *"The Little Star in the Snow"* in the scroller: it dims, falls as a shooting star behind the forest, disappears from the sky while the little star glows at the forest edge and shines brighter with every good deed, rises back into the sky, makes the starry sky radiate, and gives one final sparkling twinkle.
- **3D crystal snowflakes & snow-covered bottom scroller**:
  - 4 different faceted 3D snowflake crystals drifting close past the camera and in depth.
  - Classic sine scroller at the bottom with a retro font, snow layer, and icicles (also supports Danish characters `Æ`, `Ø`, `Å`).
- **Built-in real-time music (Chiptune → Goa Trance / Techno)**:
  - Starts as an 8-bit chiptune rendition of *"Silent Night"* and dynamically transitions into an energetic Goa Trance/Techno section with heavy kick/sub-bass, acid bass, supersaw lead, and synchronized lighting, camera, and carousel effects locked directly to the audio clock.

---

## Running the Prebuilt Binaries

**Linux:**
```bash
./Linux/xmas_demo
```
*(Requires a Vulkan-compatible GPU/driver as well as X11 and PulseAudio or PipeWire.)*

**Windows:**
Double-click `Windows\xmas_demo.exe` (or run it from a terminal/PowerShell).  
*(Requires Windows 10/11 with a DirectX 12-compatible GPU.)*

---

## Building from Source (`src/`)

The entire source tree in `src/` is self-contained and already includes pre-embedded shaders (`shaders/spv/shaders_spv.hpp` for Vulkan and `shaders/hlsl/shaders_hlsl.hpp` for DirectX 12).

### 1. Build on Linux (Vulkan + CMake)

**Prerequisites:**
- C++17 compiler (`g++` or `clang++`)
- `cmake` (3.16+)
- Vulkan and X11 development packages (plus `libpulse0` for runtime audio):
  - **Ubuntu / Debian**: `sudo apt install build-essential cmake libvulkan-dev libx11-dev libpulse0`
  - **Fedora**: `sudo dnf install gcc-c++ cmake vulkan-loader-devel libX11-devel pulseaudio-libs`
  - **Arch Linux**: `sudo pacman -S base-devel cmake vulkan-headers vulkan-icd-loader libx11 libpulse`

**Build commands:**
```bash
cd src
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j
./build/xmas_demo
```

*(Optional)* If you modify the GLSL shaders in `src/shaders/glsl/`, regenerate the SPIR-V header before building (requires `glslangValidator` or `glslc`):
```bash
cd src
python3 tools/embed_spv.py
```

---

### 2. Build on Windows (DirectX 12 + Visual Studio / CMake)

**Prerequisites:**
- **Visual Studio 2026** (or Visual Studio 2022 with CMake / updated Platform Toolset) with the **Desktop development with C++** workload and the **Windows 10/11 SDK**.
- No external libraries (such as vcpkg or `d3dx12.h`) are required.

**Method A — Directly in Visual Studio 2026 (easiest):**
1. Open `src\xmas_demo.slnx` (or the classic `src\xmas_demo.sln`) in Visual Studio 2026.
2. Select the **`Release`** configuration and **`x64`** platform.
3. Press **`F5`** (or **`Ctrl+F5`**) to build and run.  
   The compiled `.exe` is placed in `src\build-vs\x64\Release\xmas_demo.exe`.

**Method B — Via CMake in PowerShell / Developer Command Prompt:**
```powershell
cd src
cmake -B build-win -G "Visual Studio 18 2026" -A x64
cmake --build build-win --config Release
.\build-win\Release\xmas_demo.exe
```
*(If you use Visual Studio 2022, simply replace the generator with `-G "Visual Studio 17 2022"`, or open `src\` directly as a CMake folder in Visual Studio via `CMakePresets.json`.)*

*(Optional)* If you modify the HLSL shaders in `src/shaders/hlsl/`, update the embedded header with:
```powershell
cd src
python tools/embed_hlsl.py
```

---

## Customizing the Scroller Text

- Open `src/include/config.hpp` and edit `SCROLLER_TEXT` (supports line breaks, quotation marks, and Danish characters `Æ`, `Ø`, `Å`), then rebuild the project.
- Or try custom text directly without recompiling:
  ```bash
  ./Linux/xmas_demo --text "   *** MERRY CHRISTMAS TO EVERYONE! ***   "
  ```

---

## Keyboard Shortcuts & Command-Line Flags

| Shortcut / Flag | Function |
| --- | --- |
| `ESC` or `Q` | Exit the demo |
| `F` or `F11` | Toggle fullscreen |
| `SPACE` | Pause / resume animation and music |
| `--no-audio` | Run without audio |
| `--width 1920 --height 1080` | Set window resolution |
| `--text "..."` | Temporarily override the scroller text |
| `--export-wav silent_night.wav --seconds 64` | Export the synthesized music to a `.wav` file |
| `--screenshot frame.ppm --time 4.0` | Render a single offscreen frame at the specified timestamp (Linux Vulkan) |
