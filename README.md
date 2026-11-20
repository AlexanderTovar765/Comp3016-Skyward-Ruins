# Skyward Ruins

A procedurally generated 3D platformer in C++17 and **OpenGL 4.5 (core profile)**, built for COMP3016 Immersive Game Technologies.

**Current milestone (1 of 5): window, shaders, camera, procedural sky and level generation.**
The game opens a window, generates a winding path of floating platforms from a seed and draws it under a procedural sky. You can fly around the path to inspect it. The player, physics, lighting with shadows, models, sound and HUD arrive in later milestones (see [Roadmap](#roadmap)).

![screenshot](docs/screenshot.png)

## Controls

| Action | Key |
|---|---|
| Look around | Mouse |
| Fly | WASD |
| Fly up / down | E / Q |
| Fly faster | Hold Shift |
| Free / capture the mouse | Tab |
| Next / previous seed | N / B |
| Wireframe | F1 |
| Screenshot (.bmp) | F12 |
| Quit | Esc |

## What's in this milestone

| Feature | Where | Notes |
|---|---|---|
| Window and OpenGL 4.5 core context | `core/Window` | GLFW window, GLAD loads the GL functions, KHR_debug error output in Debug builds |
| Input | `core/Input` | Keyboard state, "pressed this frame" and mouse movement |
| Shader loading | `gfx/Shader` | Compiles and links external `.vert`/`.frag` files, reports errors, caches uniform locations |
| Meshes | `gfx/Mesh`, `game/Primitives` | VAO + VBO + EBO. The cube's geometry is built on the CPU (`MeshData`) and uploaded |
| Procedural sky | `shaders/sky.*` | Full-screen triangle; gradient, sun, value-noise clouds and haze below the horizon |
| Lighting | `shaders/lit.*` | Blinn-Phong sun, hemisphere ambient, face-edge darkening, fog, ACES tone mapping |
| **Procedural level generation** | `game/LevelGenerator` | Seeded random walk of platforms. Gaps and height steps come from the jump's projectile formula (`JumpPhysics`), and every jump is checked for reachability before a platform is accepted |
| Fly camera | `game/FlyCamera` | Mouse-look and WASD flying, for inspecting levels |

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

`sr_tests` (run with `ctest --output-on-failure`) has 10 tests and about 2,600 checks. They cover AABB maths, the jump-reach formula, generator determinism, **every jump in 500 seeds being reachable**, no overlapping platforms, level structure, cube winding, and the fly camera.
The game logic (`sr_core`) contains no OpenGL, which is why it can be tested without a window.

## Project layout

```
src/
  app/    App (main loop) and main()
  core/   Window (GLFW + GLAD), Input, GL debug output
  gfx/    Shader, Mesh, Renderer
  game/   (no OpenGL) LevelGenerator, Physics (JumpPhysics), FlyCamera, Primitives, AABB
  util/   Resource path lookup
shaders/  lit, sky (.vert/.frag)
tests/    Unit tests
external/ GLAD (generated for GL 4.5 core)
```

## Roadmap

1. **Window, shaders, camera, sky, level generation** ← this milestone
2. Player controller, collision, fixed timestep, physics tests
3. Moving platforms, bounce pads, crystals, portal
4. Shadow mapping, procedural terrain and textures, Assimp models
5. Instancing, frustum culling, HUD, irrKlang audio, polish

## Libraries

| Library | Purpose |
|---|---|
| GLFW 3.3+ | Window, context, input |
| GLAD (GL 4.5 core) | OpenGL function loading (`external/glad`) |
| GLM | Vector and matrix maths |

## AI use

*(To be filled in, in line with the module's AI-Assisted Development requirements.)*
