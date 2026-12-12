#include "game/Decor.h"

#include <cstdint>

namespace sr {

namespace {

// A small, fixed hash: the same platform in the same level always gets the same answer.
uint32_t mix(uint32_t a, uint32_t b) {
    uint32_t h = a * 0x9E3779B1u ^ (b + 0x7F4A7C15u + (a << 6) + (a >> 2));
    h ^= h >> 15;
    h *= 0x2C1B3C6Du;
    h ^= h >> 12;
    return h;
}

} // namespace

std::vector<Decoration> placeDecorations(const LevelDesc& level) {
    std::vector<Decoration> out;
    for (size_t i = 0; i < level.platforms.size(); ++i) {
        const PlatformDesc& p = level.platforms[i];
        const glm::vec3 h = p.halfExtents;
        const float top = p.top();

        // Bunting along the far (-Z) edge of the start and goal platforms.
        if (p.type == PlatformType::Start || p.type == PlatformType::Goal) {
            Decoration d;
            d.kind = Decoration::Kind::Bunting;
            d.platform = static_cast<int>(i);
            d.a = {p.centre.x - h.x + kDecorInset, top, p.centre.z - h.z + kDecorInset};
            d.b = {p.centre.x + h.x - kDecorInset, top, p.centre.z - h.z + kDecorInset};
            out.push_back(d);
            continue;
        }

        // A lamp post on about one in three of the bigger ordinary platforms, in a corner
        // (chosen by the hash), so it never stands in the middle of the way.
        if (p.type != PlatformType::Normal || h.x < kLampPostMinHalfSize || h.z < kLampPostMinHalfSize) {
            continue;
        }
        const uint32_t r = mix(level.seed, static_cast<uint32_t>(i));
        if (r % 3 != 0) {
            continue;
        }
        const float sx = (r & 8u) ? 1.0f : -1.0f;
        const float sz = (r & 16u) ? 1.0f : -1.0f;
        Decoration d;
        d.kind = Decoration::Kind::LampPost;
        d.platform = static_cast<int>(i);
        d.a = {p.centre.x + sx * (h.x - kDecorInset), top, p.centre.z + sz * (h.z - kDecorInset)};
        out.push_back(d);
    }
    return out;
}

} // namespace sr
