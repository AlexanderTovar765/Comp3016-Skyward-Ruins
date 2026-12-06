# Skyward Ruins

A procedurally generated 3D platformer in C++17 and **OpenGL 4.5 (core profile)**, built for COMP3016 Immersive Game Technologies.

**All milestones complete (5 of 5).**
A winding path of floating platforms is generated from a seed and drawn under a procedural sky. You control a small robot explorer and run and jump along the path. Blue platforms swing from side to side and carry you with them; orange bounce pads launch you up to higher platforms. Falling off sends you back to the last platform you stood on. Collect every cyan crystal to open the exit portal on the purple platform, then step into it to complete the level. The HUD shows your crystals, time and falls. The platforms are textured stone and cast real-time shadows, and a procedural landscape stretches out far below. Sound effects and wind ambience play through irrKlang.

The game opens on a **title screen**, then an **instructions screen** (goal, controls and a colour key), then the game. Esc goes back a screen, and quits from the title.

| Title | Instructions | Open portal | Level complete |
|---|---|---|---|
| ![title](docs/title.png) | ![instructions](docs/instructions.png) | ![open portal](docs/portal.png) | ![level complete](docs/level-complete.png) |

![screenshot](docs/screenshot.png)

## Controls

| Action | Key |
|---|---|
| Move | WASD / arrow keys (or left stick) |
| Jump (hold for higher) | Space (or A) |
| Orbit camera | Mouse, Q / E (or right stick) |
| Zoom | Scroll wheel | 
| Free / capture the mouse | Tab |
| Back to the title screen | Esc (Esc again on the title quits) |
| Continue on a menu | Enter or Space (or Start / A) |
| Restart the level | R |
| Next / previous seed | N / B (Enter after completing a level) |
| Free-fly debug camera | F2 (then WASD to fly, E / Q up / down, Shift faster) |
| Wireframe | F1 |
| Shadows on / off | F3 |
| Landing marker on / off | F4 |
| Frustum culling on / off | F5 |
| Mute | M |
| Screenshot (.bmp) | F12 |
| Quit | Esc on the title screen |

## What's in the project so far

| Feature | Where | Notes |
|---|---|---|
| Window and OpenGL 4.5 core context | `core/Window` | GLFW window, GLAD loads the GL functions, KHR_debug error output in Debug builds |
| Input | `core/Input` | Keyboard state, "pressed this frame" and mouse movement |
| Shader loading | `gfx/Shader` | Compiles and links external `.vert`/`.frag` files, reports errors, caches uniform locations |
| Meshes | `gfx/Mesh`, `game/Primitives` | VAO + VBO + EBO. The cube's geometry is built on the CPU (`MeshData`) and uploaded |
| Procedural sky | `shaders/sky.*` | Full-screen triangle; gradient, sun, value-noise clouds and haze below the horizon |
| Lighting | `shaders/lit.*` | Blinn-Phong sun, hemisphere ambient, face-edge darkening, fog, ACES tone mapping |
| **Procedural level generation** | `game/LevelGenerator` | Seeded random walk of platforms. Gaps and height steps come from the jump's projectile formula (`JumpPhysics`), and every jump is checked for reachability before a platform is accepted |
| Fly camera | `game/FlyCamera` | Mouse-look and WASD flying; now a debug view (F2) for inspecting levels |
| **Player controller** *(milestone 2)* | `game/Player` | Camera-relative movement with acceleration, variable jump height (release early for a short hop), coyote time (0.1 s) and jump buffering (0.12 s). Uses the same `JumpPhysics` numbers as the generator |
| **Collision** *(milestone 2)* | `game/Physics` | AABB collision resolved one axis at a time (X, Z, then Y), with sub-steps so fast falls can't pass through thin platforms, and push-out for overlaps |
| **Fixed-timestep physics** *(milestone 2)* | `app/App` | Physics runs at a steady 120 Hz whatever the frame rate. The player is drawn blended between the last two steps, so movement stays smooth |
| **Third-person camera** *(milestone 2)* | `game/OrbitCamera` | Orbits the player with smoothed, frame-rate-independent following; pitch and zoom are clamped |
| Checkpoints and respawn *(milestone 2)* | `app/App` | Falling below the level returns you to the last start or normal platform you stood on |
| **Moving platforms** *(milestone 2.5)* | `game/Level` | Blue platforms swing sideways across the path (`centre + axis × amplitude × sin(speed × t + phase)`). Each step, `Level` reports how far every platform moved, and the player is carried by the platform they stand on. Platforms are drawn blended between physics steps, like the player |
| **Bounce pads** *(milestone 2.5)* | `app/App` | Landing on an orange pad launches the player at `bounceSpeed` (19 vs 11 for a jump, roughly 3× the height). The generator plans the platform after a pad for this bigger arc |
| **Crystals** *(milestone 3)* | `game/Level`, `app/App` | The generator places crystals on platforms and floating over gaps, at heights a jump passes through (at least 6 per level). `Level` tracks which are collected; touching one (within 1.1 units of the player's centre) collects it. They bob, spin and glow, and pop when collected |
| **Exit portal and winning** *(milestone 3)* | `game/Level`, `app/App` | A ring above the goal platform, turned to face the path. It stays grey and locked until every crystal is collected, then glows purple and spins faster. Entering it completes the level, stops the timer and offers the next seed |
| **Title and instructions screens** *(milestone 3)* | `app/Menus`, `gfx/UiRenderer` | Drawn over the level, which slowly turns in the background. Layouts scale with the window size |
| **Pixel font** *(milestone 3)* | `util/PixelFont` | A hand-drawn 5×7 font (A–Z, 0–9, punctuation) stored as readable `'#'` rows, so text needs no font library |
| **Batched 2D drawing** *(milestone 3)* | `gfx/UiRenderer` | Every rectangle and font pixel in a frame goes into one vertex buffer and is drawn with **one draw call** (the instructions screen has thousands of quads) |
| Glow (emissive light) *(milestone 3)* | `shaders/lit.frag` | `uEmissive` adds light an object gives off itself, so crystals and the open portal stand out even in shade |
| **Shadow mapping** *(milestone 4)* | `gfx/ShadowMap`, `Renderer::shadowPass` | The scene's depth is drawn from the sun into a 2048×2048 map covering 64×64 units around the player. The map follows the player and is snapped to whole texels so edges don't shimmer. Soft edges come from 3×3 PCF on a hardware comparison sampler; slope-scaled bias and front-face culling in the depth pass prevent "shadow acne" |
| **Landing marker** *(milestone 4)* | `shaders/lit.frag` | The surface directly below the player darkens, whatever the sun angle, so you can always see where you'll land |
| **Procedural terrain** *(milestone 4)* | `util/Noise`, `game/Primitives` | Perlin noise written in the project (fBm hills plus ridged mountains) builds a 220×220 grid 45 units below the path, seeded by the level. It's coloured by height and slope (sand, grass, rock, snow) above animated water |
| **Procedural textures** *(milestone 4)* | `util/ProceduralTextures`, `gfx/Texture` | The stone-block and detail textures are generated in code and tile seamlessly; no image files. Platforms use **triplanar mapping**, so scaled boxes never show stretched textures, with moss on top faces |
| **Assimp models** *(milestone 4)* | `gfx/Model`, `assets/models` | The robot, crystal and portal load from OBJ/MTL files with Assimp. Each material becomes a part with its own diffuse (`Kd`) and glow (`Ke`) colour. The models are generated by `tools/gen_assets.py` |
| **Point lights** *(milestone 4)* | `shaders/lit.frag` | Up to 8 lights: the portal and the crystals nearest the player, with a smooth fall-off to zero at each light's radius |
| **Instanced rendering** *(milestone 5)* | `gfx/Mesh`, `Renderer::cullAndUpload` | Every platform is drawn in **one** `glDrawElementsInstancedBaseInstance` call. Per-instance matrices and colours sit in one buffer laid out as `[all platforms][visible platforms]`: the shadow pass reads the first block and the main pass the second, chosen with `baseInstance`. The buffer is orphaned each frame so the CPU never waits for the GPU |
| **Frustum culling** *(milestone 5)* | `game/Frustum.h`, `Renderer::cullAndUpload` | The six view planes are taken from the view-projection matrix (Gribb–Hartmann), and each platform's and model's bounding box is tested against them (model boxes are transformed with Arvo's method). The window title shows platforms and models drawn out of the total; F5 turns culling off to compare |
| **HUD** *(milestone 5)* | `app/Hud`, `gfx/UiRenderer` | Crystal counter (a diamond per crystal), timer, falls, "portal open" banner, a warning when you reach the portal too early, and a level-complete screen with your time. All drawn with the pixel font in one draw call |
| **Sound (irrKlang)** *(milestone 5)* | `audio/Audio` | Jump, land, bounce, collect, portal-open, fall and win effects, plus looping wind. Behind an `IAudio` interface: without the irrKlang SDK the game builds with a silent version, so it always runs. The sounds are synthesised by `tools/gen_assets.py` |
| **Squash & stretch** *(milestone 5)* | `app/App` | The robot stretches on take-off and squashes on landing (more for harder landings), then springs back |
| **Locked / open portal** *(milestone 5)* | `shaders/lit.frag` | A locked portal is drawn nearly grey (`uSaturation`) with its glow off, so its state reads at a glance |

Platform colours show their type: green = start, sand = normal, blue = moving, orange = bounce pad, purple = goal.

## Building (Visual Studio 2022)

1. **File → Open → Folder…** and choose this folder.
2. Visual Studio configures CMake automatically. The first time, **GLFW and Assimp are downloaded** as zips from their official GitHub releases; Git does not need to be installed. Assimp is built with only the OBJ importer, but **the first build takes a few minutes**. Its source goes in `.deps/assimp` (a short path, to stay under Windows' path-length limit). GLM is bundled in `external/glm`.
3. Choose **SkywardRuins.exe** as the startup item and press **F5**. The shaders and assets are copied next to the executable on every build.

**Sound (irrKlang):** download the 64-bit irrKlang SDK from ambiera.com and unzip it, e.g. to `C:/libs/irrKlang-64bit-1.6.0`. In Visual Studio, open **Project → CMake Settings**, set the CMake variable `IRRKLANG_ROOT` to that folder and save. The irrKlang DLLs are copied next to the exe automatically. Without it, the game builds and runs silently (the console says "built without irrKlang").

Command line:

```bash
cmake -S . -B build
cmake --build build --config Release
./build/SkywardRuins --seed 7
```

Options: `--seed N`, `--width W --height H`, `--no-vsync`, `--screen title|instructions|game`, `--smoke-test FRAMES`, `--screenshot FILE.bmp`.

## Testing

`sr_tests` (run with `ctest --output-on-failure`) has 35 tests and about 25,000 checks. They cover:
- AABB maths, the jump-reach formula, generator determinism, **every jump in 500 seeds being reachable**, no overlapping platforms, level structure, cube winding, the fly camera
- *(milestone 2)* landing exactly on a platform, walls stopping movement, push-out from overlaps, the player settling on the ground, **jump height matching the formula**, short hops when jump is released early, coyote time, riding a moving platform, and the orbit camera's limits
- *(milestone 2.5)* moving-platform movement matching the reported deltas, static platforms never moving, **the player staying on a generated moving platform for 5 seconds**, and a bounce reaching the predicted height
- *(milestone 3)* crystals collected only once, **the portal opening only after the last crystal**, the portal standing on the goal platform, and **every crystal in 300 seeds being reachable**; every pixel-font glyph being well formed
- *(milestone 4)* noise being deterministic, within −1..1 and smooth; terrain mesh size and unit-length normals; the water plane facing up; textures tiling seamlessly; the stone texture's block pattern
- *(milestone 5)* frustum culling keeping boxes in view, culling boxes behind, beside and beyond the camera, and keeping boxes that only partly reach into view; the crystal icon glyph
The game logic (`sr_core`) contains no OpenGL, which is why it can be tested without a window.

**Smoke test:** `SkywardRuins --smoke-test 300 --screenshot out.bmp` plays scripted input, saves the last frame and prints the draw calls and culling counts, so the whole pipeline (window, shaders, Assimp, rendering) is checked end to end. Debug builds also report OpenGL errors through `KHR_debug`.

## Playtesting

Playtesting runs in rounds. Each round tests one tagged build, records the results, and leads to fixes committed as `Playtest N fixes: …`. Problems found are tracked as GitHub issues labelled `playtest`.

| Document | Purpose |
|---|---|
| [Playtest plan](docs/playtesting/playtest-plan.md) | Goals, session steps (about 15 minutes per tester) and what to record |
| [Feedback form](docs/playtesting/feedback-form.md) | 13 rating questions (1–5), difficulty, and 5 open questions |
| [Round 1 results](docs/playtesting/round-1-results.md) | Ratings, times and falls, findings and the changes made |

| Round | When | Build | Testers | Status |
|---|---|---|---|---|
| 1 | Week of 7 Dec 2026 | *(tag)* | | Planned |

## Project layout

```
src/
  app/    App (main loop, screens), Menus (title + instructions), Hud and main()
  core/   Window (GLFW + GLAD), Input, GL debug output
  gfx/    Shader, Mesh, Model (Assimp), Texture, ShadowMap, Renderer, UiRenderer
  audio/  IAudio + irrKlang and silent versions
  game/   (no OpenGL) LevelGenerator, Level (moving platforms, crystals, portal), Physics (JumpPhysics + collision), Frustum, Player,
          OrbitCamera, FlyCamera, Primitives, AABB
  util/   Resource path lookup, PixelFont, Perlin noise, procedural textures
shaders/  lit, shadow, sky, ui (.vert/.frag)
assets/   models (OBJ/MTL) and sounds (WAV), generated by tools/gen_assets.py
tools/    gen_assets.py
tests/    Unit tests
external/ GLAD (generated for GL 4.5 core), GLM (bundled headers)
```

## Roadmap

| Milestone | Content | Status |
|---|---|---|
| 1 | Window, shaders, camera, sky, level generation | Done |
| 2 | Player controller, collision, fixed timestep, physics tests | Done |
| 2.5 | Moving platforms and bounce pads | Done |
| 3 | Crystals, exit portal and winning a level | Done |
| 4 | Shadow mapping, procedural terrain and textures, Assimp models | Done |
| 5 | Instancing, frustum culling, HUD, irrKlang audio, polish | Done |

## Libraries

| Library | Purpose |
|---|---|
| GLFW 3.3+ | Window, context, input |
| GLAD (GL 4.5 core) | OpenGL function loading (`external/glad`) |
| GLM 1.0.1 | Vector and matrix maths (header-only, bundled in `external/glm`, MIT licence) |
| Assimp 5.4 | Loading the OBJ/MTL models |
| irrKlang 1.6 | Sound effects and ambience (optional at build time) |

## Assets and credits

All models and sounds are original, generated by `tools/gen_assets.py` (run `python tools/gen_assets.py`). Textures are generated in code at start-up, and the font is hand-drawn in `util/PixelFont.cpp`. No third-party art or audio is used.

## AI use

*(To be filled in, in line with the module's AI-Assisted Development requirements.)*
