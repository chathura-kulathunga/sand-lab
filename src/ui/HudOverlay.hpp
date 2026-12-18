#pragma once

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif

#include <windows.h>
#include <d3d11.h>
#include <array>
#include "sim/Elements.hpp"

struct HudState {
    BrushTool selectedTool = BrushTool::Sand;
    int brushRadius = 8;
    bool paused = false;
    float timeScale = 1.0f;
    bool stepOnce = false;
    bool clearRequested = false;
    bool visible = true;
};

struct TelemetryData {
    float physicsHz = 0.0f;
    float displayFps = 0.0f;
    float frameTimeMs = 0.0f;
    int particleCount = 0;
    int maxParticles = 1;
    int gridWidth = 0;
    int gridHeight = 0;
};

class HudOverlay {
public:
    HudOverlay(HWND hwnd, ID3D11Device* device, ID3D11DeviceContext* context);
    ~HudOverlay();

    void pushSample(float physicsHz, int particleCount);
    void render(HudState& state, const TelemetryData& telemetry);
    bool wantsMouse() const;

private:
    void applyObsidianGoldTheme();

    bool initialized_ = false;
    static constexpr int kHistorySize = 120;
    std::array<float, kHistorySize> hzHistory_{};
    std::array<float, kHistorySize> particleHistory_{};
    int historyOffset_ = 0;
    float peakParticles_ = 10000.0f;
};
