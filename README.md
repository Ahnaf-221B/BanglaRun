# Bangla Run 3D

A Temple-Run-style endless runner built for a Computer Graphics course project,
using **C++17**, **OpenGL (fixed-function pipeline)**, and **GLUT/freeglut**.
Runs and debugs directly from **VS Code**.

![Temple Dash 3D gameplay](images/3_play.png)

## Features

- **Choose your runner**: 3 original, fictional football-inspired characters
  (Blaze Rio the speedster, Otto Kade the powerhouse jumper, Leo Fontaine the
  slide technician), each with its own kit, number and a small gameplay perk
- **3-lane endless runner** with procedurally generated obstacles and coins
- **Physics-based movement**: gravity-driven jump arcs, timed slide, smoothly
  interpolated lane changes (no instant teleporting between lanes)
- **Animated character**: procedural running/jump/slide/celebration poses
  built from primitives (swinging arms & legs, body lean, ground-contact
  shadow, arms-up celebration on score milestones)
- **5 obstacle types**: ground barriers (jump), overhead bars (slide), side
  pillars (switch lanes), rolling boulders (switch lanes), and timed spike
  traps (jump on the beat) — each with its own collision hitbox
- **2 lives**: get hit and you keep running instead of instantly dying; a
  lost life refills automatically after surviving 30 unharmed seconds
- **Procedural textures**: flagstone ground, carved-stone pillars, a
  gradient sky with a cloud band, and a mottled boulder texture — all
  generated in-code (no downloaded image files)
- **Distance fog** and a distant stadium/floodlight backdrop for depth
- **Particle effects**: coin sparkle bursts, crash explosion, running dust
  trail, milestone celebration bursts
- **Screen shake** and color flash feedback on collision
- **Dynamic difficulty**: speed starts low and ramps up with distance,
  hard-capped at a maximum speed
- **HUD**: live score, coin count, current/max speed, lives, regen countdown
- **Scoring system**: distance + coin bonuses
- **Persistent leaderboard**: top 10 scores saved to `leaderboard.txt` next to
  the executable; enter your initials on a new high score
- **Sound effects**: real synthesized 16-bit PCM audio (jump, coin, crash,
  slide, life-lost, life-regen, character select, milestone fanfare) — see
  [Sound notes](#sound-notes) below
- **Menu / Character Select / Pause / Game Over / Name-entry** state machine

## Controls

| Key                  | Action            |
|-----------------------|-------------------|
| `A` / Left Arrow       | Move left         |
| `D` / Right Arrow      | Move right        |
| `W` / Up Arrow / Space | Jump              |
| `S` / Down Arrow       | Slide             |
| `P`                    | Pause / Resume    |
| `M`                    | Mute / unmute     |
| `Esc`                  | Quit              |

At the Game Over screen, press `Space`/`W` to restart. If you set a new
high score you'll be prompted to type initials, then press `Enter`.

## Project layout

```
temple_run_3d/
├── src/
│   ├── main.cpp          GLUT setup & callback wiring
│   ├── Game.h/.cpp        State machine, camera, scoring, collisions, HUD
│   ├── Player.h/.cpp      Physics + procedural animation + drawing
│   ├── Obstacle.h/.cpp    3 obstacle types, hitboxes, drawing
│   ├── Coin.h/.cpp        Spinning collectible
│   ├── Track.h/.cpp       Procedural spawning, ground/scenery rendering
│   ├── Particle.h/.cpp    Simple particle system for VFX
│   ├── Leaderboard.h/.cpp File-based persistent high scores
│   ├── SoundManager.h/.cpp Runtime-synthesized tone effects
│   └── Vec3.h             Small vector/AABB math helper
├── .vscode/               Build & debug configuration for VS Code
├── CMakeLists.txt         Alternative CMake build
└── leaderboard.txt        Created automatically on first run
```

## Building & running

### Option A — VS Code tasks (recommended, no CMake needed)

1. Open the `temple_run_3d` folder in VS Code.
2. Install the **C/C++ Extension Pack** (ms-vscode.cpptools) if you don't have it.
3. Install the GLUT development libraries (see below for your OS).
4. Press `Ctrl+Shift+B` (or `Cmd+Shift+B` on macOS) to run the default build
   task — this compiles everything with `g++` into an executable named
   `game` (or `game.exe` on Windows, via the Windows-specific task).
5. Run it from the integrated terminal: `./game` (Linux/macOS) or `game.exe`
   (Windows) — or use the **Run Temple Dash 3D** task from the Command
   Palette → "Tasks: Run Task".
6. To debug with breakpoints, open the **Run and Debug** panel and start
   "Debug Temple Dash 3D (Linux/macOS)" (uses `gdb`).

### Option B — CMake

```bash
mkdir build && cd build
cmake ..
make
./game        # binary is placed back in the project root
```

If you use the CMake Tools extension in VS Code, just "Configure" and
"Build" from the CMake sidebar instead.

### Installing GLUT/OpenGL dev libraries

**Ubuntu/Debian (Linux):**
```bash
sudo apt-get update
sudo apt-get install freeglut3-dev libgl1-mesa-dev libglu1-mesa-dev build-essential
```

**macOS:**
GLUT/OpenGL ship with Xcode Command Line Tools. If needed:
```bash
xcode-select --install
brew install freeglut   # optional, only if the system GLUT gives you trouble
```
The code auto-detects macOS and includes `<GLUT/glut.h>` instead of `<GL/glut.h>`.

**Windows (MinGW-w64):**
1. Install [MSYS2](https://www.msys2.org/), then in the MSYS2 shell:
   ```bash
   pacman -S mingw-w64-x86_64-gcc mingw-w64-x86_64-freeglut
   ```
2. Add MinGW's `bin` folder to your PATH.
3. Use the "Build Temple Dash 3D (Windows / MinGW)" VS Code task (links
   `freeglut`, `opengl32`, `glu32`, `winmm`).

(Alternatively use [vcpkg](https://vcpkg.io/): `vcpkg install freeglut` and
point CMake at the vcpkg toolchain file.)

## Play in the browser (web build)

The game also compiles to WebAssembly with **Emscripten**, so anyone can play
it from a link with no download.

```bash
./build_web.sh          # needs emcc on PATH (emsdk, or `apt install emscripten`)
# output: build_web/index.html, index.js, index.wasm
cd build_web && python3 -m http.server 8000   # then open http://localhost:8000
```

(Opening `index.html` directly from disk won't work; browsers only load
`.wasm` files over http.)

To publish, zip the three files in `build_web/` (with `index.html` at the top
level of the zip) and upload the zip to itch.io as an HTML game, or put them
on GitHub Pages.

How the port works:
- `web/webcompat.h` is force-included into every source file for the web
  build only. It redirects the GLUT/GLU calls Emscripten lacks
  (`glutSolidCube/Sphere/Cone/Torus`, GLU quadrics, `gluBuild2DMipmaps`,
  bitmap-font text, and the GLU camera helpers) to `web/webcompat.cpp`, which
  also does the fixed-function lighting on the CPU so `glColor` still works.
- Text uses a font atlas baked by `tools/make_font_atlas.py` into
  `web/font_atlas.h`.
- **Sound** plays through the Web Audio API (same synthesized clips).
  Browsers keep audio muted until the player's first key press.
- The **leaderboard** is saved in the browser's localStorage, so each player
  sees their own top 10.
- **Esc** pauses instead of quitting, since a web page can't close itself.
- The desktop build is unchanged: all web-only code sits behind
  `#ifdef __EMSCRIPTEN__`.

## Sound notes

Sound effects are **synthesized as real 16-bit PCM audio at startup**
(`SoundManager::init`, in `SoundManager.cpp`) — short sine sweeps, bell-like
chimes and filtered noise bursts with hand-built envelopes, wrapped in a
minimal in-code RIFF/WAVE writer. Nothing is downloaded: this keeps the
project dependency-free and buildable offline, and no third-party or
licensed audio (e.g. real players' voices) is used anywhere.

Each clip is cached once under `sfx_cache/*.wav` next to the executable and
played back asynchronously:
- **Windows**: `PlaySoundA` (winmm) plays straight from the in-memory buffer.
- **Linux**: tries `paplay`, falling back to `aplay`.
- **macOS**: `afplay`.

If none of those players are present the call silently no-ops, so the game
still runs everywhere. If your assignment wants richer sample-based audio,
swap `SoundManager::play()`'s backend for **SDL2_mixer** or **OpenAL** and
feed it the same generated WAV buffers — every gameplay call already goes
through `SoundManager`, so it's a localized change.

## Extending the project

Some natural extensions if you want to push this further for a course
submission:
- Swap primitive-built character/obstacles for loaded `.obj` models.
- Add texture mapping to the ground/pillars (`glGenTextures` + a small
  image loader, e.g. `stb_image.h`).
- Add a coin magnet / score-multiplier power-up (the `Coin`/`Obstacle`
  pattern in `Track::generateSegment()` makes this easy to slot in).
- Curve the track left/right instead of staying straight, rotating the
  camera and lane basis with it.
- Replace the fixed-function pipeline with modern shader-based rendering.

## Troubleshooting

- **`fatal error: GL/glut.h: No such file or directory`** — the dev
  libraries aren't installed; see above.
- **Linker errors mentioning `glutInit`, `gluLookAt`, etc.** — library link
  order matters with GNU ld; keep `-lglut -lGLU -lGL` (in that order) at the
  *end* of the compile command, after the source files.
- **Black window / instant crash on a remote/headless machine** — GLUT
  needs a real (or virtual, e.g. Xvfb) display; this is expected when
  running over SSH without X forwarding.
