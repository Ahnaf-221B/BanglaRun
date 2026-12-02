#pragma once
#include <string>
// Dependency-free sound manager. Every effect is *synthesized* at startup
// as real 16-bit PCM audio (no audio files are downloaded or bundled --
// this sandbox has no internet access, and none is needed: a handful of
// short envelopes/sweeps/noise bursts is enough to give the game a real
// audio identity). Clips are cached as tiny .wav files under sfx_cache/
// next to the executable and played back asynchronously:
//   - Windows: winmm PlaySound (from an in-memory RIFF buffer)
//   - Linux:   paplay/aplay (whichever is available)
//   - macOS:   afplay
// If no player is available on a given machine, playback silently no-ops
// so the game still runs everywhere.
class SoundManager {
public:
    static void init(); // builds & caches every clip; call once after main() starts

    static void playJump();
    static void playCoin();
    static void playCrash();
    static void playSlide();
    static void playLifeLost();
    static void playLifeRegen();
    static void playSelect();
    static void playCelebration(const std::string& callout); // milestone / high score fanfare

    static void setEnabled(bool e) { enabled = e; }
    static bool isEnabled() { return enabled; }

private:
    static bool enabled;
    static bool ready;
    static void play(const std::string& clipName);
};
