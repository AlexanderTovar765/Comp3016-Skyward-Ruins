// This part of the code provides info for Little Lantern (formerly Skyward Ruins) - a procedurally generated 3D platformer in C++ / OpenGL 4.5.
// Milestone 1: window, shaders, fly camera, procedural sky and level generation.
// Milestone 2: player controller, collision, fixed-timestep physics, third-person camera.
// Milestone 2.5: moving platforms and bounce pads.
// Milestone 3: crystals, exit portal and winning a level.
// Lightkeeper update: the story (light particles, a lighthouse that burns down and is
// ignited, night and a relit golden sky, an intro card).
// Playtest round 1 fixes: lives and score, new platform types by level, bonus paths
// with extra lives, a sea of clouds below, and the camera facing forward after a restart.
//
// Command line (all optional):
//   --seed N            generate level seed N (default 1)
//   --width W --height H
//   --no-vsync          uncapped frame rate
//   --smoke-test N      render N frames with scripted input, then exit
//   --screenshot FILE   with --smoke-test: save the final frame as a .bmp
//   --level N           start the run on level N (to try the later platform types)
//   --highscores FILE   where to save the high-score table (default: highscores.txt next to the shaders)
//   --screen NAME       start on "title" (default), "story", "instructions", "game" or "gameover"

#include "app/App.h"
#include "util/Paths.h"

#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <exception>
#include <string>

int main(int argc, char** argv) {
    sr::AppOptions options;
    for (int i = 1; i < argc; ++i) {
        const std::string arg = argv[i];
        const bool hasValue = i + 1 < argc;
        if (arg == "--seed" && hasValue) {
            options.seed = static_cast<uint32_t>(std::strtoul(argv[++i], nullptr, 10));
        } else if (arg == "--width" && hasValue) {
            options.width = std::atoi(argv[++i]);
        } else if (arg == "--height" && hasValue) {
            options.height = std::atoi(argv[++i]);
        } else if (arg == "--no-vsync") {
            options.vsync = false;
        } else if (arg == "--smoke-test" && hasValue) {
            options.smokeTestFrames = std::atoi(argv[++i]);
        } else if (arg == "--level" && hasValue) {
            options.startLevel = std::max(1, std::atoi(argv[++i]));
        } else if (arg == "--screen" && hasValue) {
            options.startScreen = argv[++i];
        } else if (arg == "--screenshot" && hasValue) {
            options.screenshotPath = argv[++i];
        } else if (arg == "--highscores" && hasValue) {
            options.highScoreFile = argv[++i];
        } else {
            std::fprintf(stderr, "Unknown or incomplete argument: %s\n", arg.c_str());
            return 2;
        }
    }

    try {
        sr::App app(options, sr::findResourceRoot(argc > 0 ? argv[0] : nullptr));
        return app.run();
    } catch (const std::exception& e) {
        std::fprintf(stderr, "Fatal error: %s\n", e.what());
        return 1;
    }
}
