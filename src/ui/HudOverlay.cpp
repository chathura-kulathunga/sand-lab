#include "ui/HudOverlay.hpp"
#include <imgui.h>
#include <imgui_impl_win32.h>
#include <imgui_impl_dx11.h>
#include <algorithm>
#include <cstdio>

namespace {
    ImU32 toImU32(uint32_t packed) {
        int r = packed & 0xFF;
        int g = (packed >> 8) & 0xFF;
        int b = (packed >> 16) & 0xFF;
        return IM_COL32(r, g, b, 255);
    }

    struct ToolEntry {
        BrushTool tool;
        const char* label;
    };

    constexpr ToolEntry kToolPalette[] = {
        { BrushTool::Sand,      "  1  Sand"      },
        { BrushTool::Water,     "  2  Water"     },
        { BrushTool::Stone,     "  3  Stone"     },
        { BrushTool::Wood,      "  4  Wood"      },
        { BrushTool::Gunpowder, "  5  Gunpowder" },
        { BrushTool::Fire,      "  6  Fire"      },
        { BrushTool::Acid,      "  7  Acid"      },
        { BrushTool::Metal,     "  8  Metal"     },
        { BrushTool::Lava,      "  9  Lava"      },
        { BrushTool::Lightning, "  0  Lightning" },
        { BrushTool::Eraser,    "  E  Eraser"    }
    };
}

HudOverlay::HudOverlay(HWND hwnd, ID3D11Device* device, ID3D11DeviceContext* context) {
    IMGUI_CHECKVERSION();
    ImGui::CreateContext();

    ImGuiIO& io = ImGui::GetIO();
    io.IniFilename = nullptr; // Keep repo folder clean (no imgui.ini file)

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
    style.WindowRounding    = 6.0f;
    style.FrameRounding     = 4.0f;
    style.GrabRounding      = 4.0f;
    style.WindowBorderSize  = 1.0f;
    style.FrameBorderSize   = 1.0f;
    style.WindowPadding     = ImVec2(10.0f, 10.0f);
    style.FramePadding      = ImVec2(8.0f, 5.0f);
    style.ItemSpacing       = ImVec2(6.0f, 6.0f);

    const ImVec4 obsidianBg   = ImVec4(0.03f, 0.03f, 0.04f, 0.86f);
    const ImVec4 obsidianCard = ImVec4(0.07f, 0.07f, 0.09f, 0.95f);
    const ImVec4 obsidianHov  = ImVec4(0.14f, 0.12f, 0.08f, 0.98f);
    const ImVec4 gold         = ImVec4(0.831f, 0.686f, 0.216f, 1.00f); // #D4AF37
    const ImVec4 goldSoft     = ImVec4(0.831f, 0.686f, 0.216f, 0.35f);
    const ImVec4 goldActive   = ImVec4(0.831f, 0.686f, 0.216f, 0.55f);
    const ImVec4 roseGem      = ImVec4(0.545f, 0.000f, 0.000f, 0.90f); // #8B0000
    const ImVec4 textMain     = ImVec4(0.93f, 0.91f, 0.86f, 1.00f);
    const ImVec4 textDim      = ImVec4(0.58f, 0.56f, 0.50f, 1.00f);

    ImVec4* c = style.Colors;
    c[ImGuiCol_Text]                 = textMain;
    c[ImGuiCol_TextDisabled]         = textDim;
    c[ImGuiCol_WindowBg]             = obsidianBg;
    c[ImGuiCol_Border]               = goldSoft;
    c[ImGuiCol_FrameBg]              = obsidianCard;
    c[ImGuiCol_FrameBgHovered]       = obsidianHov;
    c[ImGuiCol_FrameBgActive]        = goldActive;
    c[ImGuiCol_TitleBg]              = ImVec4(0.05f, 0.05f, 0.06f, 0.95f);
    c[ImGuiCol_TitleBgActive]        = ImVec4(0.08f, 0.07f, 0.04f, 0.98f);
    c[ImGuiCol_SliderGrab]           = gold;
    c[ImGuiCol_SliderGrabActive]     = ImVec4(0.96f, 0.82f, 0.35f, 1.00f);
    c[ImGuiCol_Button]               = obsidianCard;
    c[ImGuiCol_ButtonHovered]        = obsidianHov;
    c[ImGuiCol_ButtonActive]         = goldActive;
    c[ImGuiCol_Separator]            = goldSoft;
    c[ImGuiCol_PlotLines]            = gold;
    c[ImGuiCol_PlotLinesHovered]     = roseGem;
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

void HudOverlay::render(HudState& state, const TelemetryData& telemetry) {
    if (!initialized_) return;

    ImGui_ImplDX11_NewFrame();
    ImGui_ImplWin32_NewFrame();
    ImGui::NewFrame();

    const ImGuiIO& io = ImGui::GetIO();
    const ImVec4 goldCol    = ImVec4(0.831f, 0.686f, 0.216f, 1.0f);
    const ImVec4 roseCol    = ImVec4(0.545f, 0.000f, 0.000f, 0.95f);
    const ImVec4 roseHover  = ImVec4(0.720f, 0.060f, 0.080f, 1.0f);

    if (!state.visible) {
        // Minimal unobtrusive pill in top-left corner when HUD is hidden
        ImGui::SetNextWindowPos(ImVec2(12.0f, 12.0f), ImGuiCond_Always);
        ImGui::Begin("##HudHiddenPill", nullptr,
            ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_AlwaysAutoResize |
            ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoFocusOnAppearing);
        ImGui::TextColored(goldCol, "SAND-LAB");
        ImGui::SameLine();
        ImGui::TextDisabled("| %.0f Hz | [H] Show HUD", telemetry.physicsHz);
        ImGui::End();
    } else {
        // 1. LEFT CONTROL DOCK
        ImGui::SetNextWindowPos(ImVec2(12.0f, 12.0f), ImGuiCond_FirstUseEver);
        ImGui::SetNextWindowSize(ImVec2(244.0f, 0.0f), ImGuiCond_Always);
        ImGui::Begin("SAND-LAB // CONTROLS", nullptr,
            ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoSavedSettings);

        ImGui::TextColored(goldCol, "ELEMENTS");
        ImGui::Separator();

        const float btnW = 108.0f;
        const float btnH = 26.0f;

        for (int i = 0; i < static_cast<int>(std::size(kToolPalette)); ++i) {
            const auto& entry = kToolPalette[i];
            bool isSelected = (state.selectedTool == entry.tool);

            if (i % 2 == 1) ImGui::SameLine();

            if (isSelected) {
                ImVec4 activeBg = (entry.tool == BrushTool::Eraser)
                    ? ImVec4(0.45f, 0.04f, 0.06f, 0.95f)
                    : ImVec4(0.24f, 0.19f, 0.06f, 0.95f);
                ImVec4 activeBorder = (entry.tool == BrushTool::Eraser) ? roseHover : goldCol;
                ImGui::PushStyleColor(ImGuiCol_Button, activeBg);
                ImGui::PushStyleColor(ImGuiCol_ButtonHovered, activeBg);
                ImGui::PushStyleColor(ImGuiCol_Border, activeBorder);
            }

            // Align button text to the left so the color swatch fits cleanly
            ImGui::PushStyleVar(ImGuiStyleVar_ButtonTextAlign, ImVec2(0.05f, 0.5f));
            if (ImGui::Button(entry.label, ImVec2(btnW, btnH))) {
                state.selectedTool = entry.tool;
            }
            ImGui::PopStyleVar();

            // Draw crisp material color swatch on the left edge of the button
            ImVec2 pMin = ImGui::GetItemRectMin();
            ImVec2 pMax = ImGui::GetItemRectMax();
            ImGui::GetWindowDrawList()->AddRectFilled(
                ImVec2(pMin.x + 5.0f, pMin.y + 5.0f),
                ImVec2(pMin.x + 10.0f, pMax.y - 5.0f),
                toImU32(toolPreviewColor(entry.tool)),
                2.0f
            );

            if (isSelected) {
                ImGui::PopStyleColor(3);
            }
        }

        ImGui::Spacing();
        ImGui::TextColored(goldCol, "BRUSH & TIME");
        ImGui::Separator();

        ImGui::SetNextItemWidth(-1.0f);
        ImGui::SliderInt("##BrushRadius", &state.brushRadius, 1, 45, "Brush Size: %d px");

        // Playback buttons: Pause, Step, Clear
        if (state.paused) {
            ImGui::PushStyleColor(ImGuiCol_Button, roseCol);
            ImGui::PushStyleColor(ImGuiCol_ButtonHovered, roseHover);
        }
        if (ImGui::Button(state.paused ? "Resume" : "Pause", ImVec2(72.0f, 26.0f))) {
            state.paused = !state.paused;
        }
        if (state.paused) {
            ImGui::PopStyleColor(2);
        }

        ImGui::SameLine();
        if (ImGui::Button("+1 Tick", ImVec2(72.0f, 26.0f))) {
            state.paused = true;
            state.stepOnce = true;
        }

        ImGui::SameLine();
        ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.32f, 0.04f, 0.05f, 0.90f));
        ImGui::PushStyleColor(ImGuiCol_ButtonHovered, roseHover);
        if (ImGui::Button("Clear", ImVec2(68.0f, 26.0f))) {
            state.clearRequested = true;
        }
        ImGui::PopStyleColor(2);

        // Speed selector for slow-motion explosions
        constexpr float kSpeeds[] = { 0.25f, 0.5f, 1.0f, 2.0f };
        constexpr const char* kSpeedLabels[] = { "0.25x", "0.5x", "1x", "2x" };
        for (int i = 0; i < 4; ++i) {
            if (i > 0) ImGui::SameLine();
            bool active = (state.timeScale == kSpeeds[i]);
            if (active) {
                ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.26f, 0.20f, 0.06f, 0.95f));
                ImGui::PushStyleColor(ImGuiCol_Border, goldCol);
            }
            if (ImGui::Button(kSpeedLabels[i], ImVec2(51.5f, 24.0f))) {
                state.timeScale = kSpeeds[i];
            }
            if (active) {
                ImGui::PopStyleColor(2);
            }
        }

        ImGui::Spacing();
        ImGui::TextDisabled("[H] Hide HUD | Wheel: Size | RMB: Erase");
        ImGui::End();

        // 2. TOP-RIGHT LIVE TELEMETRY PANEL
        const float telemetryW = 248.0f;
        ImGui::SetNextWindowPos(ImVec2(io.DisplaySize.x - telemetryW - 12.0f, 12.0f), ImGuiCond_Always);
        ImGui::SetNextWindowSize(ImVec2(telemetryW, 0.0f), ImGuiCond_Always);
        ImGui::Begin("LIVE TELEMETRY", nullptr,
            ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoMove |
            ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoSavedSettings);

        ImGui::TextColored(goldCol, "Physics:");
        ImGui::SameLine(90.0f);
        ImGui::Text("%.1f Hz  (%.2gx)", telemetry.physicsHz, state.timeScale);

        ImGui::TextColored(goldCol, "Display:");
        ImGui::SameLine(90.0f);
        ImGui::Text("%.1f FPS (%.1f ms)", telemetry.displayFps, telemetry.frameTimeMs);

        ImGui::TextColored(goldCol, "Particles:");
        ImGui::SameLine(90.0f);
        float fillPct = (telemetry.maxParticles > 0)
            ? (100.0f * telemetry.particleCount / telemetry.maxParticles)
            : 0.0f;
        ImGui::Text("%d (%.1f%%)", telemetry.particleCount, fillPct);

        ImGui::TextColored(goldCol, "Grid:");
        ImGui::SameLine(90.0f);
        ImGui::Text("%dx%d", telemetry.gridWidth, telemetry.gridHeight);

        ImGui::Separator();

        ImGui::TextDisabled("Physics Clock (Hz)");
        ImGui::PlotLines("##HzGraph", hzHistory_.data(), kHistorySize, historyOffset_,
                         nullptr, 0.0f, 260.0f, ImVec2(-1.0f, 44.0f));

        ImGui::TextDisabled("Active Particles");
        ImGui::PushStyleColor(ImGuiCol_PlotLines, ImVec4(0.85f, 0.22f, 0.25f, 1.0f));
        ImGui::PlotLines("##ParticleGraph", particleHistory_.data(), kHistorySize, historyOffset_,
                         nullptr, 0.0f, peakParticles_, ImVec2(-1.0f, 44.0f));
        ImGui::PopStyleColor();

        ImGui::End();
    }

    ImGui::Render();
    ImGui_ImplDX11_RenderDrawData(ImGui::GetDrawData());
}
