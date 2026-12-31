#pragma once

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif

#include <windows.h>
#include <mmsystem.h>
#include <algorithm>
#include <array>
#include <atomic>
#include <cmath>
#include <cstdint>
#include <mutex>
#include <thread>
#include <vector>

enum class Sfx : uint8_t {
    Boom   = 0,
    Zap    = 1,
    Sizzle = 2,
    Fire   = 3,
    Win    = 4
};

class SoundEngine {
public:
    SoundEngine() {
        clips_[0] = makeBoom();
        clips_[1] = makeZap();
        clips_[2] = makeSizzle();
        clips_[3] = makeFire();
        clips_[4] = makeWin();

        WAVEFORMATEX wf{};
        wf.wFormatTag = WAVE_FORMAT_PCM;
        wf.nChannels = 1;
        wf.nSamplesPerSec = kRate;
        wf.wBitsPerSample = 16;
        wf.nBlockAlign = 2;
        wf.nAvgBytesPerSec = kRate * 2;

        event_ = CreateEventW(nullptr, FALSE, FALSE, nullptr);
        if (!event_) return;

        if (waveOutOpen(&hOut_, WAVE_MAPPER, &wf,
                        reinterpret_cast<DWORD_PTR>(event_), 0, CALLBACK_EVENT) != MMSYSERR_NOERROR) {
            CloseHandle(event_);
            event_ = nullptr;
            hOut_ = nullptr;
            return;
        }

        for (int i = 0; i < kNumBufs; ++i) {
            bufs_[i].fill(0);
            headers_[i] = WAVEHDR{};
            headers_[i].lpData = reinterpret_cast<LPSTR>(bufs_[i].data());
            headers_[i].dwBufferLength = static_cast<DWORD>(kBufSamples * sizeof(int16_t));
            waveOutPrepareHeader(hOut_, &headers_[i], sizeof(WAVEHDR));
            waveOutWrite(hOut_, &headers_[i], sizeof(WAVEHDR));
        }

        running_.store(true);
        thread_ = std::thread([this]() { audioLoop(); });
    }

    ~SoundEngine() {
        running_.store(false);
        if (event_) SetEvent(event_);
        if (thread_.joinable()) thread_.join();

        if (hOut_) {
            waveOutReset(hOut_);
            for (int i = 0; i < kNumBufs; ++i) {
                waveOutUnprepareHeader(hOut_, &headers_[i], sizeof(WAVEHDR));
            }
            waveOutClose(hOut_);
            hOut_ = nullptr;
        }
        if (event_) {
            CloseHandle(event_);
            event_ = nullptr;
        }
    }

    SoundEngine(const SoundEngine&) = delete;
    SoundEngine& operator=(const SoundEngine&) = delete;

    void setEnabled(bool enabled) {
        enabled_.store(enabled);
    }

    void play(Sfx id) {
        if (!enabled_.load() || !hOut_) return;

        size_t idx = static_cast<size_t>(id);
        uint64_t now = GetTickCount64();

        constexpr uint64_t kCooldown[5] = { 95, 85, 110, 125, 500 };
        constexpr float kGain[5]        = { 0.95f, 0.70f, 0.60f, 0.50f, 0.80f };

        if (now < lastPlayed_[idx] + kCooldown[idx]) return;
        lastPlayed_[idx] = now;

        std::lock_guard<std::mutex> lock(mtx_);
        if (voices_.size() < 16) {
            voices_.push_back({ idx, 0, kGain[idx] });
        }
    }

private:
    struct Voice {
        size_t clipIdx;
        size_t pos;
        float gain;
    };

    static constexpr uint32_t kRate = 22050;
    static constexpr int kNumBufs = 4;
    static constexpr size_t kBufSamples = 512;

    void audioLoop() {
        while (running_.load()) {
            bool wrote = false;
            for (int i = 0; i < kNumBufs; ++i) {
                if (headers_[i].dwFlags & WHDR_DONE) {
                    mixInto(bufs_[i].data(), kBufSamples);
                    waveOutWrite(hOut_, &headers_[i], sizeof(WAVEHDR));
                    wrote = true;
                }
            }
            if (!wrote) {
                WaitForSingleObject(event_, 25);
            }
        }
    }

    void mixInto(int16_t* dst, size_t count) {
        if (!enabled_.load()) {
            std::fill(dst, dst + count, static_cast<int16_t>(0));
            std::lock_guard<std::mutex> lock(mtx_);
            voices_.clear();
            return;
        }

        std::array<float, kBufSamples> mix{};
        {
            std::lock_guard<std::mutex> lock(mtx_);
            for (size_t v = 0; v < voices_.size(); ) {
                Voice& voice = voices_[v];
                const auto& clip = clips_[voice.clipIdx];
                size_t take = std::min(count, clip.size() - voice.pos);
                for (size_t i = 0; i < take; ++i) {
                    mix[i] += clip[voice.pos + i] * voice.gain;
                }
                voice.pos += take;
                if (voice.pos >= clip.size()) {
                    voices_[v] = voices_.back();
                    voices_.pop_back();
                } else {
                    ++v;
                }
            }
        }

        for (size_t i = 0; i < count; ++i) {
            float shaped = std::tanh(mix[i]);
            dst[i] = static_cast<int16_t>(shaped * 30000.0f);
        }
    }

    static float nextNoise(uint32_t& state) {
        state = state * 1664525u + 1013904223u;
        return static_cast<float>(static_cast<int32_t>(state >> 8) - 8388608) / 8388608.0f;
    }

    static std::vector<float> makeBoom() {
        size_t n = static_cast<size_t>(kRate * 0.42f);
        std::vector<float> s(n);
        uint32_t rng = 0x12345678u;
        double phase = 0.0;
        float lp = 0.0f;

        for (size_t i = 0; i < n; ++i) {
            double t = static_cast<double>(i) / kRate;
            double env = std::exp(-t * 6.5);
            double freq = 62.0 + 185.0 * std::exp(-t * 15.0);
            phase += 6.28318530718 * freq / kRate;

            float raw = nextNoise(rng);
            lp = lp * 0.55f + raw * 0.45f;
            double punch = std::sin(phase) * 0.65 + lp * 0.75;
            s[i] = static_cast<float>(punch * env);
        }
        return s;
    }

    static std::vector<float> makeZap() {
        size_t n = static_cast<size_t>(kRate * 0.19f);
        std::vector<float> s(n);
        uint32_t rng = 0x9E3779B9u;
        double phase = 0.0;

        for (size_t i = 0; i < n; ++i) {
            double t = static_cast<double>(i) / kRate;
            double env = std::exp(-t * 14.0);
            double freq = 260.0 + 1650.0 * std::exp(-t * 20.0);
            phase += 6.28318530718 * freq / kRate;

            double wave = (std::sin(phase) >= 0.0 ? 0.60 : -0.60) + nextNoise(rng) * 0.35;
            s[i] = static_cast<float>(wave * env);
        }
        return s;
    }

    static std::vector<float> makeSizzle() {
        size_t n = static_cast<size_t>(kRate * 0.16f);
        std::vector<float> s(n);
        uint32_t rng = 0xA5A5A5A5u;
        float prev = 0.0f;

        for (size_t i = 0; i < n; ++i) {
            double u = static_cast<double>(i) / static_cast<double>(n);
            double env = std::sin(3.14159265359 * u);
            float raw = nextNoise(rng);
            float hp = raw - prev * 0.68f;
            prev = raw;
            s[i] = static_cast<float>(hp * env * 0.85);
        }
        return s;
    }

    static std::vector<float> makeFire() {
        size_t n = static_cast<size_t>(kRate * 0.20f);
        std::vector<float> s(n);
        uint32_t rng = 0x55AA3311u;
        float lp = 0.0f;

        for (size_t i = 0; i < n; ++i) {
            double u = static_cast<double>(i) / static_cast<double>(n);
            double env = std::sin(3.14159265359 * u);
            float raw = nextNoise(rng);
            lp = lp * 0.80f + raw * 0.20f;
            float crackle = ((rng % 97u) == 0u) ? (raw * 1.4f) : 0.0f;
            s[i] = static_cast<float>((lp * 0.90f + crackle) * env);
        }
        return s;
    }

    static std::vector<float> makeWin() {
        size_t n = static_cast<size_t>(kRate * 0.70f);
        std::vector<float> s(n, 0.0f);
        constexpr double kNotes[4] = { 523.25, 659.25, 783.99, 1046.50 };

        for (int k = 0; k < 4; ++k) {
            double start = k * 0.10;
            for (size_t i = 0; i < n; ++i) {
                double t = static_cast<double>(i) / kRate - start;
                if (t < 0.0) continue;
                double env = std::exp(-t * 6.5) * std::min(1.0, t * 120.0);
                double tone = std::sin(6.28318530718 * kNotes[k] * t)
                            + 0.35 * std::sin(6.28318530718 * kNotes[k] * 2.0 * t);
                s[i] += static_cast<float>(tone * env * 0.45);
            }
        }
        return s;
    }

    HWAVEOUT hOut_ = nullptr;
    HANDLE event_ = nullptr;
    std::atomic<bool> running_{ false };
    std::atomic<bool> enabled_{ true };
    std::thread thread_;
    std::mutex mtx_;

    std::array<std::array<int16_t, kBufSamples>, kNumBufs> bufs_{};
    std::array<WAVEHDR, kNumBufs> headers_{};
    std::array<uint64_t, 5> lastPlayed_{};
    std::array<std::vector<float>, 5> clips_{};
    std::vector<Voice> voices_;
};
