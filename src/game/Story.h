#pragma once
#include <string>
#include <vector>

namespace sr::story {

// The story (Lightkeeper update), kept in one place so it's easy to edit. All text is
// in capitals because the pixel font only has capital letters.

// The story was rewritten to feel cosy when the game became Little Lantern.
// The intro card shown between the title and the instructions.
const std::vector<std::string>& intro();

// One line for the level-complete screen after relighting lighthouse `level` (1, 2, 3...).
// After the last written line they repeat.
const std::string& relitLine(int level);

} // namespace sr::story
