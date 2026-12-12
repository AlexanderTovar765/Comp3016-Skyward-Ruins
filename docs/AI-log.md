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
| 6 Dec | `628c97d` | Documentation and CI | Chose which of the suggested additions to make; asked for the limitations to be framed around learning OpenGL |
| 7 Dec | *(this commit)* | Playtest 1 fixes + high-score table | Ran playtest round 1 and turned the team's feedback into the 6 requests; asked for 3-initial high scores that stay saved |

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

### 8. Playtest 1 fixes (7 Dec)

- **I asked for** six changes from the round 1 feedback:
  1. the camera should face the same way as the player after a restart
  2. 3 lives, with levels cleared as the score
  3. new block types introduced as the score rises
  4. the texture on moving blocks shouldn't slide
  5. an occasional second path leading to an extra life
  6. a setting in the clouds, since the ground clashed with the name
- **The AI produced:**
  - `RunState` (lives, score, best) and a game-over screen
  - `App::faceForward`
  - four new platform types, one per level: crumbling, lift, cloud and ice
  - bonus side paths with a heart model and pick-up
  - a per-instance texture origin, fixing the sliding texture
  - the cloud sea, made from the existing Perlin terrain
  - new HUD elements, banners and sounds
  - 8 new tests (43 in total), with 3 existing tests updated for side paths
  - the round 1 results write-up
- **Checked by:**
  - AI: 43 tests passing; screenshots of every screen and every new platform type; a Debug build with no OpenGL errors; a check that all 122 of my comments were kept.
  - A new test found a real bug: clouds stopped being solid while they still looked full-size. The timing was fixed.
  - Me: ☐ built and played it in VS 2022, ☐ reached level 5, ☐ checked sound.
- **Decisions to note:**
  - R keeps your lives, so it can't be used to win them back.
  - N and B still change the seed but not the level (practice and testing).
  - The name stays: the ruins now float above clouds.
  - One of my comments was reworded because it was no longer true (`back() = goal`); its "This part of the code is for the…" wording was kept.
- **I changed / decided:**
- **I learned:**

### 9. High-score table (7 Dec)

- **I asked for:** at game over, the player types three characters for their high score, and it stays.
- **The AI produced:**
  - `HighScoreTable`: the top 10, kept in order, saved to and loaded from `highscores.txt`
  - initials entry on the game-over screen, where all keys go to the initials while typing
  - the table on the game-over screen and the top score on the title screen
  - a `--highscores FILE` option
  - 2 new tests (45 in total)
- **Checked by:**
  - AI: 45 tests passing; real key presses sent to the running game (typing, Backspace, Enter, then checking the saved file); a score landing 7th in a fuller table; the title screen; a Debug build with no OpenGL errors.
  - Me: ☐ tried it in VS 2022, ☐ closed and reopened the game to check the score stayed.
- **I changed / decided:**
- **I learned:**

### 10. HUD fixes from my own playing (10 Dec)

- **I noticed:** the top-right panel was too small for the "LEVEL … SCORE …" line, and the HUD had no way to show more than 5 lives.
- **The AI changed:**
  - The panel now measures its text with the pixel font and sizes itself to fit.
  - The life cap went from 5 to 9. Above 5 lives the HUD shows a heart and a count (e.g. "♥ X7").
  - The lives test now fills up to the cap instead of assuming 5.
- **Checked by:** AI: 45 tests passing; screenshots with 3, 5, 7 and 9 lives up to level 124 and score 123. Me: ☐ checked in VS 2022.
- **I changed / decided:**
- **I learned:**

### 11. Lightkeeper update: identity and narrative (10 Dec)

- **My idea:** the game felt like a tech demo. I came up with the premise:
  - the world below the clouds is a wasteland, so people live in the sky
  - above the clouds it is always dark, so the lighthouses must be kept lit
  - the player is the last scavenger, collecting light particles and bringing them to the lighthouse at the end
- **The AI suggested** ways to turn that into mechanics and visuals. I chose to cut the plan to two milestones and asked for the first.
- **The AI produced:**
  - a night palette with stars and a moon, blending to a warm relit palette when a lighthouse ignites (`RenderScene::worldLight`)
  - light particles in place of crystals, and the scavenger's carried light, which grows with each particle
  - lighthouse, lamp, orb and beam models in `gen_assets.py`
  - an additive glow pass for halos and the sweeping beams
  - the `Lighthouse` class (fuel, going out, ignition), the fuel meter and the ignition sequence
  - the story card, a story line per relit lighthouse, and the new title subtitle
  - 3 new tests (48 in total)
- **Checked by:**
  - AI: 48 tests passing; screenshots of every screen and every lighthouse state; a Debug build with no OpenGL errors, including during the ignition and beams; a test run with tiny fuel, so the lighthouse ran out and cost lives through to game over.
  - Two problems were found and fixed during the checks: the night was not dark enough, and halos and the carried light clipped to white against the white tower.
  - Me: ☐ played it in VS 2022.
- **I changed / decided:**
- **I learned:**

### 12. Milestone 1.5: the scavenger (12 Dec)

- **I asked for:** the player redesigned, because a robot no longer fitted the story. From three directions the AI offered (hooded wanderer, sky scavenger, lamp spirit), **I chose the hooded wanderer**.
- **The AI produced:**
  - a new `make_player` in `gen_assets.py`: cloak, hood with a drooping point, shadowed face with glowing eyes, scarf, boots, and a staff with a hanging lantern
  - a separate scarf-tail model, swung by run and fall speed in `App::buildScene`
  - the carried light moved from above the head into the lantern
  - new `cone` and offset `frustum` helpers in the generator
- **Checked by:**
  - AI: 48 tests passing; close-up screenshots from the front, side and behind while running, plus in-game shots; a Debug build with no OpenGL errors.
  - Fixed after the first look: the hood's point stood straight up like a wizard's hat, so it was rebuilt as a cone leaning backwards.
  - Me: ☐ played it in VS 2022.
- **Then I asked for:** the character to be more polished (I liked the shape-based look).
- **The AI produced:**
  - smooth-surface helpers (`surface`, `lathe`, `tube`, `ellipsoid`, `torus`) with per-vertex normals
  - a rebuilt character: a folded cloak, a shoulder cape, a belt and buckle, a hood rim, a scarf with a knot, tapered tails with a stripe and fringe, a round staff, and a separate lantern model
  - movement: the lantern swinging (`game/Pendulum`, with a test), the body leaning and bobbing
- **Checked by:** AI: 49 tests passing; close-ups from the front, side and back, and while running; a Debug build with no OpenGL errors. The hood's point was shortened after the side view looked like a horn.
- **Then I noticed:** the character looked antagonistic (a dark hood with a shadowed face and glowing eyes), and asked for a more light-hearted feel.
- **The AI changed:**
  - a visible round face with big shiny eyes, rosy cheeks and a small smile
  - the eyes as a separate model, so they can blink every few seconds
  - a warm teal cloak with a cream cape and hood rim, and a bigger, rounder hood with a pom-pom
- **Checked by:** AI: close-ups of the face and from three-quarters. The face first intersected the inside of the hood, leaving a band across the forehead; it was rebuilt as a flatter disc that sits in front of the hood.
- **I changed / decided:**
- **I learned:**

### 13. Cosy pass: Little Lantern (12 Dec)

- **I decided:** the name Skyward Ruins no longer fitted after the character redesign. From the AI's list of name ideas I chose **Little Lantern**, and I rename the repository myself.
- **I asked for:** ideas to make the game cosier while keeping its fundamentals. From seven suggestions I chose four:
  1. a gentler story and wording
  2. homely platforms
  3. kinder falls with lantern lives
  4. a softer UI
- **The AI produced:**
  - a rewritten intro, relit lines and on-screen text
  - wooden plank tops with moss and flowers, and crate, cloud and frost looks (`lit.frag`)
  - cloud puff, lamp post and bunting models
  - `game/Decor`, which places the decorations, with a test
  - a cloud puff and pop when you tumble, lantern life icons (a new glyph) and a spare-lantern pick-up
  - rounded UI panels via a signed distance function in `ui.frag`, and the candle fuel meter
  - the README rewrite
- **Checked by:**
  - AI: 50 tests passing; screenshots of every screen and platform type, a tumble, the spare lantern, game over and the high scores; a Debug build with no OpenGL errors.
  - Fixed during the checks: dark spots on top of the clouds (normals at the poles of rounded shapes), and the instructions key crowding the prompt.
  - Me: ☐ played it in VS 2022.
- **I changed / decided:**
- **I learned:**

---

## Lecture notes (study aid, not submitted code)

The AI summarised the Week 6 (Intro to OpenGL), Week 8 (Camera and Movement) and Week 9 (PCG and Models) slides into revision notes. It also mapped each lecture topic to where it appears in this project.
