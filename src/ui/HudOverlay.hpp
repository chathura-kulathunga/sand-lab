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
#include <string>
#include <unordered_set>
#include "sim/Elements.hpp"
#include "sim/Levels.hpp"

struct ImFont;

enum class DockPosition : uint8_t {
    Bottom = 0,
    Top    = 1,
    Left   = 2,
    Right  = 3
};

struct HudState {
    GameMode mode = GameMode::Puzzle;
    int currentLevel = 0;
    SandboxPreset currentPreset = SandboxPreset::VolcanoVsDam;
    ThemeId currentTheme = ThemeId::ObsidianVault;

    BrushTool selectedTool = BrushTool::Stone;
    int brushRadius = 8;
    bool paused = false;
    float timeScale = 1.0f;

    DockPosition dock = DockPosition::Bottom;
    bool showTelemetry = false;
    bool soundEnabled = true;
    bool showSettings = false;
    bool showHelp = false;
    bool showLevelSelect = false;
    bool visible = true;

    std::array<int, kBrushToolCount + 1> budgets{};
    std::unordered_set<std::string> clearedTitles;
    bool coreTriggered = false;
    bool canUndo = false;
    bool canRedo = false;
    bool usingExternalLevels = false;
    std::string devStatusMsg;

    // One-shot actions consumed by main.cpp
    bool stepOnce = false;
    bool clearRequested = false;
    bool undoRequested = false;
    bool redoRequested = false;
    bool resetLevelRequested = false;
    bool exportLevelsRequested = false;
    bool reloadLevelsRequested = false;
    int loadPuzzleIndex = -1;
    int loadPresetIndex = -1;
    int requestedTheme = -1;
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
    void loadCrispFonts(HWND hwnd);
    void applyObsidianGoldTheme();
    void drawTopHeader(HudState& state, const TelemetryData& telemetry);
    void drawToolBar(HudState& state);
    void drawLevelSelectPopup(HudState& state);
    void drawSettingsPopup(HudState& state);
    void drawHelpPopup(HudState& state);
    void drawTelemetryPopup(const HudState& state, const TelemetryData& telemetry);
    void drawVictoryBanner(HudState& state);

    bool initialized_ = false;
    float uiScale_ = 1.0f;
    ImFont* uiFont_ = nullptr;
    ImFont* titleFont_ = nullptr;
    ImFont* smallFont_ = nullptr;

    static constexpr int kHistorySize = 120;
    std::array<float, kHistorySize> hzHistory_{};
    std::array<float, kHistorySize> particleHistory_{};
    int historyOffset_ = 0;
    float peakParticles_ = 10000.0f;
};
