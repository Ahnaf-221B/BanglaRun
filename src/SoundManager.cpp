#include "SoundManager.h"
#include <vector>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <thread>
#include <map>
#include <fstream>
#include <algorithm>
#include <sys/stat.h>

#ifdef _WIN32
#include <windows.h>
#include <mmsystem.h>
#include <direct.h>
#endif

#ifdef __EMSCRIPTEN__
#include <emscripten.h>
// Browser backend: each synthesized clip becomes a Web Audio AudioBuffer.
// Browsers keep audio locked until the first key press / click, so the
// context is resumed on the first user gesture.
EM_JS(void, wc_audio_register, (const char* name, const float* data, int n, int sr), {
    var A = Module.wcAudio;
    if (!A) {
        A = Module.wcAudio = { clips: {}, ctx: null };
        try { A.ctx = new (window.AudioContext || window.webkitAudioContext)(); } catch (e) { A.ctx = null; }
        var unlock = function() { if (A.ctx && A.ctx.state === 'suspended') A.ctx.resume(); };
        window.addEventListener('keydown', unlock, true);
        window.addEventListener('pointerdown', unlock, true);
    }
    if (!A.ctx) return;
    var buf = A.ctx.createBuffer(1, n, sr);
    buf.getChannelData(0).set(HEAPF32.subarray(data >> 2, (data >> 2) + n));
    A.clips[UTF8ToString(name)] = buf;
});
EM_JS(void, wc_audio_play, (const char* name), {
    var A = Module.wcAudio;
    if (!A || !A.ctx) return;
    var buf = A.clips[UTF8ToString(name)];
    if (!buf) return;
    if (A.ctx.state === 'suspended') A.ctx.resume();
    var src = A.ctx.createBufferSource();
    src.buffer = buf;
    src.connect(A.ctx.destination);
    src.start();
});
#endif

bool SoundManager::enabled = true;
bool SoundManager::ready = false;

namespace {
    const int SR = 22050; // sample rate, kept low -- these are short SFX, not music

    struct Clip {
        std::vector<unsigned char> riff; // full in-memory .wav bytes (used for Windows playback)
        std::string path;                // cached on-disk copy (used for Linux/macOS playback)
    };

    std::map<std::string, Clip> g_clips;
    std::string g_cacheDir = "sfx_cache";

    // ---- simple additive/noise synthesizer -------------------------------
    std::vector<float> sweep(float f0, float f1, float dur, float amp) {
        int n = (int)(SR * dur);
        std::vector<float> out(n);
        float phase = 0.0f;
        for (int i = 0; i < n; ++i) {
            float t = i / (float)SR;
            float f = f0 + (f1 - f0) * (t / dur);
            phase += 2.0f * 3.14159265f * f / SR;
            float env = sinf(3.14159265f * (i / (float)n)); // simple rise/fall envelope
            out[i] = sinf(phase) * amp * env;
        }
        return out;
    }

    std::vector<float> chime(std::vector<float> freqs, float dur, float amp) {
        int n = (int)(SR * dur);
        std::vector<float> out(n, 0.0f);
        for (float f : freqs) {
            float phase = 0.0f;
            for (int i = 0; i < n; ++i) {
                phase += 2.0f * 3.14159265f * f / SR;
                float t = i / (float)SR;
                float env = expf(-t * 6.0f); // bright decay, like a struck bell
                out[i] += sinf(phase) * amp * env / freqs.size();
            }
        }
        return out;
    }

    std::vector<float> noiseBurst(float dur, float amp, float decay) {
        int n = (int)(SR * dur);
        std::vector<float> out(n);
        float prev = 0.0f;
        for (int i = 0; i < n; ++i) {
            float t = i / (float)SR;
            float raw = ((rand() % 2000) / 1000.0f - 1.0f);
            prev = prev * 0.6f + raw * 0.4f; // cheap low-pass so it thuds instead of hisses
            float env = expf(-t * decay);
            out[i] = prev * amp * env;
        }
        return out;
    }

    std::vector<float> mix(std::vector<float> a, const std::vector<float>& b, float bGain = 1.0f) {
        size_t n = std::max(a.size(), b.size());
        a.resize(n, 0.0f);
        for (size_t i = 0; i < b.size(); ++i) a[i] += b[i] * bGain;
        return a;
    }

    std::vector<float> append(std::vector<float> a, const std::vector<float>& b) {
        a.insert(a.end(), b.begin(), b.end());
        return a;
    }

    // ---- WAV container ----------------------------------------------------
    void writeU32(std::vector<unsigned char>& v, uint32_t x) {
        v.push_back(x & 0xFF); v.push_back((x >> 8) & 0xFF);
        v.push_back((x >> 16) & 0xFF); v.push_back((x >> 24) & 0xFF);
    }
    void writeU16(std::vector<unsigned char>& v, uint16_t x) {
        v.push_back(x & 0xFF); v.push_back((x >> 8) & 0xFF);
    }

    std::vector<unsigned char> toWav(const std::vector<float>& samples) {
        std::vector<unsigned char> pcm;
        pcm.reserve(samples.size() * 2);
        for (float s : samples) {
            float c = s < -1.0f ? -1.0f : (s > 1.0f ? 1.0f : s);
            int16_t v = (int16_t)(c * 32000.0f);
            pcm.push_back(v & 0xFF);
            pcm.push_back((v >> 8) & 0xFF);
        }
        std::vector<unsigned char> riff;
        uint32_t dataSize = (uint32_t)pcm.size();
        uint32_t byteRate = SR * 2;
        riff.insert(riff.end(), { 'R','I','F','F' });
        writeU32(riff, 36 + dataSize);
        riff.insert(riff.end(), { 'W','A','V','E','f','m','t',' ' });
        writeU32(riff, 16);
        writeU16(riff, 1);        // PCM
        writeU16(riff, 1);        // mono
        writeU32(riff, SR);
        writeU32(riff, byteRate);
        writeU16(riff, 2);        // block align
        writeU16(riff, 16);       // bits per sample
        riff.insert(riff.end(), { 'd','a','t','a' });
        writeU32(riff, dataSize);
        riff.insert(riff.end(), pcm.begin(), pcm.end());
        return riff;
    }

    void cache(const std::string& name, const std::vector<float>& samples) {
#ifdef __EMSCRIPTEN__
        wc_audio_register(name.c_str(), samples.data(), (int)samples.size(), SR);
        g_clips[name] = Clip();
        return;
#endif
        Clip clip;
        clip.riff = toWav(samples);
        clip.path = g_cacheDir + "/" + name + ".wav";
        std::ofstream f(clip.path, std::ios::binary);
        if (f) f.write((const char*)clip.riff.data(), (std::streamsize)clip.riff.size());
        g_clips[name] = std::move(clip);
    }

    void playFile(const std::string& path) {
#ifdef __APPLE__
        std::string cmd = "afplay \"" + path + "\" > /dev/null 2>&1";
        std::system(cmd.c_str());
#elif defined(_WIN32)
        (void)path; // handled via PlaySound(SND_MEMORY) in play(), not reached
#else
        std::string cmd = "paplay \"" + path + "\" > /dev/null 2>&1 || aplay -q \"" + path + "\" > /dev/null 2>&1";
        std::system(cmd.c_str());
#endif
    }
}

void SoundManager::init() {
    if (ready) return;
#ifdef _WIN32
    _mkdir(g_cacheDir.c_str());
#elif defined(__EMSCRIPTEN__)
    // no on-disk cache in the browser
#else
    mkdir(g_cacheDir.c_str(), 0755);
#endif
    cache("jump",       sweep(420, 900, 0.14f, 0.5f));
    cache("coin",       chime({1568.0f, 2093.0f}, 0.22f, 0.5f));
    cache("crash",      noiseBurst(0.35f, 0.9f, 7.0f));
    cache("slide",      sweep(500, 180, 0.18f, 0.35f));
    cache("life_lost",  sweep(500, 160, 0.5f, 0.45f));
    cache("life_regen", chime({523.0f, 659.0f, 784.0f, 1046.0f}, 0.5f, 0.45f));
    cache("select",     chime({660.0f, 990.0f}, 0.12f, 0.4f));
    // Celebration: a small triumphant 3-note fanfare followed by a short
    // crowd-like noise swell -- an original stand-in for a goal celebration
    // sound (not a recording of any real player's voice or catchphrase).
    auto fanfare = append(append(chime({523.0f}, 0.14f, 0.5f), chime({659.0f}, 0.14f, 0.5f)),
                           chime({784.0f, 988.0f}, 0.35f, 0.55f));
    cache("celebration", mix(fanfare, noiseBurst(0.6f, 0.25f, 3.0f), 1.0f));
    ready = true;
}

void SoundManager::play(const std::string& clipName) {
    if (!enabled) return;
    if (!ready) init();
    auto it = g_clips.find(clipName);
    if (it == g_clips.end()) return;
#if defined(__EMSCRIPTEN__)
    wc_audio_play(clipName.c_str());
#elif defined(_WIN32)
    const std::vector<unsigned char>& buf = it->second.riff;
    std::thread([buf]() {
        PlaySoundA((LPCSTR)buf.data(), nullptr, SND_MEMORY | SND_ASYNC);
    }).detach();
#else
    std::string path = it->second.path;
    std::thread([path]() { playFile(path); }).detach();
#endif
}

void SoundManager::playJump()       { play("jump"); }
void SoundManager::playCoin()       { play("coin"); }
void SoundManager::playCrash()      { play("crash"); }
void SoundManager::playSlide()      { play("slide"); }
void SoundManager::playLifeLost()   { play("life_lost"); }
void SoundManager::playLifeRegen()  { play("life_regen"); }
void SoundManager::playSelect()     { play("select"); }
void SoundManager::playCelebration(const std::string&) { play("celebration"); }
