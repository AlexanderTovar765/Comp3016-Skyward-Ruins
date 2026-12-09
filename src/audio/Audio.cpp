#include "audio/Audio.h"

#include <cstdio>
#include <string>
#include <utility>

#ifdef SR_USE_IRRKLANG
#include <irrKlang.h>
#endif

namespace sr {

namespace {

#ifdef SR_USE_IRRKLANG
const char* fileFor(Sound s) {
    switch (s) {
    case Sound::Jump:       return "jump.wav";
    case Sound::Land:       return "land.wav";
    case Sound::Collect:    return "collect.wav";
    case Sound::Bounce:     return "bounce.wav";
    case Sound::Fall:       return "fall.wav";
    case Sound::PortalOpen: return "portal.wav";
    case Sound::Win:        return "win.wav";
    case Sound::ExtraLife:  return "extra_life.wav";
    case Sound::Crumble:    return "crumble.wav";
    case Sound::GameOver:   return "game_over.wav";
    }
    return "";
}
#endif

class SilentAudio final : public IAudio {
public:
    void play(Sound) override {}
    void startAmbience() override {}
    void setMuted(bool muted) override { m_muted = muted; }
    bool isMuted() const override { return m_muted; }

private:
    bool m_muted = false;
};

#ifdef SR_USE_IRRKLANG
class IrrKlangAudio final : public IAudio {
public:
    IrrKlangAudio(irrklang::ISoundEngine* engine, std::string dir) : m_engine(engine), m_dir(std::move(dir)) {
        // Preload so the first play of each effect has no disk hitch.
        for (Sound s : {Sound::Jump, Sound::Land, Sound::Collect, Sound::Bounce, Sound::Fall, Sound::PortalOpen,
                        Sound::Win, Sound::ExtraLife, Sound::Crumble, Sound::GameOver}) {
            m_engine->addSoundSourceFromFile((m_dir + fileFor(s)).c_str(), irrklang::ESM_AUTO_DETECT, true);
        }
    }
    ~IrrKlangAudio() override { m_engine->drop(); }

    void play(Sound s) override { m_engine->play2D((m_dir + fileFor(s)).c_str(), false); }

    void startAmbience() override {
        if (!m_ambienceStarted) {
            irrklang::ISound* wind = m_engine->play2D((m_dir + "wind_loop.wav").c_str(), true, false, true);
            if (wind) {
                wind->setVolume(0.35f);
                wind->drop(); // we don't keep a handle; the engine owns it
            }
            m_ambienceStarted = true;
        }
    }

    void setMuted(bool muted) override {
        m_muted = muted;
        m_engine->setSoundVolume(muted ? 0.0f : 1.0f);
    }
    bool isMuted() const override { return m_muted; }

private:
    irrklang::ISoundEngine* m_engine;
    std::string m_dir;
    bool m_muted = false;
    bool m_ambienceStarted = false;
};
#endif

} // namespace

std::unique_ptr<IAudio> createAudio(const std::string& soundDirectory) {
#ifdef SR_USE_IRRKLANG
    if (irrklang::ISoundEngine* engine = irrklang::createIrrKlangDevice()) {
        std::printf("Audio: irrKlang\n");
        return std::make_unique<IrrKlangAudio>(engine, soundDirectory);
    }
    std::fprintf(stderr, "Audio: irrKlang device failed to start, continuing without sound\n");
#else
    (void)soundDirectory;
    std::printf("Audio: built without irrKlang (set IRRKLANG_ROOT in CMake to enable sound)\n");
#endif
    return std::make_unique<SilentAudio>();
}

} // namespace sr
