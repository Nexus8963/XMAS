# Silent Night — 3D Christmas Demo (Linux Vulkan & Windows DirectX 12)

![Silent Night — 3D Christmas Demo](screenshot.png)

En 100% AI-genereret og procedurel 3D juledemo / demoscene-præsentation skrevet i **C++17** uden eksterne 3D-modeller, teksturer eller lydfiler — al geometri, belysning, skrifttype, animation og musik genereres direkte i kode.

---

## Indhold i mappen

```text
XMAS/
├── Linux/
│   └── xmas_demo          # Færdigbygget Linux-binær (Vulkan + X11 + PulseAudio/PipeWire)
├── Windows/
│   └── xmas_demo.exe      # Færdigbygget Windows-binær (DirectX 12 + Win32 + winmm)
├── src/                   # Komplet kildekode, shaders og byggefiler (CMake + Visual Studio)
├── screenshot.png         # Skærmbillede fra demoen
└── README.md
```

---

## Hvad indeholder demoen?

- **To native grafik-backends**:
  - **Linux**: Native **Vulkan** (4x MSAA, X11, PulseAudio/PipeWire-lyd).
  - **Windows**: Native **DirectX 12** (DXGI Flip-Discard, Win32, winmm-lyd).
- **Gylden 3D julekarrusel på et brostenstorv**:
  - Roterende karrusel med snoede messingstænger, lyskæde, guld-stjerne på toppen, gaver, lille juletræ, **Julemanden i sin kane** og **3 rensdyr** (inkl. Rudolf med lysende rød næse).
  - Omgivet af nordiske træhuse med plankebeklædning, varme oplyste vinduer, røg fra skorstenen på huset til venstre, gadelygter og en tæt vinterskov i flere lag bag husene.
- **Liv på torvet**:
  - Børn der går rundt og kaster snebolde efter hinanden, voksne på gåtur, en julebod med **varm kakao og honningkagemænd**, to der sidder på bænken og drikker rygende varm kakao — samt **Emil**, der pynter juletræet ved siden af huset til venstre.
- **Historie-synkroniseret julestjerne på himlen**:
  - Den klare stjerne på nattehimlen følger historien *"The Little Star in the Snow"* i scrolleren: den dæmpes, falder som et stjerneskud ned bag skoven, er væk fra himlen mens den lille stjerne gløder i skovbrynet og lyser klarere for hver god gerning, stiger op på himlen igen, får stjernehimlen til at stråle og giver et sidste funklende blink.
- **3D krystal-snefnug & sne-dækket bundscroller**:
  - 4 forskellige slebne 3D-snefnug-krystaller der daler tæt forbi kameraet og i dybden.
  - Klassisk sinus-scroller i bunden med retro-font, snelag og istapper (understøtter også danske tegn `Æ`, `Ø`, `Å`).
- **Indbygget realtids-musik (Chiptune → Goa Trance / Techno)**:
  - Starter som 8-bit chiptune-version af *"Silent Night"* og skifter dynamisk over i en energisk Goa Trance/Techno-sektion med tung kick/sub-bas, acid-bas, supersaw-lead og synkroniserede lys-, kamera- og karrusel-effekter låst direkte til lyduret.

---

## Kør de færdige programmer

**Linux:**
```bash
./Linux/xmas_demo
```
*(Kræver en Vulkan-kompatibel GPU/driver samt X11 og PulseAudio eller PipeWire.)*

**Windows:**
Dobbeltklik på `Windows\xmas_demo.exe` (eller kør den fra terminal/PowerShell).  
*(Kræver Windows 10/11 med DirectX 12-kompatibel GPU.)*

---

## Byg selv fra kildekoden (`src/`)

Hele kildekoden i `src/` er selvstændig og indeholder allerede forhåndsindlejrede shaders (`shaders/spv/shaders_spv.hpp` til Vulkan og `shaders/hlsl/shaders_hlsl.hpp` til DirectX 12).

### 1. Byg på Linux (Vulkan + CMake)

**Forudsætninger:**
- C++17-kompiler (`g++` eller `clang++`)
- `cmake` (3.16+)
- Vulkan- og X11-udviklingspakker (samt evt. `libpulse0` til lyd ved kørsel):
  - **Ubuntu / Debian**: `sudo apt install build-essential cmake libvulkan-dev libx11-dev libpulse0`
  - **Fedora**: `sudo dnf install gcc-c++ cmake vulkan-loader-devel libX11-devel pulseaudio-libs`
  - **Arch Linux**: `sudo pacman -S base-devel cmake vulkan-headers vulkan-icd-loader libx11 libpulse`

**Byggekommandoer:**
```bash
cd src
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j
./build/xmas_demo
```

*(Valgfrit)* Hvis du ændrer GLSL-shaderne i `src/shaders/glsl/`, skal SPIR-V-headeren opdateres før byg (kræver `glslangValidator` eller `glslc`):
```bash
cd src
python3 tools/embed_spv.py
```

---

### 2. Byg på Windows (DirectX 12 + Visual Studio / CMake)

**Forudsætninger:**
- **Visual Studio 2026** (eller Visual Studio 2022 med CMake/opdateret Platform Toolset) med workloaden **Desktop development with C++** og **Windows 10/11 SDK**.
- Ingen eksterne biblioteker (som vcpkg eller `d3dx12.h`) er nødvendige.

**Metode A — Direkte i Visual Studio 2026 (nemmest):**
1. Åbn `src\xmas_demo.slnx` (eller den klassiske `src\xmas_demo.sln`) i Visual Studio 2026.
2. Vælg konfigurationen **`Release`** og platformen **`x64`**.
3. Tryk **`F5`** (eller **`Ctrl+F5`**) for at bygge og køre.  
   Den færdige `.exe` ligger i `src\build-vs\x64\Release\xmas_demo.exe`.

**Metode B — Via CMake i PowerShell / Developer Command Prompt:**
```powershell
cd src
cmake -B build-win -G "Visual Studio 18 2026" -A x64
cmake --build build-win --config Release
.\build-win\Release\xmas_demo.exe
```
*(Bruger du Visual Studio 2022, erstattes generatoren blot med `-G "Visual Studio 17 2022"`, eller du kan åbne `src\` direkte som CMake-mappe i Visual Studio via `CMakePresets.json`.)*

*(Valgfrit)* Hvis du ændrer HLSL-shaderne i `src/shaders/hlsl/`, opdateres den indlejrede header med:
```powershell
cd src
python tools/embed_hlsl.py
```

---

## Tilpas scroller-teksten

- Åbn `src/include/config.hpp` og redigér `SCROLLER_TEXT` (understøtter linjeskift, anførselstegn samt danske bogstaver `Æ`, `Ø`, `Å`), og byg derefter projektet igen.
- Eller afprøv egen tekst direkte uden genkompilering:
  ```bash
  ./Linux/xmas_demo --text "   *** GLÆDELIG JUL TIL ALLE! ***   "
  ```

---

## Tastaturgenveje & kommandolinje-flag

| Genvej / Flag | Funktion |
| --- | --- |
| `ESC` eller `Q` | Afslut demoen |
| `F` eller `F11` | Fuldskærm til/fra |
| `SPACE` | Pause / genoptag animation og musik |
| `--no-audio` | Kør uden lyd |
| `--width 1920 --height 1080` | Sæt vinduesopløsning |
| `--text "..."` | Overskriv scroller-teksten midlertidigt |
| `--export-wav silent_night.wav --seconds 64` | Eksportér den syntetiserede musik til en `.wav`-fil |
| `--screenshot frame.ppm --time 4.0` | Render ét offscreen-billede ved angivet tidspunkt (Linux Vulkan) |
