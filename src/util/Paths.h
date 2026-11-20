#pragma once
#include <string>

namespace sr {

// This part of the code finds the folder that contains shaders/, so the game runs whether
// it is started from Visual Studio, the build folder or the project root.
// Returns the path with a trailing separator, or throws if nothing is found.
std::string findResourceRoot(const char* argv0);

} // This part of the code is for the namespace sr
