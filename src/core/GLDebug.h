#pragma once

namespace sr {

// This part of the code is for the routes OpenGL driver errors/warnings to stderr via KHR_debug (core in GL 4.3+).
// Only active when the context was created as a debug context (Debug builds).
void enableGLDebugOutput();

} // This part of the code is for the namespace sr
