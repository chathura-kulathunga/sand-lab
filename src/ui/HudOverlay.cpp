#include "ui/HudOverlay.hpp"
#include <imgui.h>
#include <imgui_impl_win32.h>
#include <imgui_impl_dx11.h>
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <vector>

namespace {
    bool fileExists(const char* path) {
        DWORD attrs = GetFileAttributesA(path);
        return (attrs != INVALID_FILE_ATTRIBUTES) && !(attrs & FILE_ATTRIBUTE_DIRECTORY);
    }

    ImVec4 themeAccentColor(ThemeId theme) {
        switch (theme) {
            case ThemeId::JadeZen:        return ImVec4(0.38f, 0.86f, 0.62f, 1.0f);
            case ThemeId::CrimsonCaldera: return ImVec4(0.96f, 0.44f, 0.24f, 1.0f);
            case ThemeId::BiolumeTrench:  return ImVec4(0.32f, 0.84f, 0.98f, 1.0f);
            case ThemeId::GoldenCitadel:  return ImVec4(0.96f, 0.80f, 0.34f, 1.0f);
            default:                      return ImVec4(0.86f, 0.71f, 0.24f, 1.0f);
        }
    }

    int countClearedLevels(const std::unordered_set<std::string>& clearedTitles) {
        int total = getPuzzleCount();
        int cleared = 0;
        for (int i = 0; i < total; ++i) {
            if (clearedTitles.count(getPuzzleInfo(i).title) > 0) {
                ++cleared;
            }
        }
        return cleared;
    }

    void drawToolIcon(ImDrawList* dl, BrushTool tool, ImVec2 c, float s, bool locked) {
        auto col = [&](int r, int g, int b, int a = 255) -> ImU32 {
            if (locked) {
                int gray = (r + g + b) / 4;
                return IM_COL32(gray, gray, gray, std::min(a, 130));
            }
            return IM_COL32(r, g, b, a);
        };

        const ImU32 outline = col(12, 12, 16, 220);

        switch (tool) {
            case BrushTool::Sand:
                dl->AddTriangleFilled(ImVec2(c.x, c.y - s * 0.78f), ImVec2(c.x - s * 0.98f, c.y + s * 0.72f), ImVec2(c.x + s * 0.98f, c.y + s * 0.72f), col(185, 142, 42));
                dl->AddTriangleFilled(ImVec2(c.x - s * 0.05f, c.y - s * 0.70f), ImVec2(c.x - s * 0.82f, c.y + s * 0.68f), ImVec2(c.x + s * 0.55f, c.y + s * 0.68f), col(236, 196, 84));
                dl->AddTriangle(ImVec2(c.x, c.y - s * 0.78f), ImVec2(c.x - s * 0.98f, c.y + s * 0.72f), ImVec2(c.x + s * 0.98f, c.y + s * 0.72f), outline, 1.4f);
                dl->AddCircleFilled(ImVec2(c.x - s * 0.28f, c.y + s * 0.25f), s * 0.12f, col(255, 240, 165));
                dl->AddCircleFilled(ImVec2(c.x + s * 0.22f, c.y + s * 0.10f), s * 0.11f, col(150, 110, 28));
                dl->AddCircleFilled(ImVec2(c.x + s * 0.05f, c.y + s * 0.45f), s * 0.10f, col(255, 232, 135));
                break;

            case BrushTool::Water:
                dl->AddTriangleFilled(ImVec2(c.x, c.y - s * 0.92f), ImVec2(c.x - s * 0.68f, c.y + s * 0.14f), ImVec2(c.x + s * 0.68f, c.y + s * 0.14f), col(32, 128, 238));
                dl->AddCircleFilled(ImVec2(c.x, c.y + s * 0.24f), s * 0.68f, col(32, 128, 238));
                dl->AddCircleFilled(ImVec2(c.x - s * 0.08f, c.y + s * 0.18f), s * 0.48f, col(68, 172, 255));
                dl->AddCircleFilled(ImVec2(c.x - s * 0.24f, c.y + s * 0.06f), s * 0.18f, col(205, 240, 255));
                dl->AddCircle(ImVec2(c.x, c.y + s * 0.24f), s * 0.68f, outline, 16, 1.2f);
                break;

            case BrushTool::Stone:
                dl->AddRectFilled(ImVec2(c.x - s * 0.85f, c.y - s * 0.65f), ImVec2(c.x + s * 0.85f, c.y + s * 0.68f), col(118, 124, 136), 3.0f);
                dl->AddRectFilled(ImVec2(c.x - s * 0.80f, c.y - s * 0.60f), ImVec2(c.x - s * 0.04f, c.y - s * 0.04f), col(152, 158, 172), 1.5f);
                dl->AddRectFilled(ImVec2(c.x + s * 0.04f, c.y + s * 0.04f), ImVec2(c.x + s * 0.80f, c.y + s * 0.62f), col(138, 144, 156), 1.5f);
                dl->AddLine(ImVec2(c.x - s * 0.85f, c.y), ImVec2(c.x + s * 0.85f, c.y), col(50, 54, 62), 2.0f);
                dl->AddLine(ImVec2(c.x, c.y - s * 0.65f), ImVec2(c.x, c.y), col(50, 54, 62), 2.0f);
                dl->AddLine(ImVec2(c.x - s * 0.35f, c.y), ImVec2(c.x - s * 0.35f, c.y + s * 0.68f), col(50, 54, 62), 2.0f);
                dl->AddRect(ImVec2(c.x - s * 0.85f, c.y - s * 0.65f), ImVec2(c.x + s * 0.85f, c.y + s * 0.68f), outline, 3.0f, 0, 1.4f);
                break;

            case BrushTool::Wood:
                dl->AddRectFilled(ImVec2(c.x - s * 0.88f, c.y - s * 0.50f), ImVec2(c.x + s * 0.62f, c.y + s * 0.50f), col(134, 78, 38), 4.0f);
                dl->AddLine(ImVec2(c.x - s * 0.72f, c.y - s * 0.20f), ImVec2(c.x + s * 0.20f, c.y - s * 0.20f), col(172, 110, 58), 1.6f);
                dl->AddLine(ImVec2(c.x - s * 0.78f, c.y + s * 0.18f), ImVec2(c.x + s * 0.12f, c.y + s * 0.18f), col(92, 52, 24), 1.6f);
                dl->AddCircleFilled(ImVec2(c.x + s * 0.52f, c.y), s * 0.48f, col(206, 152, 92));
                dl->AddCircle(ImVec2(c.x + s * 0.52f, c.y), s * 0.48f, col(96, 54, 24), 16, 1.5f);
                dl->AddCircle(ImVec2(c.x + s * 0.52f, c.y), s * 0.24f, col(124, 72, 34), 12, 1.3f);
                break;

            case BrushTool::Oil:
                dl->AddTriangleFilled(ImVec2(c.x, c.y - s * 0.90f), ImVec2(c.x - s * 0.65f, c.y + s * 0.16f), ImVec2(c.x + s * 0.65f, c.y + s * 0.16f), col(94, 54, 18));
                dl->AddCircleFilled(ImVec2(c.x, c.y + s * 0.24f), s * 0.65f, col(94, 54, 18));
                dl->AddCircleFilled(ImVec2(c.x - s * 0.08f, c.y + s * 0.18f), s * 0.44f, col(148, 92, 34));
                dl->AddCircleFilled(ImVec2(c.x - s * 0.22f, c.y + s * 0.04f), s * 0.18f, col(232, 184, 108));
                dl->AddCircle(ImVec2(c.x, c.y + s * 0.24f), s * 0.65f, outline, 16, 1.2f);
                break;

            case BrushTool::Vines:
                dl->AddLine(ImVec2(c.x, c.y + s * 0.80f), ImVec2(c.x, c.y - s * 0.72f), col(44, 152, 54), 2.8f);
                dl->AddCircleFilled(ImVec2(c.x - s * 0.48f, c.y - s * 0.12f), s * 0.36f, col(62, 198, 74));
                dl->AddCircleFilled(ImVec2(c.x + s * 0.48f, c.y - s * 0.38f), s * 0.34f, col(82, 224, 92));
                dl->AddCircleFilled(ImVec2(c.x + s * 0.38f, c.y + s * 0.26f), s * 0.30f, col(54, 178, 66));
                dl->AddCircleFilled(ImVec2(c.x - s * 0.34f, c.y + s * 0.42f), s * 0.24f, col(46, 162, 58));
                break;

            case BrushTool::Gunpowder:
                dl->AddTriangleFilled(ImVec2(c.x, c.y - s * 0.56f), ImVec2(c.x - s * 0.92f, c.y + s * 0.74f), ImVec2(c.x + s * 0.92f, c.y + s * 0.74f), col(82, 78, 74));
                dl->AddTriangleFilled(ImVec2(c.x - s * 0.08f, c.y - s * 0.48f), ImVec2(c.x - s * 0.74f, c.y + s * 0.70f), ImVec2(c.x + s * 0.42f, c.y + s * 0.70f), col(118, 114, 108));
                dl->AddLine(ImVec2(c.x, c.y - s * 0.54f), ImVec2(c.x + s * 0.42f, c.y - s * 0.82f), col(195, 165, 110), 2.0f);
                dl->AddCircleFilled(ImVec2(c.x + s * 0.48f, c.y - s * 0.82f), s * 0.26f, col(255, 130, 28));
                dl->AddCircleFilled(ImVec2(c.x + s * 0.48f, c.y - s * 0.82f), s * 0.13f, col(255, 242, 150));
                break;

            case BrushTool::Fire:
                dl->AddTriangleFilled(ImVec2(c.x, c.y - s * 0.95f), ImVec2(c.x - s * 0.74f, c.y + s * 0.44f), ImVec2(c.x + s * 0.74f, c.y + s * 0.44f), col(245, 72, 18));
                dl->AddCircleFilled(ImVec2(c.x, c.y + s * 0.30f), s * 0.62f, col(255, 98, 22));
                dl->AddTriangleFilled(ImVec2(c.x, c.y - s * 0.52f), ImVec2(c.x - s * 0.46f, c.y + s * 0.42f), ImVec2(c.x + s * 0.46f, c.y + s * 0.42f), col(255, 178, 38));
                dl->AddCircleFilled(ImVec2(c.x, c.y + s * 0.38f), s * 0.34f, col(255, 242, 135));
                break;

            case BrushTool::Acid:
                dl->AddRectFilled(ImVec2(c.x - s * 0.30f, c.y - s * 0.88f), ImVec2(c.x + s * 0.30f, c.y - s * 0.62f), col(165, 118, 68), 2.0f);
                dl->AddRectFilled(ImVec2(c.x - s * 0.24f, c.y - s * 0.64f), ImVec2(c.x + s * 0.24f, c.y - s * 0.24f), col(185, 225, 198));
                dl->AddCircleFilled(ImVec2(c.x, c.y + s * 0.22f), s * 0.66f, col(38, 212, 68));
                dl->AddCircleFilled(ImVec2(c.x, c.y + s * 0.28f), s * 0.48f, col(92, 255, 114));
                dl->AddCircleFilled(ImVec2(c.x - s * 0.22f, c.y + s * 0.08f), s * 0.16f, col(225, 255, 232));
                dl->AddCircle(ImVec2(c.x, c.y + s * 0.22f), s * 0.66f, outline, 16, 1.3f);
                break;

            case BrushTool::Metal:
                dl->AddRectFilled(ImVec2(c.x - s * 0.88f, c.y - s * 0.54f), ImVec2(c.x + s * 0.88f, c.y + s * 0.54f), col(152, 172, 194), 3.0f);
                dl->AddRectFilled(ImVec2(c.x - s * 0.80f, c.y - s * 0.46f), ImVec2(c.x + s * 0.80f, c.y - s * 0.14f), col(220, 234, 250), 2.0f);
                dl->AddCircleFilled(ImVec2(c.x - s * 0.58f, c.y + s * 0.24f), s * 0.12f, col(240, 248, 255));
                dl->AddCircleFilled(ImVec2(c.x + s * 0.58f, c.y + s * 0.24f), s * 0.12f, col(240, 248, 255));
                dl->AddRect(ImVec2(c.x - s * 0.88f, c.y - s * 0.54f), ImVec2(c.x + s * 0.88f, c.y + s * 0.54f), outline, 3.0f, 0, 1.4f);
                break;

            case BrushTool::Lava:
                dl->AddRectFilled(ImVec2(c.x - s * 0.88f, c.y - s * 0.36f), ImVec2(c.x + s * 0.88f, c.y + s * 0.58f), col(235, 58, 16), 4.0f);
                dl->AddRectFilled(ImVec2(c.x - s * 0.72f, c.y - s * 0.24f), ImVec2(c.x + s * 0.72f, c.y + s * 0.26f), col(255, 132, 24), 3.0f);
                dl->AddCircleFilled(ImVec2(c.x - s * 0.30f, c.y + s * 0.04f), s * 0.24f, col(255, 228, 86));
                dl->AddCircleFilled(ImVec2(c.x + s * 0.34f, c.y + s * 0.08f), s * 0.18f, col(255, 205, 62));
                dl->AddRect(ImVec2(c.x - s * 0.88f, c.y - s * 0.36f), ImVec2(c.x + s * 0.88f, c.y + s * 0.58f), outline, 4.0f, 0, 1.3f);
                break;

            case BrushTool::Lightning:
                dl->AddTriangleFilled(ImVec2(c.x + s * 0.28f, c.y - s * 0.94f), ImVec2(c.x - s * 0.62f, c.y + s * 0.08f), ImVec2(c.x + s * 0.14f, c.y + s * 0.08f), col(92, 228, 255));
                dl->AddTriangleFilled(ImVec2(c.x - s * 0.28f, c.y + s * 0.94f), ImVec2(c.x + s * 0.62f, c.y - s * 0.08f), ImVec2(c.x - s * 0.14f, c.y - s * 0.08f), col(185, 248, 255));
                break;

            case BrushTool::Swirl:
                dl->AddCircle(c, s * 0.78f, col(58, 204, 255), 24, 2.6f);
                dl->AddCircle(c, s * 0.46f, col(224, 184, 62), 18, 2.2f);
                dl->AddCircleFilled(c, s * 0.20f, col(230, 252, 255));
                break;

            case BrushTool::Tap:
                dl->AddRectFilled(ImVec2(c.x - s * 0.42f, c.y - s * 0.76f), ImVec2(c.x + s * 0.12f, c.y - s * 0.52f), col(236, 198, 78), 2.0f);
                dl->AddRectFilled(ImVec2(c.x - s * 0.22f, c.y - s * 0.54f), ImVec2(c.x - s * 0.06f, c.y - s * 0.26f), col(184, 146, 38));
                dl->AddRectFilled(ImVec2(c.x - s * 0.78f, c.y - s * 0.30f), ImVec2(c.x + s * 0.48f, c.y + s * 0.10f), col(218, 178, 56), 2.5f);
                dl->AddRectFilled(ImVec2(c.x + s * 0.16f, c.y - s * 0.04f), ImVec2(c.x + s * 0.52f, c.y + s * 0.38f), col(196, 156, 44), 2.0f);
                dl->AddCircleFilled(ImVec2(c.x + s * 0.34f, c.y + s * 0.72f), s * 0.24f, col(58, 172, 255));
                break;

            case BrushTool::Eraser:
                dl->AddRectFilled(ImVec2(c.x - s * 0.78f, c.y - s * 0.48f), ImVec2(c.x + s * 0.78f, c.y + s * 0.48f), col(222, 86, 108), 4.0f);
                dl->AddRectFilled(ImVec2(c.x - s * 0.78f, c.y - s * 0.48f), ImVec2(c.x - s * 0.12f, c.y + s * 0.48f), col(246, 238, 240), 3.0f);
                dl->AddRect(ImVec2(c.x - s * 0.78f, c.y - s * 0.48f), ImVec2(c.x + s * 0.78f, c.y + s * 0.48f), outline, 4.0f, 0, 1.4f);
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

    loadCrispFonts(hwnd);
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

void HudOverlay::loadCrispFonts(HWND hwnd) {
    HDC hdc = GetDC(hwnd);
    int dpiX = hdc ? GetDeviceCaps(hdc, LOGPIXELSX) : 96;
    if (hdc) ReleaseDC(hwnd, hdc);

    uiScale_ = std::clamp(static_cast<float>(dpiX) / 96.0f, 1.0f, 1.45f);

    ImGuiIO& io = ImGui::GetIO();
    const char* uiCandidates[] = {
        "C:\\Windows\\Fonts\\seguisb.ttf",
        "C:\\Windows\\Fonts\\segoeui.ttf",
        "C:\\Windows\\Fonts\\arial.ttf"
    };
    const char* boldCandidates[] = {
        "C:\\Windows\\Fonts\\segoeuib.ttf",
        "C:\\Windows\\Fonts\\seguisb.ttf",
        "C:\\Windows\\Fonts\\arialbd.ttf"
    };

    const char* pickedUi = nullptr;
    for (const char* path : uiCandidates) {
        if (fileExists(path)) { pickedUi = path; break; }
    }
    const char* pickedBold = nullptr;
    for (const char* path : boldCandidates) {
        if (fileExists(path)) { pickedBold = path; break; }
    }

    if (pickedUi) {
        uiFont_ = io.Fonts->AddFontFromFileTTF(pickedUi, std::round(17.5f * uiScale_));
        smallFont_ = io.Fonts->AddFontFromFileTTF(pickedUi, std::round(14.5f * uiScale_));
    } else {
        uiFont_ = io.Fonts->AddFontDefault();
        smallFont_ = uiFont_;
    }

    if (pickedBold) {
        titleFont_ = io.Fonts->AddFontFromFileTTF(pickedBold, std::round(20.0f * uiScale_));
    } else {
        titleFont_ = uiFont_;
    }
}

void HudOverlay::applyObsidianGoldTheme() {
    ImGuiStyle& style = ImGui::GetStyle();
    style.WindowRounding    = 9.0f;
    style.FrameRounding     = 6.0f;
    style.GrabRounding      = 5.0f;
    style.PopupRounding     = 8.0f;
    style.WindowBorderSize  = 1.2f;
    style.FrameBorderSize   = 1.0f;
    style.WindowPadding     = ImVec2(12.0f, 10.0f);
    style.FramePadding      = ImVec2(10.0f, 6.0f);
    style.ItemSpacing       = ImVec2(7.0f, 7.0f);
    style.ScaleAllSizes(uiScale_);

    const ImVec4 obsidianBg   = ImVec4(0.035f, 0.038f, 0.052f, 0.92f);
    const ImVec4 obsidianCard = ImVec4(0.090f, 0.096f, 0.124f, 0.96f);
    const ImVec4 obsidianHov  = ImVec4(0.180f, 0.148f, 0.075f, 0.98f);
    const ImVec4 gold         = ImVec4(0.831f, 0.686f, 0.216f, 1.00f);
    const ImVec4 goldSoft     = ImVec4(0.831f, 0.686f, 0.216f, 0.45f);
    const ImVec4 goldActive   = ImVec4(0.831f, 0.686f, 0.216f, 0.60f);
    const ImVec4 textMain     = ImVec4(0.96f, 0.94f, 0.89f, 1.00f);
    const ImVec4 textDim      = ImVec4(0.64f, 0.62f, 0.56f, 1.00f);

    ImVec4* c = style.Colors;
    c[ImGuiCol_Text]                 = textMain;
    c[ImGuiCol_TextDisabled]         = textDim;
    c[ImGuiCol_WindowBg]             = obsidianBg;
    c[ImGuiCol_PopupBg]              = ImVec4(0.05f, 0.055f, 0.075f, 0.97f);
    c[ImGuiCol_Border]               = goldSoft;
    c[ImGuiCol_FrameBg]              = obsidianCard;
    c[ImGuiCol_FrameBgHovered]       = obsidianHov;
    c[ImGuiCol_FrameBgActive]        = goldActive;
    c[ImGuiCol_TitleBg]              = ImVec4(0.05f, 0.055f, 0.07f, 0.96f);
    c[ImGuiCol_TitleBgActive]        = ImVec4(0.11f, 0.09f, 0.045f, 0.98f);
    c[ImGuiCol_SliderGrab]           = gold;
    c[ImGuiCol_SliderGrabActive]     = ImVec4(0.98f, 0.84f, 0.36f, 1.00f);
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
    const ImVec4 goldCol = ImVec4(0.86f, 0.71f, 0.24f, 1.0f);
    const ImVec4 accentCol = themeAccentColor(state.currentTheme);
    const ImVec4 roseCol = ImVec4(0.62f, 0.06f, 0.08f, 0.95f);

    float topY = (state.dock == DockPosition::Top) ? (96.0f * uiScale_) : (12.0f * uiScale_);

    // Top-left Mode & Mission Panel
    ImGui::SetNextWindowPos(ImVec2(14.0f * uiScale_, topY), ImGuiCond_Always);
    ImGui::Begin("##TopMissionBar", nullptr,
        ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_AlwaysAutoResize |
        ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoMove);

    bool isPuzzle = (state.mode == GameMode::Puzzle);
    if (isPuzzle) {
        ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.30f, 0.23f, 0.06f, 0.96f));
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
        ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.30f, 0.23f, 0.06f, 0.96f));
        ImGui::PushStyleColor(ImGuiCol_Border, goldCol);
    }
    if (ImGui::Button("Sandbox")) {
        if (state.mode != GameMode::Sandbox) {
            state.mode = GameMode::Sandbox;
            state.showLevelSelect = false;
            state.loadPresetIndex = static_cast<int>(state.currentPreset);
        }
    }
    if (!isPuzzle) ImGui::PopStyleColor(2);

    ImGui::SameLine();
    ImGui::TextDisabled("|");
    ImGui::SameLine();

    if (state.mode == GameMode::Puzzle) {
        const int totalLevels = getPuzzleCount();
        const PuzzleLevelInfo& info = getPuzzleInfo(state.currentLevel);

        if (state.showLevelSelect) ImGui::PushStyleColor(ImGuiCol_Border, accentCol);
        char lvlBtn[32];
        std::snprintf(lvlBtn, sizeof(lvlBtn), "Map %d/%d", state.currentLevel + 1, totalLevels);
        if (ImGui::Button(lvlBtn)) {
            state.showLevelSelect = !state.showLevelSelect;
        }
        if (state.showLevelSelect) ImGui::PopStyleColor();

        ImGui::SameLine();
        if (ImGui::Button("<")) {
            state.loadPuzzleIndex = (state.currentLevel + totalLevels - 1) % totalLevels;
        }
        ImGui::SameLine();
        if (titleFont_) ImGui::PushFont(titleFont_);
        ImGui::TextColored(accentCol, "%s", info.title.c_str());
        if (titleFont_) ImGui::PopFont();
        ImGui::SameLine();
        if (ImGui::Button(">")) {
            state.loadPuzzleIndex = (state.currentLevel + 1) % totalLevels;
        }

        if (smallFont_) ImGui::PushFont(smallFont_);
        ImGui::TextColored(ImVec4(accentCol.x, accentCol.y, accentCol.z, 0.85f), "%s", info.chapter.c_str());
        ImGui::SameLine();
        ImGui::TextDisabled("-");
        ImGui::SameLine();
        ImGui::Text("%s", info.objective.c_str());
        if (smallFont_) ImGui::PopFont();
    } else {
        constexpr const char* kPresetNames[] = { "Volcano vs Dam", "Fortress Breach", "Acid & Vines", "Blank" };
        for (int i = 0; i < 4; ++i) {
            if (i > 0) ImGui::SameLine();
            bool active = (static_cast<int>(state.currentPreset) == i);
            if (active) {
                ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.28f, 0.21f, 0.06f, 0.96f));
                ImGui::PushStyleColor(ImGuiCol_Border, accentCol);
            }
            if (ImGui::Button(kPresetNames[i])) {
                state.loadPresetIndex = i;
            }
            if (active) ImGui::PopStyleColor(2);
        }
        if (smallFont_) ImGui::PushFont(smallFont_);
        ImGui::TextColored(accentCol, "Theme: %s", themeName(state.currentTheme));
        ImGui::SameLine();
        ImGui::TextDisabled("(Change in Settings)");
        if (smallFont_) ImGui::PopFont();
    }
    ImGui::End();

    // Top-right Action Bar
    ImGui::SetNextWindowPos(ImVec2(io.DisplaySize.x - 14.0f * uiScale_, topY), ImGuiCond_Always, ImVec2(1.0f, 0.0f));
    ImGui::Begin("##TopActionsBar", nullptr,
        ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_AlwaysAutoResize |
        ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoMove);

    ImGui::BeginDisabled(!state.canUndo);
    if (ImGui::Button("Undo")) state.undoRequested = true;
    ImGui::EndDisabled();
    if (ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled)) ImGui::SetTooltip("Undo (Ctrl+Z)");

    ImGui::SameLine();
    ImGui::BeginDisabled(!state.canRedo);
    if (ImGui::Button("Redo")) state.redoRequested = true;
    ImGui::EndDisabled();
    if (ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled)) ImGui::SetTooltip("Redo (Ctrl+Y)");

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

    ImGui::SameLine();
    if (state.showSettings) ImGui::PushStyleColor(ImGuiCol_Border, goldCol);
    if (ImGui::Button("Settings")) state.showSettings = !state.showSettings;
    if (state.showSettings) ImGui::PopStyleColor();

    if (smallFont_) ImGui::PushFont(smallFont_);
    ImGui::TextDisabled("%.0f Hz  |  %d px  |  Brush %d  |  %.2gx",
        telemetry.physicsHz, telemetry.particleCount, state.brushRadius, state.timeScale);
    if (smallFont_) ImGui::PopFont();

    ImGui::End();
}

void HudOverlay::drawToolBar(HudState& state) {
    const ImGuiIO& io = ImGui::GetIO();
    const ImVec4 goldCol = ImVec4(0.86f, 0.71f, 0.24f, 1.0f);
    const bool horizontal = (state.dock == DockPosition::Bottom || state.dock == DockPosition::Top);

    const bool isPuzzle = (state.mode == GameMode::Puzzle);
    int visibleCount = 0;
    for (int i = 0; i < kBrushToolCount; ++i) {
        int toolIdx = static_cast<int>(kAllTools[i]);
        if (isPuzzle && getPuzzleInfo(state.currentLevel).budgets[toolIdx] == 0) continue;
        ++visibleCount;
    }

    float tileW = 72.0f * uiScale_;
    float tileH = 66.0f * uiScale_;

    if (horizontal && visibleCount > 0) {
        float availW = io.DisplaySize.x - 44.0f * uiScale_;
        float spacing = ImGui::GetStyle().ItemSpacing.x;
        float maxTileW = (availW - spacing * (visibleCount - 1)) / static_cast<float>(visibleCount);
        tileW = std::clamp(maxTileW, 56.0f * uiScale_, 82.0f * uiScale_);
    } else if (!horizontal) {
        tileW = 74.0f * uiScale_;
        tileH = 62.0f * uiScale_;
    }

    ImVec2 pos{};
    ImVec2 pivot{};
    switch (state.dock) {
        case DockPosition::Bottom: pos = ImVec2(io.DisplaySize.x * 0.5f, io.DisplaySize.y - 12.0f * uiScale_); pivot = ImVec2(0.5f, 1.0f); break;
        case DockPosition::Top:    pos = ImVec2(io.DisplaySize.x * 0.5f, 12.0f * uiScale_);                    pivot = ImVec2(0.5f, 0.0f); break;
        case DockPosition::Left:   pos = ImVec2(14.0f * uiScale_, io.DisplaySize.y * 0.54f);                   pivot = ImVec2(0.0f, 0.5f); break;
        case DockPosition::Right:  pos = ImVec2(io.DisplaySize.x - 14.0f * uiScale_, io.DisplaySize.y * 0.54f);pivot = ImVec2(1.0f, 0.5f); break;
    }

    ImGui::SetNextWindowPos(pos, ImGuiCond_Always, pivot);
    ImGui::Begin("##ToolDock", nullptr,
        ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_AlwaysAutoResize |
        ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoMove);

    int visibleIndex = 0;
    for (int i = 0; i < kBrushToolCount; ++i) {
        BrushTool tool = kAllTools[i];
        int toolIdx = static_cast<int>(tool);

        const int maxBudget = isPuzzle ? getPuzzleInfo(state.currentLevel).budgets[toolIdx] : -1;
        if (isPuzzle && maxBudget == 0) continue;

        const bool infinite = !isPuzzle || (maxBudget < 0);
        int remaining = isPuzzle ? state.budgets[toolIdx] : -1;
        bool depleted = (!infinite && remaining <= 0);
        bool selected = (state.selectedTool == tool);

        if (horizontal) {
            if (visibleIndex > 0) ImGui::SameLine();
        } else {
            if (visibleIndex % 2 == 1) ImGui::SameLine();
        }
        ++visibleIndex;

        ImGui::PushID(toolIdx);
        if (selected) {
            ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.26f, 0.20f, 0.06f, 0.96f));
            ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4(0.32f, 0.24f, 0.08f, 0.98f));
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

        if (selected) {
            dl->AddRect(ImVec2(pMin.x + 1.0f, pMin.y + 1.0f), ImVec2(pMax.x - 1.0f, pMax.y - 1.0f),
                        IM_COL32(235, 195, 72, 160), 5.0f, 0, 1.5f);
        }

        float iconSize = std::min(tileW, tileH) * 0.25f;
        drawToolIcon(dl, tool, ImVec2((pMin.x + pMax.x) * 0.5f, pMin.y + tileH * 0.37f), iconSize, depleted);

        if (smallFont_) ImGui::PushFont(smallFont_);
        const char* lbl = toolLabel(tool);
        ImVec2 textSz = ImGui::CalcTextSize(lbl);
        dl->AddText(
            ImVec2((pMin.x + pMax.x - textSz.x) * 0.5f, pMax.y - textSz.y - 5.0f * uiScale_),
            depleted ? IM_COL32(130, 125, 120, 180) : (selected ? IM_COL32(255, 226, 125, 255) : IM_COL32(238, 234, 224, 255)),
            lbl
        );

        if (isPuzzle) {
            char badge[16];
            if (infinite) {
                std::snprintf(badge, sizeof(badge), "INF");
            } else if (tool == BrushTool::Lightning) {
                std::snprintf(badge, sizeof(badge), "%dx", remaining);
            } else {
                int pct = std::clamp((remaining * 100) / maxBudget, 0, 100);
                std::snprintf(badge, sizeof(badge), "%d%%", pct);
            }
            ImVec2 bSz = ImGui::CalcTextSize(badge);
            dl->AddText(
                ImVec2(pMax.x - bSz.x - 4.0f * uiScale_, pMin.y + 3.0f * uiScale_),
                depleted ? IM_COL32(235, 75, 75, 255) : (infinite ? IM_COL32(95, 225, 255, 255) : IM_COL32(228, 190, 68, 255)),
                badge
            );
        }
        if (smallFont_) ImGui::PopFont();

        if (ImGui::IsItemHovered()) {
            ImGui::SetTooltip("%s", toolTooltip(tool));
        }

        ImGui::PopID();
    }

    ImGui::End();
}

void HudOverlay::drawLevelSelectPopup(HudState& state) {
    if (!state.showLevelSelect) return;

    const ImGuiIO& io = ImGui::GetIO();
    const int totalLevels = getPuzzleCount();
    const int cleared = countClearedLevels(state.clearedTitles);

    ImGui::SetNextWindowPos(ImVec2(io.DisplaySize.x * 0.5f, io.DisplaySize.y * 0.48f), ImGuiCond_Appearing, ImVec2(0.5f, 0.5f));
    ImGui::SetNextWindowSizeConstraints(ImVec2(640.0f * uiScale_, 220.0f * uiScale_), ImVec2(640.0f * uiScale_, io.DisplaySize.y * 0.78f));

    char header[64];
    std::snprintf(header, sizeof(header), "CAMPAIGN MAP (%d VAULTS)###CampaignMap", totalLevels);
    ImGui::Begin(header, &state.showLevelSelect,
        ImGuiWindowFlags_AlwaysAutoResize | ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoSavedSettings);

    ImGui::TextDisabled("Cleared: %d / %d  |  Source: %s",
        cleared, totalLevels, state.usingExternalLevels ? "levels/ folder" : "Built-in");
    ImGui::Separator();

    // Group levels dynamically by chapter name so added .lvl files appear automatically
    struct ChapterGroup {
        std::string name;
        ThemeId theme;
        std::vector<int> indices;
    };
    std::vector<ChapterGroup> groups;
    for (int i = 0; i < totalLevels; ++i) {
        const PuzzleLevelInfo& info = getPuzzleInfo(i);
        auto it = std::find_if(groups.begin(), groups.end(), [&](const ChapterGroup& g) {
            return g.name == info.chapter;
        });
        if (it == groups.end()) {
            groups.push_back({ info.chapter, info.theme, { i } });
        } else {
            it->indices.push_back(i);
        }
    }

    const float btnW = 194.0f * uiScale_;
    const float btnH = 34.0f * uiScale_;

    for (size_t gIdx = 0; gIdx < groups.size(); ++gIdx) {
        const auto& grp = groups[gIdx];
        ImVec4 chColor = themeAccentColor(grp.theme);
        ImGui::TextColored(chColor, "%s", grp.name.c_str());

        for (size_t k = 0; k < grp.indices.size(); ++k) {
            int idx = grp.indices[k];
            if (k % 3 != 0) ImGui::SameLine();

            const PuzzleLevelInfo& info = getPuzzleInfo(idx);
            bool active = (state.mode == GameMode::Puzzle && state.currentLevel == idx);
            bool done = (state.clearedTitles.count(info.title) > 0);

            if (active) {
                ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.28f, 0.22f, 0.06f, 0.96f));
                ImGui::PushStyleColor(ImGuiCol_Border, chColor);
            } else if (done) {
                ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.08f, 0.18f, 0.12f, 0.95f));
                ImGui::PushStyleColor(ImGuiCol_Border, ImVec4(0.32f, 0.80f, 0.48f, 0.85f));
            }

            char label[96];
            std::snprintf(label, sizeof(label), "%s%s##Lvl%d", done ? "[OK] " : "", info.title.c_str(), idx);
            if (ImGui::Button(label, ImVec2(btnW, btnH))) {
                state.loadPuzzleIndex = idx;
                state.showLevelSelect = false;
            }
            if (ImGui::IsItemHovered()) {
                ImGui::SetTooltip("%s", info.objective.c_str());
            }

            if (active || done) ImGui::PopStyleColor(2);
        }
        if (gIdx + 1 < groups.size()) ImGui::Spacing();
    }

    ImGui::End();
}

void HudOverlay::drawSettingsPopup(HudState& state) {
    if (!state.showSettings) return;

    const ImGuiIO& io = ImGui::GetIO();
    const ImVec4 goldCol = ImVec4(0.86f, 0.71f, 0.24f, 1.0f);

    ImGui::SetNextWindowPos(ImVec2(io.DisplaySize.x - 16.0f * uiScale_, 105.0f * uiScale_), ImGuiCond_FirstUseEver, ImVec2(1.0f, 0.0f));
    ImGui::SetNextWindowSize(ImVec2(335.0f * uiScale_, 0.0f), ImGuiCond_Always);
    ImGui::Begin("SETTINGS", &state.showSettings, ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoSavedSettings);

    ImGui::TextColored(goldCol, "TOOLBAR POSITION");
    constexpr const char* kDockLabels[] = { "Bottom", "Top", "Left", "Right" };
    float btnW = 73.0f * uiScale_;
    for (int i = 0; i < 4; ++i) {
        if (i > 0) ImGui::SameLine();
        bool active = (static_cast<int>(state.dock) == i);
        if (active) {
            ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.30f, 0.23f, 0.06f, 0.96f));
            ImGui::PushStyleColor(ImGuiCol_Border, goldCol);
        }
        if (ImGui::Button(kDockLabels[i], ImVec2(btnW, 0.0f))) {
            state.dock = static_cast<DockPosition>(i);
        }
        if (active) ImGui::PopStyleColor(2);
    }

    ImGui::Spacing();
    ImGui::TextColored(goldCol, "VISUAL THEME");
    constexpr const char* kThemeShort[] = { "Obsidian", "Jade Zen", "Caldera", "Biolume", "Citadel" };
    for (int i = 0; i < 5; ++i) {
        if (i != 0 && i != 3) ImGui::SameLine();
        bool active = (static_cast<int>(state.currentTheme) == i);
        ImVec4 accent = themeAccentColor(static_cast<ThemeId>(i));
        if (active) {
            ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.18f, 0.18f, 0.22f, 0.98f));
            ImGui::PushStyleColor(ImGuiCol_Border, accent);
        }
        if (ImGui::Button(kThemeShort[i], ImVec2(98.0f * uiScale_, 0.0f))) {
            state.requestedTheme = i;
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
            ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.30f, 0.23f, 0.06f, 0.96f));
            ImGui::PushStyleColor(ImGuiCol_Border, goldCol);
        }
        if (ImGui::Button(kSpeedLabels[i], ImVec2(btnW, 0.0f))) {
            state.timeScale = kSpeeds[i];
        }
        if (active) ImGui::PopStyleColor(2);
    }

    if (ImGui::Button("Step +1 Frame", ImVec2(-1.0f, 0.0f))) {
        state.paused = true;
        state.stepOnce = true;
    }

    ImGui::Spacing();
    ImGui::TextColored(goldCol, "LEVEL FILES (DEV)");
    if (smallFont_) ImGui::PushFont(smallFont_);
    ImGui::TextDisabled("Active: %s (%d levels)",
        state.usingExternalLevels ? "levels/ folder" : "Built-in", getPuzzleCount());
    if (smallFont_) ImGui::PopFont();

    if (ImGui::Button("Export Levels", ImVec2(150.0f * uiScale_, 0.0f))) {
        state.exportLevelsRequested = true;
    }
    if (ImGui::IsItemHovered()) ImGui::SetTooltip("Write editable .lvl files into levels/ folder");

    ImGui::SameLine();
    if (ImGui::Button("Reload (F5)", ImVec2(150.0f * uiScale_, 0.0f))) {
        state.reloadLevelsRequested = true;
    }
    if (ImGui::IsItemHovered()) ImGui::SetTooltip("Reload edited or new .lvl files live");

    if (!state.devStatusMsg.empty()) {
        ImGui::TextColored(ImVec4(0.45f, 0.92f, 0.62f, 1.0f), "%s", state.devStatusMsg.c_str());
    }

    ImGui::Spacing();
    ImGui::TextColored(goldCol, "DISPLAY & AUDIO");
    ImGui::Checkbox("Show Live Telemetry Graphs", &state.showTelemetry);
    ImGui::Checkbox("Sound Effects", &state.soundEnabled);
    if (smallFont_) ImGui::PushFont(smallFont_);
    ImGui::TextDisabled("[H] Hide HUD | [F5] Reload | [Ctrl+Z] Undo");
    if (smallFont_) ImGui::PopFont();

    ImGui::End();
}

void HudOverlay::drawHelpPopup(HudState& state) {
    if (!state.showHelp) return;

    const ImGuiIO& io = ImGui::GetIO();
    const ImVec4 goldCol = ImVec4(0.86f, 0.71f, 0.24f, 1.0f);
    const ImVec4 accentCol = themeAccentColor(state.currentTheme);

    ImGui::SetNextWindowPos(ImVec2(io.DisplaySize.x * 0.5f, io.DisplaySize.y * 0.45f), ImGuiCond_Appearing, ImVec2(0.5f, 0.5f));
    ImGui::SetNextWindowSize(ImVec2(510.0f * uiScale_, 0.0f), ImGuiCond_Always);
    ImGui::Begin("HINT & GUIDE", &state.showHelp, ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoSavedSettings);

    if (state.mode == GameMode::Puzzle) {
        const PuzzleLevelInfo& info = getPuzzleInfo(state.currentLevel);
        if (titleFont_) ImGui::PushFont(titleFont_);
        ImGui::TextColored(accentCol, "%s", info.title.c_str());
        if (titleFont_) ImGui::PopFont();
        ImGui::Separator();
        ImGui::TextWrapped("%s", info.hint.c_str());
        ImGui::Spacing();
    }

    ImGui::TextColored(goldCol, "RULES & REACTIONS");
    ImGui::Separator();
    ImGui::BulletText("Red Zones: You cannot paint or zap inside. Build from outside.");
    ImGui::BulletText("Dark Armor (gold bolts): Blocks acid, blasts, and lightning.");
    ImGui::BulletText("Silver Metal: Carries Zap electricity (even underwater).");
    ImGui::BulletText("Stone Bricks: Melts in Acid and breaks under Powder blasts.");
    ImGui::BulletText("Oil floats on Water. Water cools Lava into Stone and grows Vines.");
    ImGui::BulletText("Swirl: Hold near liquids or lava to fling them upward.");

    ImGui::Spacing();
    if (ImGui::Button("Got It!", ImVec2(-1.0f, 34.0f * uiScale_))) {
        state.showHelp = false;
    }
    ImGui::End();
}

void HudOverlay::drawTelemetryPopup(const HudState& state, const TelemetryData& telemetry) {
    if (!state.showTelemetry) return;

    const ImVec4 goldCol = ImVec4(0.86f, 0.71f, 0.24f, 1.0f);
    ImGui::SetNextWindowPos(ImVec2(14.0f * uiScale_, 120.0f * uiScale_), ImGuiCond_FirstUseEver);
    ImGui::SetNextWindowSize(ImVec2(280.0f * uiScale_, 0.0f), ImGuiCond_Always);
    ImGui::Begin("LIVE TELEMETRY", nullptr, ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoSavedSettings);

    ImGui::TextColored(goldCol, "Physics:");
    ImGui::SameLine(100.0f * uiScale_);
    ImGui::Text("%.1f Hz", telemetry.physicsHz);

    ImGui::TextColored(goldCol, "Display:");
    ImGui::SameLine(100.0f * uiScale_);
    ImGui::Text("%.1f FPS (%.1f ms)", telemetry.displayFps, telemetry.frameTimeMs);

    ImGui::TextColored(goldCol, "Particles:");
    ImGui::SameLine(100.0f * uiScale_);
    ImGui::Text("%d", telemetry.particleCount);

    ImGui::Separator();
    ImGui::PlotLines("##HzGraph", hzHistory_.data(), kHistorySize, historyOffset_,
                     "Physics Hz", 0.0f, 260.0f, ImVec2(-1.0f, 48.0f * uiScale_));
    ImGui::PushStyleColor(ImGuiCol_PlotLines, ImVec4(0.85f, 0.22f, 0.25f, 1.0f));
    ImGui::PlotLines("##ParticleGraph", particleHistory_.data(), kHistorySize, historyOffset_,
                     "Particles", 0.0f, peakParticles_, ImVec2(-1.0f, 48.0f * uiScale_));
    ImGui::PopStyleColor();
    ImGui::End();
}

void HudOverlay::drawVictoryBanner(HudState& state) {
    if (state.mode != GameMode::Puzzle || !state.coreTriggered) return;

    const ImGuiIO& io = ImGui::GetIO();
    const ImVec4 goldCol = ImVec4(0.96f, 0.81f, 0.30f, 1.0f);
    const int totalLevels = getPuzzleCount();
    const int cleared = countClearedLevels(state.clearedTitles);

    ImGui::SetNextWindowPos(ImVec2(io.DisplaySize.x * 0.5f, io.DisplaySize.y * 0.30f), ImGuiCond_Always, ImVec2(0.5f, 0.5f));
    ImGui::SetNextWindowSize(ImVec2(410.0f * uiScale_, 0.0f), ImGuiCond_Always);
    ImGui::PushStyleColor(ImGuiCol_Border, goldCol);
    ImGui::Begin("##VictoryModal", nullptr,
        ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoSavedSettings);

    if (titleFont_) ImGui::PushFont(titleFont_);
    ImGui::TextColored(goldCol, "VAULT CRACKED // CORE TRIGGERED");
    if (titleFont_) ImGui::PopFont();
    ImGui::Separator();

    const bool hasNext = (state.currentLevel + 1 < totalLevels);
    if (hasNext) {
        ImGui::Text("Progress Saved: %d / %d Vaults Cleared", cleared, totalLevels);
    } else {
        ImGui::TextWrapped("ALL %d VAULTS CLEARED! Progress saved.", totalLevels);
    }

    ImGui::Spacing();
    float btnH = 34.0f * uiScale_;
    if (hasNext) {
        ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.32f, 0.25f, 0.07f, 0.96f));
        if (ImGui::Button("Next Vault ->", ImVec2(148.0f * uiScale_, btnH))) {
            state.loadPuzzleIndex = state.currentLevel + 1;
        }
        ImGui::PopStyleColor();
        ImGui::SameLine();
        if (ImGui::Button("Replay", ImVec2(108.0f * uiScale_, btnH))) {
            state.resetLevelRequested = true;
        }
        ImGui::SameLine();
        if (ImGui::Button("Map", ImVec2(108.0f * uiScale_, btnH))) {
            state.showLevelSelect = true;
        }
    } else {
        if (ImGui::Button("Replay Finale", ImVec2(184.0f * uiScale_, btnH))) {
            state.resetLevelRequested = true;
        }
        ImGui::SameLine();
        if (ImGui::Button("Campaign Map", ImVec2(184.0f * uiScale_, btnH))) {
            state.showLevelSelect = true;
        }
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
        const ImVec4 accentCol = themeAccentColor(state.currentTheme);
        ImGui::SetNextWindowPos(ImVec2(14.0f * uiScale_, 12.0f * uiScale_), ImGuiCond_Always);
        ImGui::Begin("##HudHiddenPill", nullptr,
            ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_AlwaysAutoResize |
            ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoFocusOnAppearing);
        ImGui::TextColored(accentCol, "SAND-LAB");
        ImGui::SameLine();
        ImGui::TextDisabled("| %.0f Hz | [H] Show HUD", telemetry.physicsHz);
        ImGui::End();
    } else {
        drawTopHeader(state, telemetry);
        drawToolBar(state);
        drawLevelSelectPopup(state);
        drawSettingsPopup(state);
        drawHelpPopup(state);
        drawTelemetryPopup(state, telemetry);
        drawVictoryBanner(state);
    }

    ImGui::Render();
    ImGui_ImplDX11_RenderDrawData(ImGui::GetDrawData());
}
