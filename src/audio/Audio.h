#pragma once
#include <memory>
#include <string>

namespace sr {

enum class Sound { Jump, Land, Collect, Bounce, Fall, PortalOpen, Win, ExtraLife, Crumble, GameOver };

// Audio interface. The game only talks to this, so the irrKlang backend can
// be swapped for a silent one (no SDK installed, automated tests) without
// touching game code.
class IAudio {
public:
    virtual ~IAudio() = default;
    virtual void play(Sound sound) = 0;
    virtual void startAmbience() = 0;
    virtual void setMuted(bool muted) = 0;
    virtual bool isMuted() const = 0;
};

// Returns the irrKlang implementation when built with SR_USE_IRRKLANG and the
// device opens, otherwise a silent implementation.
std::unique_ptr<IAudio> createAudio(const std::string& soundDirectory);

} // namespace sr
