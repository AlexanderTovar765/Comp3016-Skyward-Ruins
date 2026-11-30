#pragma once

namespace sr {

class UiRenderer;

// The menu screens shown before the game. Each draws on top of the 3D level,
// which keeps turning slowly in the background. Layouts scale with window height.
namespace menus {

void drawTitle(UiRenderer& ui, float time);
void drawInstructions(UiRenderer& ui, float time);

} // namespace menus
} // namespace sr
