# Playtest round 1: results

*The findings and changes below are filled in. The ratings, times and tester details still need adding from the feedback forms. Keep the numbers so round 2 can be compared against them.*

| | |
|---|---|
| Date(s) | 7 December 2026 |
| Build | `628c97d` ("Documentation and CI") |
| Testers | *(number, and a one-line mix, e.g. "5: 3 frequent gamers, 2 occasional")* |

## Ratings (1–5)

| # | Statement | T1 | T2 | T3 | T4 | T5 | Average |
|---|---|---|---|---|---|---|---|
| 1 | Understood the goal | | | | | | |
| 2 | Controls easy to learn | | | | | | |
| 3 | Jumping responsive and fair | | | | | | |
| 4 | Camera easy to control | | | | | | |
| 5 | Could judge landings | | | | | | |
| 6 | Level layouts fair | | | | | | |
| 7 | Crystals easy to spot | | | | | | |
| 8 | Portal state clear | | | | | | |
| 9 | HUD easy to read | | | | | | |
| 10 | Ran smoothly | | | | | | |
| 11 | Sound added to the game | | | | | | |
| 12 | Enjoyed playing | | | | | | |
| 13 | Would play another level | | | | | | |

**Difficulty:** *(how many chose each option)*
**Shadows / landing marker helped:** *(how many chose each option)*

## Performance in play

| Tester | Seed | Finished? | Time | Falls | Help needed? |
|---|---|---|---|---|---|
| T1 | 1 | | | | |

*Average time on seed 1:* ____ *Average falls on seed 1:* ____

## Findings

Most important first. "Severity": **high** = stops players or breaks the game, **medium** = frustrates them, **low** = polish.

| # | Problem | Testers affected | Evidence (quote / observation / rating) | Severity | GitHub issue |
|---|---|---|---|---|---|
| F1 | After pressing R, the camera doesn't face the same way as the player, which throws players off | / 5 | The camera kept its old direction while the level reset, so players restarted facing sideways or backwards | medium | # |
| F2 | No lives, so the game feels endless with no sense of score | / 5 | A fall only added to a falls counter. Nothing was at stake, and there was no score at the end | high | # |
| F3 | No platform variety: normal, moving and bounce are all seen in level 1 and nothing new comes after | / 5 | Every platform type appears on the first level, so later levels offer nothing new | medium | # |
| F4 | The texture slides across moving platforms instead of staying still on them | / 5 | Noticed while riding the blue platforms | low | # |
| F5 | Suggestion: a second path now and then that doesn't lead to the end but to an extra life | / 5 | Suggested alongside F2: a reason to explore off the main path | low | # |
| F6 | The name "Skyward Ruins" doesn't fit, because you can see the ground. Suggestion: floating clouds | / 5 | The landscape and water far below made the setting feel grounded rather than in the sky | medium | # |

## What went well

-

## Changes made after this round

All six findings were acted on in one commit, *Playtest 1 fixes*.

| Finding | Change | Where | Checked by |
|---|---|---|---|
| F1 camera after restart | After a restart, a fall, a new level, or entering the game from the menus, the player and camera both turn towards the next platform (back towards the main path at the end of a side path) | `App::faceForward`, `OrbitCamera::yawLookingAlong` | Test `camera_faces_along_the_path_after_restart`; screenshots |
| F2 lives and score | 3 lives (up to 9 after a later change; the HUD shows a heart and a count above 5). A fall costs one; losing the last is **game over**, showing levels cleared and the best score. Score = levels cleared. Hearts, level and score are on the HUD, with "2 LIVES LEFT" / "+1 LIFE" messages. R keeps your lives, so it can't be used to win them back | `game/RunState`, `app/Hud` | Test `run_has_three_lives_and_scores_levels_cleared` |
| F3 block variety | One new platform type per level: **crumbling** (level 2), **lift** (3), **cloud** that vanishes for a moment (4), **ice** (5). The new type always appears on its first level, with a banner explaining it. Levels also get 2 platforms longer each time (up to +8) | `LevelGenerator::generate`, `Level::update` | Tests `new_platform_types_appear_level_by_level`, `crumbling_platform_falls_then_comes_back`, `cloud_platform_vanishes_and_returns_on_a_cycle`, `lift_counts_as_reachable_at_its_best_height`, `ice_is_slippery`. Reachability now tested on levels 1–6 |
| F4 sliding texture | Each platform instance carries its resting centre, and the shader textures with the position relative to it, so the texture is pinned to the platform | `InstanceData::extra`, `shaders/lit.vert` | Visual check |
| F5 extra-life side path | About half of levels get a 2–3 platform side path with a heart at the end. Every jump on it is checked in both directions | `addBranch` in `LevelGenerator.cpp` | Test `bonus_paths_lead_to_an_extra_life`; both-way reachability in `every_generated_jump_is_reachable` |
| F6 ground vs. name | The ground and water were replaced by a procedural **sea of clouds**: the same Perlin-noise height field, squeezed into billows and shaded as cloud. The sky below the horizon is now a pale haze, and the title reads "a procedural platformer above the clouds". The name stays | `Renderer::setCloudSea`, `lit.frag`, `sky.frag` | Screenshots |

Found while making these changes: a cloud platform briefly stopped being solid while it still looked full-size, so you could fall through something you could see. The new cloud test caught it. Clouds now stay solid until they have shrunk to half size.

**Added afterwards (my request, building on F2):** a **high-score table**. At game over, a score that makes the top 10 asks for three initials, and the table is saved to a file so it stays between sessions. The top score is shown on the title screen.

**For round 2:** check that players notice and understand the new-platform banners, whether 3 lives feels fair, whether side paths are found, and whether ice and clouds feel fair or frustrating.

## Quotes worth keeping

> 
