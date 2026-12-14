#pragma once

#include "raylib.h"
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <memory>
#include <new>
#ifdef __EMSCRIPTEN__
#include <emscripten/emscripten.h>
#endif

namespace iso {

// One bank per game. Constructing this object does not open the audio device.
// Call start from a key or pointer gesture and close before raylib shuts down.
class Audio {
    static constexpr int last = 29;
    static constexpr int rate = 22050;
    static constexpr float tau = 6.28318530718f;
    Sound bank[last + 1]{};
    bool attempted = false;
    bool ownsDevice = false;
    bool muted = false;

    static float pitch(int note) {
        constexpr int pentatonic[] = {0, 2, 4, 7, 9};
        int degree = note - 1;
        return 130.81278f * std::exp2(degree / 5 + pentatonic[degree % 5] / 12.f);
    }

    static float pluck(float t, float hz) {
        if (t < 0.f) return 0.f;
        // A nylon fundamental, brighter attack and a gently detuned course.
        float x = tau * hz * t;
        float body = std::sin(x) + .21f * std::sin(x * 1.003f);
        float pick = .40f * std::sin(x * 2.002f);
        if (hz < 3200.f) pick += .18f * std::sin(x * 3.009f);
        float attack = std::min(1.f, 400.f * t);
        float decay = std::exp(-t * (7.f + hz * .0017f));
        return attack * decay * (body + pick * decay * decay);
    }

    static Sound make(int note) {
        // Shorter upper notes keep rapid runs light. Only used notes allocate.
        float seconds = note <= 24 ? .58f - .011f * note :
                        note == 25 ? .105f : note == 26 ? .94f :
                        note == 27 ? .68f : note == 28 ? .18f : .80f;
        unsigned count = static_cast<unsigned>(rate * seconds);
        std::unique_ptr<float[]> pcm(new (std::nothrow) float[count]);
        if (!pcm) return {};
        float hz = note <= 24 ? pitch(note) : 0.f;
        std::uint32_t seed = 11887;
        float wood = 0.f;
        for (unsigned i = 0; i < count; ++i) {
            float t = static_cast<float>(i) / rate;
            float y;
            switch (note) {
                case 25: { // A damp wooden footfall.
                    seed = seed * 1664525u + 1013904223u;
                    wood += .23f * (float(seed >> 16) / 32768.f - 1.f - wood);
                    y = (.25f * std::sin(tau * t * (158.f - 470.f * t)) + .34f * wood)
                        * std::exp(-35.f * t);
                    break;
                }
                case 26: // Upward C, E, G, C cadence.
                    y = .26f * (pluck(t, 261.63f) + pluck(t - .095f, 329.63f)
                        + pluck(t - .19f, 392.f) + pluck(t - .30f, 523.25f)
                        + .46f * pluck(t - .33f, 1046.5f));
                    break;
                case 27: // A falling reply.
                    y = .29f * pluck(t, 329.63f) + .30f * pluck(t - .14f, 246.94f)
                        + .36f * pluck(t - .26f, 164.81f);
                    break;
                case 28: // A brisk upward sweep.
                    y = .32f * std::sin(tau * t * (225.f + 1770.f * t)) * std::exp(-19.f * t)
                        + .12f * pluck(t - .034f, 784.f);
                    break;
                case 29: { // Bronze with a glassy second strike.
                    float x = tau * 783.99f * t;
                    y = .30f * std::sin(x) * std::exp(-5.f * t)
                        + .10f * std::sin(2.71f * x) * std::exp(-13.f * t)
                        + .19f * pluck(t - .065f, 1174.66f);
                    break;
                }
                default:
                    y = .28f * pluck(t, hz);
            }
            float fade = std::min({1.f, t * 900.f, float(count - i - 1) * (100.f / rate)});
            pcm[i] = std::clamp(y * fade, -.92f, .92f);
        }
        // raylib 5.5 copies and converts the samples inside LoadSoundFromWave.
        return LoadSoundFromWave(Wave{count, rate, 32, 1, pcm.get()});
    }

public:
    Audio() = default;
    Audio(const Audio&) = delete;
    Audio& operator=(const Audio&) = delete;

    void start() {
#ifdef __EMSCRIPTEN__
        if (!EM_ASM_INT({
            if (typeof window === "undefined" || !(window.AudioContext || window.webkitAudioContext)) return 0;
            return !navigator.userActivation || navigator.userActivation.hasBeenActive ? 1 : 0;
        })) return;
#endif
        if (!attempted) {
            attempted = true;
            if (!IsAudioDeviceReady()) {
                InitAudioDevice();
                ownsDevice = IsAudioDeviceReady();
            }
        }
#ifdef __EMSCRIPTEN__
        // Repeated user gestures may resume a context suspended by a tab switch.
        EM_ASM({
            var devices = window.miniaudio && window.miniaudio.devices;
            if (!devices || document.hidden) return;
            for (var d of devices) {
                var ctx = d && d.webaudio;
                if (ctx && (ctx.state === "suspended" || ctx.state === "interrupted")) {
                    ctx.resume().catch(function(){});
                }
            }
        });
#endif
    }

    void play(int note) {
        if (!attempted || muted || note < 1 || note > last || !IsAudioDeviceReady()) return;
        Sound& clip = bank[note];
        if (!clip.stream.buffer) clip = make(note);
        if (IsSoundValid(clip)) PlaySound(clip);
    }

    void mute(bool value) {
        muted = value;
        if (muted && attempted && IsAudioDeviceReady())
            for (Sound clip : bank) if (IsSoundValid(clip)) StopSound(clip);
    }

    void close() {
        bool ready = attempted && IsAudioDeviceReady();
        for (Sound& clip : bank) {
            if (ready && clip.stream.buffer) UnloadSound(clip);
            clip = {};
        }
        if (ownsDevice && ready) CloseAudioDevice();
        ownsDevice = attempted = false;
    }
};

} // namespace iso
