#pragma once
#include <vector>

#include <glm/glm.hpp>

#include "game/LevelGenerator.h"

namespace sr {

// Cosy decorations (Little Lantern): lamp posts on some of the bigger platforms, and
// bunting along an edge of the start and goal platforms. Purely for looks: the player
// walks straight through them. Worked out from the level description alone (no OpenGL,
// no randomness beyond the level's seed), so the same level always looks the same and
// the placement can be unit-tested.
struct Decoration {
    enum class Kind { LampPost, Bunting };
    Kind kind = Kind::LampPost;
    int platform = 0;   // which platform it stands on
    glm::vec3 a{0.0f};  // lamp post: where it stands; bunting: where its first pole stands
    glm::vec3 b{0.0f};  // bunting: where its second pole stands (unused for lamp posts)
};

// Platforms must be at least this big (half-size, both ways) for a lamp post.
constexpr float kLampPostMinHalfSize = 1.2f;
// How far in from a platform's edge decorations stand.
constexpr float kDecorInset = 0.3f;

std::vector<Decoration> placeDecorations(const LevelDesc& level);

} // namespace sr
