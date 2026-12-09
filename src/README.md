# Silent Night — 100% AI-Generated 3D Christmas Demo (C++ / Vulkan & DirectX 12)

En 100% kode-genereret juledemo / demoscene-intro skrevet i C++17:
- **Linux**: Native **Vulkan** (4x MSAA, X11, PulseAudio/PipeWire)
- **Windows**: Native **DirectX 12** (DXGI Flip-Discard, Win32, winmm audio)
- **3D Gylden Karrusel**: Roterende guldkarrusel i midten med snoede søjler, baldakin, julelys, stjernetop, **Julemanden i sin kane**, **3 rensdyr (inkl. Rudolf med lysende rød næse)**, pyntet mini-juletræ og masser af **indpakkede gaver**.
- **3D Krystal-snefnug**: 4 forskellige procedurelle 3D 6-kantede snefnug-krystaller med skrå slebne facetter, som daler og roterer tæt forbi kameraet og i dybden.
- **Bund-scroller med sne på fonten**: Klassisk demoscene sinus-scroller med procedurel retro-font, snelag på toppen af bogstaverne og små istapper (understøtter danske tegn `Æ Ø Å`).
- **8-bit Chiptune "Silent Night"**: Indbygget 4-kanals + stereo-ekko 8-bit synth (pulse lead med vibrato, C64-style akkord-arpeggios, NES triangle-bas, musikdåse-klokker i 2. vers og LFSR kanebjælde-rytme).

---

## Rediger scroller-teksten

Åbn [include/config.hpp](include/config.hpp) og ændr `SCROLLER_TEXT` (danske tegn `Æ`, `Ø`, `Å` virker direkte!).  
Du kan også teste ny tekst uden at genkompilere via `--text`:
```bash
./build/xmas_demo --text "   *** GLÆDELIG JUL TIL ALLE! ***   "
```

---

## Byg og kør på Linux (Vulkan)

Kræver kun `g++`/`clang++`, `cmake`, `libvulkan-dev` og `libx11-dev` (SPIR-V shaders er allerede indlejret i `shaders/spv/shaders_spv.hpp`, så `glslangValidator` er kun nødvendig hvis du ændrer `.vert`/`.frag`-filerne).

```bash
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j
./build/xmas_demo
```

Hvis du redigerer GLSL-shaderne i `shaders/glsl/`, genkompileres SPIR-V headeren med:
```bash
python3 tools/embed_spv.py
```

---

## Byg og kør på Windows (DirectX 12 / Visual Studio 2026)

Kræver blot Visual Studio 2026 med *Desktop development with C++* (Windows 10/11 SDK) — ingen eksterne biblioteker eller `d3dx12.h` kræves, og HLSL-shaderne er indlejret i `shaders/hlsl/shaders_hlsl.hpp`.

**Metode 1 — Åbn direkte i Visual Studio 2026 (nemmest):**
1. Dobbeltklik på `xmas_demo.slnx` (eller den klassiske `xmas_demo.sln`).
2. Vælg `Release` + `x64` i værktøjslinjen og tryk `F5` (eller `Ctrl+F5`).

**Metode 2 — Åbn mappen med CMake (`CMakePresets.json`) eller fra terminal:**
```powershell
cmake -B build-win -G "Visual Studio 18 2026" -A x64
cmake --build build-win --config Release
.\build-win\Release\xmas_demo.exe
```

Hvis du redigerer HLSL-shaderne i `shaders/hlsl/`, opdateres den indlejrede header med:
```powershell
python tools/embed_hlsl.py
```

---

## Tastaturgenveje & CLI-flag

- `ESC` eller `Q`: Afslut
- `F` eller `F11`: Fuldskærm til/fra
- `SPACE`: Pause / genoptag animation
- `--no-audio`: Kør uden lyd
- `--width 1920 --height 1080`: Vælg opløsning
- `--export-wav silent_night.wav --seconds 30`: Eksportér 8-bit chiptune-musikken til en `.wav`-fil
- `--screenshot frame.ppm --time 3.0`: Render ét billede offscreen (Linux Vulkan)
