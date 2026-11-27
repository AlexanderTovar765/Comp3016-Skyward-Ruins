# Skyward Ruins

A procedurally generated 3D platformer in C++17 and **OpenGL 4.5 (core profile)**, built for COMP3016 Immersive Game Technologies.

**Current milestone (2.5 of 5): moving platforms and bounce pads.**
A winding path of floating platforms is generated from a seed and drawn under a procedural sky. You control a small explorer (a red box for now) and run and jump along the path. Blue platforms swing from side to side and carry you with them; orange bounce pads launch you up to higher platforms. Falling off sends you back to the last platform you stood on. Crystals, the exit portal, shadows, models, sound and the HUD arrive in later milestones (see [Roadmap](#roadmap)).

![screenshot](docs/screenshot.png)

## Controls

| Action | Key |
|---|---|
| Move | WASD / arrow keys (or left stick) |
| Jump (hold for higher) | Space (or A) |
| Orbit camera | Mouse, Q / E (or right stick) |
| Zoom | Scroll wheel |
| Free / capture the mouse | Tab |
| Back to the start | R |
| Next / previous seed | N / B |
| Free-fly debug camera | F2 (then WASD to fly, E / Q up / down, Shift faster) |
| Wireframe | F1 |
| Screenshot (.bmp) | F12 |
| Quit | Esc |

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

Platform colours show their type: green = start, sand = normal, blue = moving, orange = bounce pad, purple = goal.

## Building (Visual Studio 2022)

1. **File → Open → Folder…** and choose this folder.
2. Visual Studio configures CMake automatically. The first time, **GLFW and GLM are downloaded** from their official GitHub repositories.
3. Choose **SkywardRuins.exe** as the startup item and press **F5**. The shaders are copied next to the executable on every build.

Command line:

```bash
cmake -S . -B build
cmake --build build --config Release
./build/SkywardRuins --seed 7
```

Options: `--seed N`, `--width W --height H`, `--no-vsync`, `--smoke-test FRAMES`, `--screenshot FILE.bmp`.

## Testing

`sr_tests` (run with `ctest --output-on-failure`) has 23 tests and about 2,700 checks. They cover:
- AABB maths, the jump-reach formula, generator determinism, **every jump in 500 seeds being reachable**, no overlapping platforms, level structure, cube winding, the fly camera
- *(milestone 2)* landing exactly on a platform, walls stopping movement, push-out from overlaps, the player settling on the ground, **jump height matching the formula**, short hops when jump is released early, coyote time, riding a moving platform, and the orbit camera's limits
- *(milestone 2.5)* moving-platform movement matching the reported deltas, static platforms never moving, **the player staying on a generated moving platform for 5 seconds**, and a bounce reaching the predicted height
The game logic (`sr_core`) contains no OpenGL, which is why it can be tested without a window.

## Project layout

```
src/
  app/    App (main loop) and main()
  core/   Window (GLFW + GLAD), Input, GL debug output
  gfx/    Shader, Mesh, Renderer
  game/   (no OpenGL) LevelGenerator, Level (moving platforms), Physics (JumpPhysics + collision), Player,
          OrbitCamera, FlyCamera, Primitives, AABB
  util/   Resource path lookup
shaders/  lit, sky (.vert/.frag)
tests/    Unit tests
external/ GLAD (generated for GL 4.5 core)
```

## Roadmap

| Milestone | Content | Status |
|---|---|---|
| 1 | Window, shaders, camera, sky, level generation | Done |
| 2 | Player controller, collision, fixed timestep, physics tests | Done |
| 2.5 | Moving platforms and bounce pads | **This milestone** |
| 3 | Crystals, exit portal and winning a level | |
| 4 | Shadow mapping, procedural terrain and textures, Assimp models | |
| 5 | Instancing, frustum culling, HUD, irrKlang audio, polish | |

## Libraries

| Library | Purpose |
|---|---|
| GLFW 3.3+ | Window, context, input |
| GLAD (GL 4.5 core) | OpenGL function loading (`external/glad`) |
| GLM | Vector and matrix maths |

## AI use

*(To be filled in, in line with the module's AI-Assisted Development requirements.)*
