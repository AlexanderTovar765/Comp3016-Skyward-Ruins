# AI development log: Skyward Ruins

The brief permits and encourages AI use, provided I can explain and justify everything I submit. This log records every use: what I asked for, what the AI produced, how it was checked, and what I changed, decided and learned.

| | |
|---|---|
| **Tool** | Claude (Anthropic), through claude.ai |
| **Period** | 12 November 2026 – January 2027 |
| **Used for** | Generating code, shaders, tests and build setup milestone by milestone; drafting the proposal and documentation; diagnosing build problems; summarising lecture slides into revision notes |
| **Not used for** | *(e.g. the report's reflection, playtest feedback — fill in)* |

## Summary

| Date | Commit | Work | My part |
|---|---|---|---|
| 12 Nov | — | Concept, prototype and proposal draft | Chose the concept and toolchain; decided to build up the project milestone by milestone |
| 20 Nov | `7751fa5` | Milestone 1: window, shaders, fly camera, sky, level generation | Added explanatory comments throughout the code |
| 24 Nov | `b2c2398` | Milestone 2: player, collision, physics, third-person camera | |
| 27 Nov | `0e645eb` | Milestone 2.5: moving platforms, bounce pads | Split milestone 3 into two smaller pushes |
| 30 Nov | `e8d348f` | Milestone 3: crystals, portal, winning, title and instructions screens | Found the build failure on a university PC; asked for the menu screens |
| 3 Dec | `a880903` | Milestone 4: shadows, terrain, textures, Assimp models | |
| 6 Dec | `b696fe6` | Milestone 5: instancing, culling, HUD, sound, polish | Cross-checked against the proposal; chose which changes to fix and which to justify |
| 6 Dec | `51704d9` | Playtesting preparation | Planned round 1 |
| 6 Dec | *(this commit)* | Documentation and CI | |

*Add later work (playtest fixes, report, video) as new entries below.*

---

## Entries

Each entry has the same fields. The **"I changed / decided"** and **"I learned"** parts are mine to fill in; they're the evidence that I understand the work.

### 0. Concept, prototype and proposal (12 Nov)

- **I asked for:** an interactive OpenGL 4 project in C++ meeting the CW2 brief.
- **The AI asked me** about the proposal status, the concept, the toolchain and the rubric. **I chose:** a 3D platformer, with Visual Studio 2022 + GLFW + GLAD.
- **The AI produced:** a complete prototype and a proposal draft (concept, original features, libraries for approval, architecture, roadmap).
- **Checked by:** the AI built it on Linux, ran 23 unit tests and inspected rendered screenshots.
- **I changed / decided:**
  - Not to push the full prototype at once, but to rebuild it in milestones and commit each one.
  - *(proposal edits, approval outcome — fill in)*
- **I learned:**

### 1. Milestone 1 (20 Nov, `7751fa5`)

- **I asked for:** a smaller first version, just level generation and the sky, that runs in Visual Studio 2022.
- **The AI produced:** the window and input (`core/`), shader loading, `Mesh`, `Renderer`, the procedural sky, `LevelGenerator` with `JumpPhysics`, `FlyCamera`, and 10 unit tests.
- **Checked by:** AI: build with no warnings, 10 tests passing, screenshots, a Debug build with no OpenGL errors. Me: ☐ built and ran it in VS 2022.
- **I changed / decided:**
  - Added explanatory comments ("This part of the code is for…") throughout the code before pushing.
  - *(any other changes)*
- **I learned:**

### 2. Milestone 2 (24 Nov, `b2c2398`)

- **I asked for:** the next milestone, built on my GitHub version without removing my changes.
- **The AI produced:** `Player` (acceleration, variable jump height, coyote time, jump buffering), collision with anti-tunnelling (`Physics`), the fixed 120 Hz timestep with interpolation, `OrbitCamera`, checkpoints, and 9 new tests (19 in total).
- **Checked by:** AI: 19 tests, screenshots, Debug GL check. Me: ☐ built and ran it in VS 2022.
- **I changed / decided:**
- **I learned:**

### 2.5. Milestone 2.5 (27 Nov, `0e645eb`)

- **I asked for:** milestone 3 split in two, with half now and half another day.
- **The AI produced:** `Level` (moving platforms that carry the player), bounce pads, and 4 new tests (23 in total), including a 5-second ride on a generated moving platform.
- **Checked by:** AI: 23 tests, Debug GL check. Me: ☐ built and ran it in VS 2022.
- **I changed / decided:**
- **I learned:**

### 3. Milestone 3 (30 Nov, `e8d348f`)

- **I asked for:** milestone 3, then a title screen leading to instructions and then the game. I also reported a CMake error on a university PC ("could not find git").
- **The AI produced:**
  - crystals, the exit portal, the win state and emissive glow
  - a build fix: GLFW downloaded as a zip, GLM bundled in `external/glm`
  - the title and instructions screens, with a hand-drawn pixel font and batched 2D drawing
  - 5 new tests (28 in total)
- **Checked by:** AI: 28 tests, real key presses sent to the running game to check the menu flow, Debug GL check. Me: ☐ built and ran it in VS 2022 on the university PC.
- **I changed / decided:**
  - Asked for the menu screens, which were not in the proposal.
  - *(any other changes)*
- **I learned:**

### 4. Milestone 4 (3 Dec, `a880903`)

- **I asked for:** milestone 4.
- **The AI produced:**
  - shadow mapping (`ShadowMap`, shadow pass, PCF, texel snapping) and the landing marker
  - Perlin noise, procedural terrain and water
  - procedural textures with triplanar mapping
  - Assimp loading (`Model`), with OBJ/MTL models made by `tools/gen_assets.py`
  - point lights, F3 and F4 toggles, and 5 new tests (33 in total)
- **Checked by:** AI: 33 tests, a shadows on/off screenshot comparison, a build with Git hidden and Assimp downloaded as a zip, Debug GL check. Me: ☐ built and ran it in VS 2022.
- **I changed / decided:**
- **I learned:**

### 5. Milestone 5 (6 Dec, `b696fe6`)

- **I asked for:** the last milestone. Then I asked for a check against everything needed for a high mark, and a cross-check against my proposal.
- **The AI produced:**
  - instanced rendering, frustum culling and the HUD
  - irrKlang audio behind `IAudio`, with a silent fallback, and synthesised sound effects
  - squash and stretch, and a grey locked portal
  - 2 new tests (35 in total)
  - after the cross-check: R changed to fully restart the level, as the proposal says
- **Checked by:**
  - AI: 35 tests, HUD, win and locked-portal screenshots, culling counts (1/22 platforms drawn when facing away), and the irrKlang code compiled against the SDK's signatures. It could not test with the real irrKlang SDK.
  - Me: ☐ built and ran it in VS 2022, ☐ tested sound with the irrKlang SDK.
- **I changed / decided:**
  - Fix the R key to match the proposal.
  - Keep the other differences and justify them in the README and report ("Changes from the proposal").
- **I learned:**

### 6. Playtesting preparation (6 Dec, `51704d9`)

- **I asked for:** what to add to the repository for playtesting, then a folder to commit.
- **The AI produced:** a playtest plan, a feedback form (13 ratings and 5 open questions), a results template, and the README's Playtesting section.
- **I changed / decided:** run round 1 in the week of 7 December. *(changes to the questions)*
- **I learned:**

### 7. Documentation and CI (6 Dec)

- **I asked for:** additions to the repository that could raise the mark. I chose 6 of the suggestions, and asked for the limitations to be framed around this being my first OpenGL project.
- **The AI produced:**
  - this log's structure and its factual entries
  - the README sections on changes from the proposal, architecture (UML), performance, and limitations and future work
  - a GitHub Actions workflow that builds on Windows and Linux and runs the tests
- **I changed / decided:**
- **I learned:**

---

## Lecture notes (study aid, not submitted code)

The AI summarised the Week 6 (Intro to OpenGL), Week 8 (Camera and Movement) and Week 9 (PCG and Models) slides into revision notes. It also mapped each lecture topic to where it appears in this project.
