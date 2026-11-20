#include "util/Paths.h"

#include <filesystem>
#include <stdexcept>
#include <vector>

namespace fs = std::filesystem;

namespace sr {

std::string findResourceRoot(const char* argv0) {
    std::vector<fs::path> candidates = {fs::current_path()};
    if (argv0) {
        std::error_code ec;
        const fs::path exe = fs::absolute(argv0, ec);
        if (!ec) {
            candidates.push_back(exe.parent_path());
        }
    }
    candidates.push_back(fs::current_path() / "..");
    candidates.push_back(fs::current_path() / ".." / "..");
#ifdef SR_SOURCE_DIR
    candidates.emplace_back(SR_SOURCE_DIR);
#endif

    for (const fs::path& dir : candidates) {
        if (fs::exists(dir / "shaders" / "lit.vert")) {
            return (fs::canonical(dir) / "").string();
        }
    }
    throw std::runtime_error("Could not find the shaders/ folder next to the executable");
}

} // This part of the code is for the namespace sr
