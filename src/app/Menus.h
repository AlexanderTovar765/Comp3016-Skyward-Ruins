#pragma once
#include <string>

namespace sr {

class UiRenderer;

// The menu screens shown before the game. Each draws on top of the 3D level,
// which keeps turning slowly in the background. Layouts scale with window height.
namespace menus {


// `topScore` is the best entry in the high-score table, e.g. "ABC  7" (empty if none yet).
void drawTitle(UiRenderer& ui, float time, const std::string& topScore);
void drawInstructions(UiRenderer& ui, float time);

} // namespace menus
} // namespace sr
