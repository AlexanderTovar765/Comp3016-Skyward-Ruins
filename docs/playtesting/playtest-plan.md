# Playtest plan: Skyward Ruins

## Goals

What each round should find out:

1. Do players understand the goal (collect every crystal, then enter the portal) **from the title and instructions screens alone**?
2. Do the controls and the jump feel **responsive and fair**?
3. Is the **camera** easy to control, and can players judge **where they will land**?
4. Do the **generated levels** feel fair (no impossible or frustrating jumps), and is the difficulty right?
5. Are the **crystals, the locked/open portal and the HUD** clear?
6. Does the game run smoothly on the test machines? Are there any **bugs**?

## Build

| | |
|---|---|
| Version tested | *(release tag, e.g. `v1.0-playtest1`, and commit hash)* |
| Machine(s) | *(e.g. lab PC, Windows 11, GPU model)* |
| Sound | *(on with irrKlang / off)* |

## Testers

- Target: **5 testers**, with a mix of people who play games often and people who rarely do.
- Testers are anonymous (T1, T2, …). No personal data is recorded.
- Testers can stop at any time.

## Session (about 15 minutes per tester)

1. **First play, no help (5 min).** Start the game on the title screen. The tester reads the instructions and plays **seed 1** until they finish the level or 5 minutes pass. Ask them to think aloud. **Don't explain anything unless they are completely stuck**; note it if you do.
2. **Second level (5 min).** Press N for a new seed and play it. This shows whether they improve once they understand the game.
3. **Feature check (2 min).** Toggle **F3** (shadows) and **F4** (landing marker) and ask whether either helps them judge jumps.
4. **Feedback form (3 min).** The tester fills in [the feedback form](feedback-form.md).

## What to record during each session

Copy this table for each tester:

| Tester | Seed | Finished? | Time (from the level-complete screen) | Falls | Where they fell / got stuck | Help given? | Bugs seen | Notable quotes |
|---|---|---|---|---|---|---|---|---|
| T1 | 1-10 | 10 Levels | 24 Sec LVL1 | 6 Overall | Test falls, no stuck | None | None | "Bit repetitive" |
| T2 | 1-7 | 7 Levels | 49 Sec LVL1 | 8 Overall | Test falls, no stuck | None | Texture moves on moving block | "I like how the robot squishes when you bounce" |
| T3 | 1-9 | 9 Levels | 30.5 Sec LVL1 | None | N/A | None | Texture moves on moving block | "Is the stone supposed with the block or not" |

## After the round

1. Summarise the results in [round-1-results.md](round-1-results.md).
2. Create a GitHub issue (label `playtest`) for each problem found.
3. Fix the most important ones, and commit with messages like `Playtest 1 fixes: … (fixes #N)`.
4. Run round 2 with the fixed build, ideally with some new testers, and compare the numbers.
