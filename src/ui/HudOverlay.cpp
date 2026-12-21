#include "ui/HudOverlay.hpp"
#include <imgui.h>
#include <imgui_impl_win32.h>
#include <imgui_impl_dx11.h>
#include <algorithm>
#include <cmath>
#include <cstdio>

namespace {
    void drawToolIcon(ImDrawList* dl, BrushTool tool, ImVec2 c, float s, bool locked) {
        auto col = [&](int r, int g, int b, int a = 255) -> ImU32 {
            if (locked) {
                int gray = (r + g + b) / 4;
                return IM_COL32(gray, gray, gray, 130);
            }
            return IM_COL32(r, g, b, a);
        };

        switch (tool) {
            case BrushTool::Sand:
                dl->AddTriangleFilled(ImVec2(c.x, c.y - s * 0.7f), ImVec2(c.x - s * 0.9f, c.y + s * 0.7f), ImVec2(c.x + s * 0.9f, c.y + s * 0.7f), col(228, 188, 78));
                dl->AddCircleFilled(ImVec2(c.x - s * 0.3f, c.y + s * 0.3f), 1.5f, col(255, 232, 140));
                dl->AddCircleFilled(ImVec2(c.x + s * 0.2f, c.y + s * 0.1f), 1.5f, col(185, 140, 45));
                break;
            case BrushTool::Water:
                dl->AddTriangleFilled(ImVec2(c.x, c.y - s * 0.85f), ImVec2(c.x - s * 0.62f, c.y + s * 0.15f), ImVec2(c.x + s * 0.62f, c.y + s * 0.15f), col(45, 148, 248));
                dl->AddCircleFilled(ImVec2(c.x, c.y + s * 0.25f), s * 0.62f, col(45, 148, 248));
                dl->AddCircleFilled(ImVec2(c.x - s * 0.2f, c.y + s * 0.2f), s * 0.18f, col(165, 220, 255));
                break;
            case BrushTool::Stone:
                dl->AddRectFilled(ImVec2(c.x - s * 0.75f, c.y - s * 0.6f), ImVec2(c.x + s * 0.75f, c.y + s * 0.65f), col(130, 136, 148), 3.0f);
                dl->AddLine(ImVec2(c.x - s * 0.75f, c.y), ImVec2(c.x + s * 0.75f, c.y), col(80, 85, 95), 1.5f);
                dl->AddLine(ImVec2(c.x, c.y - s * 0.6f), ImVec2(c.x, c.y), col(80, 85, 95), 1.5f);
                break;
            case BrushTool::Wood:
                dl->AddRectFilled(ImVec2(c.x - s * 0.8f, c.y - s * 0.45f), ImVec2(c.x + s * 0.8f, c.y + s * 0.45f), col(145, 88, 44), 3.0f);
                dl->AddCircleFilled(ImVec2(c.x + s * 0.55f, c.y), s * 0.42f, col(192, 136, 78));
                dl->AddCircle(ImVec2(c.x + s * 0.55f, c.y), s * 0.22f, col(110, 62, 28), 12, 1.2f);
                break;
            case BrushTool::Oil:
                dl->AddTriangleFilled(ImVec2(c.x, c.y - s * 0.85f), ImVec2(c.x - s * 0.6f, c.y + s * 0.15f), ImVec2(c.x + s * 0.6f, c.y + s * 0.15f), col(128, 78, 28));
                dl->AddCircleFilled(ImVec2(c.x, c.y + s * 0.25f), s * 0.6f, col(110, 65, 22));
                dl->AddCircleFilled(ImVec2(c.x - s * 0.2f, c.y + s * 0.15f), s * 0.18f, col(210, 155, 85));
                break;
            case BrushTool::Vines:
                dl->AddLine(ImVec2(c.x, c.y + s * 0.75f), ImVec2(c.x, c.y - s * 0.65f), col(58, 175, 68), 2.2f);
                dl->AddCircleFilled(ImVec2(c.x - s * 0.45f, c.y - s * 0.1f), s * 0.34f, col(78, 210, 86));
                dl->AddCircleFilled(ImVec2(c.x + s * 0.45f, c.y - s * 0.35f), s * 0.32f, col(62, 195, 74));
                dl->AddCircleFilled(ImVec2(c.x + s * 0.35f, c.y + s * 0.25f), s * 0.26f, col(55, 168, 66));
                break;
            case BrushTool::Gunpowder:
                dl->AddTriangleFilled(ImVec2(c.x, c.y - s * 0.55f), ImVec2(c.x - s * 0.85f, c.y + s * 0.7f), ImVec2(c.x + s * 0.85f, c.y + s * 0.7f), col(105, 100, 95));
                dl->AddCircleFilled(ImVec2(c.x + s * 0.35f, c.y - s * 0.45f), s * 0.24f, col(255, 165, 45));
                break;
            case BrushTool::Fire:
                dl->AddTriangleFilled(ImVec2(c.x, c.y - s * 0.9f), ImVec2(c.x - s * 0.65f, c.y + s * 0.45f), ImVec2(c.x + s * 0.65f, c.y + s * 0.45f), col(255, 95, 20));
                dl->AddCircleFilled(ImVec2(c.x, c.y + s * 0.32f), s * 0.55f, col(255, 120, 25));
                dl->AddCircleFilled(ImVec2(c.x, c.y + s * 0.38f), s * 0.30f, col(255, 235, 110));
                break;
            case BrushTool::Acid:
                dl->AddRectFilled(ImVec2(c.x - s * 0.28f, c.y - s * 0.8f), ImVec2(c.x + s * 0.28f, c.y - s * 0.25f), col(180, 225, 190));
                dl->AddCircleFilled(ImVec2(c.x, c.y + s * 0.22f), s * 0.62f, col(55, 248, 88));
                dl->AddCircleFilled(ImVec2(c.x - s * 0.2f, c.y + s * 0.1f), s * 0.16f, col(195, 255, 205));
                break;
            case BrushTool::Metal:
                dl->AddRectFilled(ImVec2(c.x - s * 0.82f, c.y - s * 0.45f), ImVec2(c.x + s * 0.82f, c.y + s * 0.45f), col(165, 182, 205), 2.0f);
                dl->AddLine(ImVec2(c.x - s * 0.65f, c.y - s * 0.2f), ImVec2(c.x + s * 0.65f, c.y - s * 0.2f), col(230, 240, 255), 2.0f);
                break;
            case BrushTool::Lava:
                dl->AddRectFilled(ImVec2(c.x - s * 0.82f, c.y - s * 0.35f), ImVec2(c.x + s * 0.82f, c.y + s * 0.55f), col(255, 72, 18), 3.0f);
                dl->AddCircleFilled(ImVec2(c.x - s * 0.3f, c.y + s * 0.1f), s * 0.25f, col(255, 215, 65));
                dl->AddCircleFilled(ImVec2(c.x + s * 0.35f, c.y + s * 0.05f), s * 0.20f, col(255, 180, 45));
                break;
            case BrushTool::Lightning:
                dl->AddTriangleFilled(ImVec2(c.x + s * 0.25f, c.y - s * 0.9f), ImVec2(c.x - s * 0.55f, c.y + s * 0.08f), ImVec2(c.x + s * 0.12f, c.y + s * 0.08f), col(130, 238, 255));
                dl->AddTriangleFilled(ImVec2(c.x - s * 0.25f, c.y + s * 0.9f), ImVec2(c.x + s * 0.55f, c.y - s * 0.08f), ImVec2(c.x - s * 0.12f, c.y - s * 0.08f), col(190, 248, 255));
                break;
            case BrushTool::Swirl:
                dl->AddCircle(c, s * 0.72f, col(70, 210, 255), 18, 2.0f);
                dl->AddCircle(c, s * 0.38f, col(212, 175, 55), 14, 1.8f);
                dl->AddCircleFilled(c, s * 0.16f, col(220, 250, 255));
                break;
            case BrushTool::Tap:
                dl->AddRectFilled(ImVec2(c.x - s * 0.7f, c.y - s * 0.35f), ImVec2(c.x + s * 0.45f, c.y + s * 0.05f), col(212, 175, 55), 2.0f);
                dl->AddRectFilled(ImVec2(c.x + s * 0.15f, c.y - s * 0.1f), ImVec2(c.x + s * 0.5f, c.y + s * 0.35f), col(212, 175, 55), 2.0f);
                dl->AddCircleFilled(ImVec2(c.x + s * 0.32f, c.y + s * 0.68f), s * 0.22f, col(55, 165, 255));
                break;
            case BrushTool::Eraser:
                dl->AddRectFilled(ImVec2(c.x - s * 0.7f, c.y - s * 0.45f), ImVec2(c.x + s * 0.7f, c.y + s * 0.45f), col(215, 85, 105), 3.0f);
                dl->AddRectFilled(ImVec2(c.x - s * 0.7f, c.y - s * 0.45f), ImVec2(c.x - s * 0.15f, c.y + s * 0.45f), col(245, 235, 235), 2.0f);
                break;
        }
    }

    constexpr BrushTool kAllTools[kBrushToolCount] = {
        BrushTool::Sand, BrushTool::Water, BrushTool::Stone, BrushTool::Wood,
        BrushTool::Oil, BrushTool::Vines, BrushTool::Gunpowder, BrushTool::Fire,
        BrushTool::Acid, BrushTool::Metal, BrushTool::Lava, BrushTool::Lightning,
        BrushTool::Swirl, BrushTool::Tap, BrushTool::Eraser
    };
}

HudOverlay::HudOverlay(HWND hwnd, ID3D11Device* device, ID3D11DeviceContext* context) {
    IMGUI_CHECKVERSION();
    ImGui::CreateContext();

    ImGuiIO& io = ImGui::GetIO();
    io.IniFilename = nullptr;

    applyObsidianGoldTheme();

    if (ImGui_ImplWin32_Init(hwnd) && ImGui_ImplDX11_Init(device, context)) {
        initialized_ = true;
    }
}

HudOverlay::~HudOverlay() {
    if (initialized_) {
        ImGui_ImplDX11_Shutdown();
        ImGui_ImplWin32_Shutdown();
    }
    if (ImGui::GetCurrentContext()) {
        ImGui::DestroyContext();
    }
}

void HudOverlay::applyObsidianGoldTheme() {
    ImGuiStyle& style = ImGui::GetStyle();
    style.WindowRounding    = 8.0f;
    style.FrameRounding     = 5.0f;
    style.GrabRounding      = 4.0f;
    style.WindowBorderSize  = 1.0f;
    style.FrameBorderSize   = 1.0f;
    style.WindowPadding     = ImVec2(10.0f, 8.0f);
    style.FramePadding      = ImVec2(8.0f, 5.0f);
    style.ItemSpacing       = ImVec2(6.0f, 6.0f);

    const ImVec4 obsidianBg   = ImVec4(0.03f, 0.03f, 0.04f, 0.90f);
    const ImVec4 obsidianCard = ImVec4(0.08f, 0.08f, 0.10f, 0.95f);
    const ImVec4 obsidianHov  = ImVec4(0.16f, 0.13f, 0.07f, 0.98f);
    const ImVec4 gold         = ImVec4(0.831f, 0.686f, 0.216f, 1.00f);
    const ImVec4 goldSoft     = ImVec4(0.831f, 0.686f, 0.216f, 0.40f);
    const ImVec4 goldActive   = ImVec4(0.831f, 0.686f, 0.216f, 0.55f);
    const ImVec4 textMain     = ImVec4(0.95f, 0.93f, 0.88f, 1.00f);
    const ImVec4 textDim      = ImVec4(0.60f, 0.58f, 0.52f, 1.00f);

    ImVec4* c = style.Colors;
    c[ImGuiCol_Text]                 = textMain;
    c[ImGuiCol_TextDisabled]         = textDim;
    c[ImGuiCol_WindowBg]             = obsidianBg;
    c[ImGuiCol_PopupBg]              = ImVec4(0.05f, 0.05f, 0.07f, 0.97f);
    c[ImGuiCol_Border]               = goldSoft;
    c[ImGuiCol_FrameBg]              = obsidianCard;
    c[ImGuiCol_FrameBgHovered]       = obsidianHov;
    c[ImGuiCol_FrameBgActive]        = goldActive;
    c[ImGuiCol_TitleBg]              = ImVec4(0.05f, 0.05f, 0.06f, 0.95f);
    c[ImGuiCol_TitleBgActive]        = ImVec4(0.09f, 0.08f, 0.04f, 0.98f);
    c[ImGuiCol_SliderGrab]           = gold;
    c[ImGuiCol_SliderGrabActive]     = ImVec4(0.96f, 0.82f, 0.35f, 1.00f);
    c[ImGuiCol_Button]               = obsidianCard;
    c[ImGuiCol_ButtonHovered]        = obsidianHov;
    c[ImGuiCol_ButtonActive]         = goldActive;
    c[ImGuiCol_Separator]            = goldSoft;
    c[ImGuiCol_PlotLines]            = gold;
}

void HudOverlay::pushSample(float physicsHz, int particleCount) {
    hzHistory_[historyOffset_] = physicsHz;
    particleHistory_[historyOffset_] = static_cast<float>(particleCount);
    historyOffset_ = (historyOffset_ + 1) % kHistorySize;

    float maxVal = 10000.0f;
    for (float v : particleHistory_) {
        if (v > maxVal) maxVal = v;
    }
    peakParticles_ = maxVal * 1.15f;
}

bool HudOverlay::wantsMouse() const {
    if (!initialized_) return false;
    return ImGui::GetIO().WantCaptureMouse;
}

void HudOverlay::drawTopHeader(HudState& state, const TelemetryData& telemetry) {
    const ImGuiIO& io = ImGui::GetIO();
    const ImVec4 goldCol = ImVec4(0.831f, 0.686f, 0.216f, 1.0f);
    const ImVec4 roseCol = ImVec4(0.62f, 0.06f, 0.08f, 0.95f);

    float topY = (state.dock == DockPosition::Top) ? 84.0f : 10.0f;

    // Top-left Mode & Mission bar
    ImGui::SetNextWindowPos(ImVec2(12.0f, topY), ImGuiCond_Always);
    ImGui::Begin("##TopMissionBar", nullptr,
        ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_AlwaysAutoResize |
        ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoMove);

    // Mode Toggle: Puzzles vs Sandbox
    bool isPuzzle = (state.mode == GameMode::Puzzle);
    if (isPuzzle) {
        ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.28f, 0.22f, 0.06f, 0.95f));
        ImGui::PushStyleColor(ImGuiCol_Border, goldCol);
    }
    if (ImGui::Button("Puzzles")) {
        if (state.mode != GameMode::Puzzle) {
            state.mode = GameMode::Puzzle;
            state.loadPuzzleIndex = state.currentLevel;
        }
    }
    if (isPuzzle) ImGui::PopStyleColor(2);

    ImGui::SameLine();
    if (!isPuzzle) {
        ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.28f, 0.22f, 0.06f, 0.95f));
        ImGui::PushStyleColor(ImGuiCol_Border, goldCol);
    }
    if (ImGui::Button("Sandbox")) {
        if (state.mode != GameMode::Sandbox) {
            state.mode = GameMode::Sandbox;
            state.loadPresetIndex = static_cast<int>(state.currentPreset);
        }
    }
    if (!isPuzzle) ImGui::PopStyleColor(2);

    ImGui::SameLine();
    ImGui::TextDisabled("|");
    ImGui::SameLine();

    if (state.mode == GameMode::Puzzle) {
        const PuzzleLevelInfo& info = getPuzzleInfo(state.currentLevel);
        if (ImGui::Button("<")) {
            state.loadPuzzleIndex = (state.currentLevel + kPuzzleCount - 1) % kPuzzleCount;
        }
        ImGui::SameLine();
        ImGui::TextColored(goldCol, "%s", info.title);
        ImGui::SameLine();
        if (ImGui::Button(">")) {
            state.loadPuzzleIndex = (state.currentLevel + 1) % kPuzzleCount;
        }
        ImGui::Text("%s", info.objective);
    } else {
        constexpr const char* kPresetNames[] = { "Volcano vs Dam", "Fortress Breach", "Acid & Vines", "Blank" };
        for (int i = 0; i < 4; ++i) {
            if (i > 0) ImGui::SameLine();
            bool active = (static_cast<int>(state.currentPreset) == i);
            if (active) {
                ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.25f, 0.19f, 0.06f, 0.95f));
                ImGui::PushStyleColor(ImGuiCol_Border, goldCol);
            }
            if (ImGui::Button(kPresetNames[i])) {
                state.loadPresetIndex = i;
            }
            if (active) ImGui::PopStyleColor(2);
        }
    }
    ImGui::End();

    // Top-right Action Bar (Undo, Redo, Pause, Reset, Help, Settings)
    ImGui::SetNextWindowPos(ImVec2(io.DisplaySize.x - 12.0f, topY), ImGuiCond_Always, ImVec2(1.0f, 0.0f));
    ImGui::Begin("##TopActionsBar", nullptr,
        ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_AlwaysAutoResize |
        ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoMove);

    ImGui::BeginDisabled(!state.canUndo);
    if (ImGui::Button("Undo")) state.undoRequested = true;
    ImGui::EndDisabled();
    if (ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled)) ImGui::SetTooltip("Undo last stroke (Ctrl+Z)");

    ImGui::SameLine();
    ImGui::BeginDisabled(!state.canRedo);
    if (ImGui::Button("Redo")) state.redoRequested = true;
    ImGui::EndDisabled();
    if (ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled)) ImGui::SetTooltip("Redo stroke (Ctrl+Y)");

    ImGui::SameLine();
    if (state.paused) ImGui::PushStyleColor(ImGuiCol_Button, roseCol);
    if (ImGui::Button(state.paused ? "Play" : "Pause")) state.paused = !state.paused;
    if (state.paused) ImGui::PopStyleColor();
    if (ImGui::IsItemHovered()) ImGui::SetTooltip("Pause / Resume (Space)");

    ImGui::SameLine();
    if (ImGui::Button(state.mode == GameMode::Puzzle ? "Reset" : "Clear")) {
        if (state.mode == GameMode::Puzzle) state.resetLevelRequested = true;
        else state.clearRequested = true;
    }
    if (ImGui::IsItemHovered()) ImGui::SetTooltip(state.mode == GameMode::Puzzle ? "Restart Level (R)" : "Clear Canvas (C)");

    ImGui::SameLine();
    if (state.showHelp) ImGui::PushStyleColor(ImGuiCol_Border, goldCol);
    if (ImGui::Button("Hint ?")) state.showHelp = !state.showHelp;
    if (state.showHelp) ImGui::PopStyleColor();
    if (ImGui::IsItemHovered()) ImGui::SetTooltip("Level Hint & Element Guide");

    ImGui::SameLine();
    if (state.showSettings) ImGui::PushStyleColor(ImGuiCol_Border, goldCol);
    if (ImGui::Button("Settings")) state.showSettings = !state.showSettings;
    if (state.showSettings) ImGui::PopStyleColor();

    ImGui::TextDisabled("%.0f Hz | %d px | Size %d | %.2gx",
        telemetry.physicsHz, telemetry.particleCount, state.brushRadius, state.timeScale);

    ImGui::End();
}

void HudOverlay::drawToolBar(HudState& state) {
    const ImGuiIO& io = ImGui::GetIO();
    const ImVec4 goldCol = ImVec4(0.831f, 0.686f, 0.216f, 1.0f);
    const bool horizontal = (state.dock == DockPosition::Bottom || state.dock == DockPosition::Top);

    ImVec2 pos{};
    ImVec2 pivot{};
    switch (state.dock) {
        case DockPosition::Bottom: pos = ImVec2(io.DisplaySize.x * 0.5f, io.DisplaySize.y - 10.0f); pivot = ImVec2(0.5f, 1.0f); break;
        case DockPosition::Top:    pos = ImVec2(io.DisplaySize.x * 0.5f, 10.0f);                    pivot = ImVec2(0.5f, 0.0f); break;
        case DockPosition::Left:   pos = ImVec2(12.0f, io.DisplaySize.y * 0.54f);                   pivot = ImVec2(0.0f, 0.5f); break;
        case DockPosition::Right:  pos = ImVec2(io.DisplaySize.x - 12.0f, io.DisplaySize.y * 0.54f);pivot = ImVec2(1.0f, 0.5f); break;
    }

    ImGui::SetNextWindowPos(pos, ImGuiCond_Always, pivot);
    ImGui::Begin("##ToolDock", nullptr,
        ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_AlwaysAutoResize |
        ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoMove);

    const float tileW = horizontal ? 54.0f : 64.0f;
    const float tileH = horizontal ? 50.0f : 48.0f;

    int visibleIndex = 0;
    for (int i = 0; i < kBrushToolCount; ++i) {
        BrushTool tool = kAllTools[i];
        int toolIdx = static_cast<int>(tool);

        // In Puzzle Mode, only show tools that have a budget (or were given for this level)
        bool isPuzzle = (state.mode == GameMode::Puzzle);
        const int maxBudget = isPuzzle ? getPuzzleInfo(state.currentLevel).budgets[toolIdx] : -1;
        if (isPuzzle && maxBudget == 0) continue;

        int remaining = isPuzzle ? state.budgets[toolIdx] : -1;
        bool depleted = (isPuzzle && remaining <= 0);
        bool selected = (state.selectedTool == tool);

        if (horizontal) {
            if (visibleIndex > 0) ImGui::SameLine();
        } else {
            if (visibleIndex % 2 == 1) ImGui::SameLine();
        }
        ++visibleIndex;

        ImGui::PushID(toolIdx);
        if (selected) {
            ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.24f, 0.19f, 0.06f, 0.96f));
            ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4(0.28f, 0.22f, 0.08f, 0.98f));
            ImGui::PushStyleColor(ImGuiCol_Border, goldCol);
        } else if (depleted) {
            ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.05f, 0.05f, 0.06f, 0.65f));
            ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4(0.07f, 0.07f, 0.08f, 0.70f));
            ImGui::PushStyleColor(ImGuiCol_Border, ImVec4(0.25f, 0.25f, 0.25f, 0.35f));
        }

        if (ImGui::Button("##ToolTile", ImVec2(tileW, tileH))) {
            state.selectedTool = tool;
        }

        if (selected || depleted) ImGui::PopStyleColor(3);

        ImVec2 pMin = ImGui::GetItemRectMin();
        ImVec2 pMax = ImGui::GetItemRectMax();
        ImDrawList* dl = ImGui::GetWindowDrawList();

        // Draw custom procedural icon in upper half of tile
        drawToolIcon(dl, tool, ImVec2((pMin.x + pMax.x) * 0.5f, pMin.y + 17.0f), 11.5f, depleted);

        // Draw crisp plain-English label at bottom of tile
        const char* lbl = toolLabel(tool);
        ImVec2 textSz = ImGui::CalcTextSize(lbl);
        dl->AddText(
            ImVec2((pMin.x + pMax.x - textSz.x) * 0.5f, pMax.y - textSz.y - 4.0f),
            depleted ? IM_COL32(130, 125, 120, 180) : (selected ? IM_COL32(255, 224, 120, 255) : IM_COL32(232, 228, 218, 255)),
            lbl
        );

        // Draw Puzzle Budget badge in top-right corner of tile
        if (isPuzzle) {
            char badge[16];
            if (tool == BrushTool::Lightning) {
                std::snprintf(badge, sizeof(badge), "%dx", remaining);
            } else {
                int pct = (maxBudget > 0) ? std::clamp((remaining * 100) / maxBudget, 0, 100) : 0;
                std::snprintf(badge, sizeof(badge), "%d%%", pct);
            }
            ImVec2 bSz = ImGui::CalcTextSize(badge);
            dl->AddText(
                ImVec2(pMax.x - bSz.x - 3.0f, pMin.y + 2.0f),
                depleted ? IM_COL32(220, 70, 70, 255) : IM_COL32(212, 175, 55, 255),
                badge
            );
        }

        if (ImGui::IsItemHovered()) {
            ImGui::SetTooltip("%s", toolTooltip(tool));
        }

        ImGui::PopID();
    }

    ImGui::End();
}

void HudOverlay::drawSettingsPopup(HudState& state) {
    if (!state.showSettings) return;

    const ImGuiIO& io = ImGui::GetIO();
    const ImVec4 goldCol = ImVec4(0.831f, 0.686f, 0.216f, 1.0f);

    ImGui::SetNextWindowPos(ImVec2(io.DisplaySize.x - 14.0f, 92.0f), ImGuiCond_FirstUseEver, ImVec2(1.0f, 0.0f));
    ImGui::SetNextWindowSize(ImVec2(265.0f, 0.0f), ImGuiCond_Always);
    ImGui::Begin("SETTINGS", &state.showSettings, ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoSavedSettings);

    ImGui::TextColored(goldCol, "TOOLBAR POSITION");
    constexpr const char* kDockLabels[] = { "Bottom", "Top", "Left", "Right" };
    for (int i = 0; i < 4; ++i) {
        if (i > 0) ImGui::SameLine();
        bool active = (static_cast<int>(state.dock) == i);
        if (active) {
            ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.28f, 0.22f, 0.06f, 0.95f));
            ImGui::PushStyleColor(ImGuiCol_Border, goldCol);
        }
        if (ImGui::Button(kDockLabels[i], ImVec2(56.0f, 24.0f))) {
            state.dock = static_cast<DockPosition>(i);
        }
        if (active) ImGui::PopStyleColor(2);
    }

    ImGui::Spacing();
    ImGui::TextColored(goldCol, "BRUSH & SPEED");
    ImGui::SetNextItemWidth(-1.0f);
    ImGui::SliderInt("##SetBrush", &state.brushRadius, 1, 45, "Brush Size: %d px");

    constexpr float kSpeeds[] = { 0.25f, 0.5f, 1.0f, 2.0f };
    constexpr const char* kSpeedLabels[] = { "0.25x", "0.5x", "1x", "2x" };
    for (int i = 0; i < 4; ++i) {
        if (i > 0) ImGui::SameLine();
        bool active = (state.timeScale == kSpeeds[i]);
        if (active) {
            ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.28f, 0.22f, 0.06f, 0.95f));
            ImGui::PushStyleColor(ImGuiCol_Border, goldCol);
        }
        if (ImGui::Button(kSpeedLabels[i], ImVec2(56.0f, 24.0f))) {
            state.timeScale = kSpeeds[i];
        }
        if (active) ImGui::PopStyleColor(2);
    }

    if (ImGui::Button("Step +1 Frame", ImVec2(-1.0f, 24.0f))) {
        state.paused = true;
        state.stepOnce = true;
    }

    ImGui::Spacing();
    ImGui::TextColored(goldCol, "DISPLAY & AUDIO");
    ImGui::Checkbox("Show Live Telemetry Graphs", &state.showTelemetry);
    ImGui::Checkbox("Sound Effects (Synth Audio)", &state.soundEnabled);
    ImGui::TextDisabled("[H] Hide HUD | [Ctrl+Z] Undo | [Wheel] Size");

    ImGui::End();
}

void HudOverlay::drawHelpPopup(HudState& state) {
    if (!state.showHelp) return;

    const ImGuiIO& io = ImGui::GetIO();
    const ImVec4 goldCol = ImVec4(0.831f, 0.686f, 0.216f, 1.0f);

    ImGui::SetNextWindowPos(ImVec2(io.DisplaySize.x * 0.5f, io.DisplaySize.y * 0.45f), ImGuiCond_Appearing, ImVec2(0.5f, 0.5f));
    ImGui::SetNextWindowSize(ImVec2(430.0f, 0.0f), ImGuiCond_Always);
    ImGui::Begin("HINT & ELEMENT GUIDE", &state.showHelp, ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoSavedSettings);

    if (state.mode == GameMode::Puzzle) {
        const PuzzleLevelInfo& info = getPuzzleInfo(state.currentLevel);
        ImGui::TextColored(goldCol, "%s - HINT", info.title);
        ImGui::Separator();
        ImGui::TextWrapped("%s", info.hint);
        ImGui::Spacing();
    }

    ImGui::TextColored(goldCol, "KEY REACTIONS");
    ImGui::Separator();
    ImGui::BulletText("Fire / Lava / Zap + Powder = Chain Explosion");
    ImGui::BulletText("Zap + Metal = Electricity races through wires");
    ImGui::BulletText("Oil + Water = Oil floats and carries fire across water");
    ImGui::BulletText("Water + Vines = Grows lush burnable vines");
    ImGui::BulletText("Acid melts Stone, Wood, Sand, and Powder");
    ImGui::BulletText("Lava + Water = Steam & solid Stone");
    ImGui::BulletText("Swirl = Spins & flings nearby sand, water, and sparks");

    ImGui::Spacing();
    if (ImGui::Button("Got It!", ImVec2(-1.0f, 28.0f))) {
        state.showHelp = false;
    }
    ImGui::End();
}

void HudOverlay::drawTelemetryPopup(const HudState& state, const TelemetryData& telemetry) {
    if (!state.showTelemetry) return;

    const ImVec4 goldCol = ImVec4(0.831f, 0.686f, 0.216f, 1.0f);
    ImGui::SetNextWindowPos(ImVec2(12.0f, 110.0f), ImGuiCond_FirstUseEver);
    ImGui::SetNextWindowSize(ImVec2(240.0f, 0.0f), ImGuiCond_Always);
    ImGui::Begin("LIVE TELEMETRY", nullptr, ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoSavedSettings);

    ImGui::TextColored(goldCol, "Physics:");
    ImGui::SameLine(85.0f);
    ImGui::Text("%.1f Hz", telemetry.physicsHz);

    ImGui::TextColored(goldCol, "Display:");
    ImGui::SameLine(85.0f);
    ImGui::Text("%.1f FPS (%.1f ms)", telemetry.displayFps, telemetry.frameTimeMs);

    ImGui::TextColored(goldCol, "Particles:");
    ImGui::SameLine(85.0f);
    ImGui::Text("%d", telemetry.particleCount);

    ImGui::Separator();
    ImGui::PlotLines("##HzGraph", hzHistory_.data(), kHistorySize, historyOffset_,
                     "Physics Hz", 0.0f, 260.0f, ImVec2(-1.0f, 40.0f));
    ImGui::PushStyleColor(ImGuiCol_PlotLines, ImVec4(0.85f, 0.22f, 0.25f, 1.0f));
    ImGui::PlotLines("##ParticleGraph", particleHistory_.data(), kHistorySize, historyOffset_,
                     "Particles", 0.0f, peakParticles_, ImVec2(-1.0f, 40.0f));
    ImGui::PopStyleColor();
    ImGui::End();
}

void HudOverlay::drawVictoryBanner(HudState& state) {
    if (state.mode != GameMode::Puzzle || !state.coreTriggered) return;

    const ImGuiIO& io = ImGui::GetIO();
    const ImVec4 goldCol = ImVec4(0.95f, 0.80f, 0.30f, 1.0f);

    ImGui::SetNextWindowPos(ImVec2(io.DisplaySize.x * 0.5f, io.DisplaySize.y * 0.34f), ImGuiCond_Always, ImVec2(0.5f, 0.5f));
    ImGui::SetNextWindowSize(ImVec2(340.0f, 0.0f), ImGuiCond_Always);
    ImGui::PushStyleColor(ImGuiCol_Border, goldCol);
    ImGui::Begin("##VictoryModal", nullptr,
        ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoSavedSettings);

    ImGui::TextColored(goldCol, "CORE TRIGGERED - MISSION COMPLETE!");
    ImGui::Separator();

    const bool hasNext = (state.currentLevel + 1 < kPuzzleCount);
    if (hasNext) {
        ImGui::TextWrapped("Clean sabotage! Ready for the next vault?");
    } else {
        ImGui::TextWrapped("All 5 Sabotage Missions cleared! Try Sandbox mode or replay any level.");
    }

    ImGui::Spacing();
    if (hasNext) {
        ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.32f, 0.25f, 0.07f, 0.96f));
        if (ImGui::Button("Next Level ->", ImVec2(155.0f, 30.0f))) {
            state.loadPuzzleIndex = state.currentLevel + 1;
        }
        ImGui::PopStyleColor();
        ImGui::SameLine();
    }
    if (ImGui::Button("Replay", ImVec2(hasNext ? 155.0f : 318.0f, 30.0f))) {
        state.resetLevelRequested = true;
    }

    ImGui::End();
    ImGui::PopStyleColor();
}

void HudOverlay::render(HudState& state, const TelemetryData& telemetry) {
    if (!initialized_) return;

    ImGui_ImplDX11_NewFrame();
    ImGui_ImplWin32_NewFrame();
    ImGui::NewFrame();

    if (!state.visible) {
        const ImVec4 goldCol = ImVec4(0.831f, 0.686f, 0.216f, 1.0f);
        ImGui::SetNextWindowPos(ImVec2(12.0f, 12.0f), ImGuiCond_Always);
        ImGui::Begin("##HudHiddenPill", nullptr,
            ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_AlwaysAutoResize |
            ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoFocusOnAppearing);
        ImGui::TextColored(goldCol, "SAND-LAB");
        ImGui::SameLine();
        ImGui::TextDisabled("| %.0f Hz | [H] Show HUD", telemetry.physicsHz);
        ImGui::End();
    } else {
        drawTopHeader(state, telemetry);
        drawToolBar(state);
        drawSettingsPopup(state);
        drawHelpPopup(state);
        drawTelemetryPopup(state, telemetry);
        drawVictoryBanner(state);
    }

    ImGui::Render();
    ImGui_ImplDX11_RenderDrawData(ImGui::GetDrawData());
}
