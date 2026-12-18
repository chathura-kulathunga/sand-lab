#include "core/PixelBuffer.hpp"
#include "sim/Elements.hpp"
#include "sim/World.hpp"
#include "platform_win/Dx11Window.hpp"
#include "ui/HudOverlay.hpp"
#include <mmsystem.h>
#include <algorithm>
#include <cmath>
#include <cstdio>

static void drawBrushRing(PixelBuffer& buffer, int cx, int cy, int radius, uint32_t color) {
    constexpr int kSegments = 48;
    for (int i = 0; i < kSegments; ++i) {
        double angle = (6.28318530718 * i) / kSegments;
        int x = cx + static_cast<int>(std::lround(std::cos(angle) * radius));
        int y = cy + static_cast<int>(std::lround(std::sin(angle) * radius));
        buffer.setPixel(x, y, color);
    }
}

int WINAPI wWinMain(HINSTANCE, HINSTANCE, PWSTR, int) {
    constexpr int kSimWidth = 800;
    constexpr int kSimHeight = 450;
    constexpr double kSimStep = 1.0 / 120.0;

#ifdef NDEBUG
    constexpr const wchar_t* kBuildMode = L"Release";
#else
    constexpr const wchar_t* kBuildMode = L"Debug";
#endif

    timeBeginPeriod(1);

    PixelBuffer buffer(kSimWidth, kSimHeight);
    World world(kSimWidth, kSimHeight);
    Dx11Window window(1280, 720, kSimWidth, kSimHeight, L"Sand-Lab");
    if (!window.isValid()) {
        timeEndPeriod(1);
        return 1;
    }

    // Constructed after window so it destroys cleanly before DX11 shuts down
    HudOverlay hud(window.hwnd(), window.device(), window.context());
    HudState hudState{};
    TelemetryData telemetry{};
    telemetry.gridWidth = kSimWidth;
    telemetry.gridHeight = kSimHeight;
    telemetry.maxParticles = kSimWidth * kSimHeight;

    int prevMouseX = -1;
    int prevMouseY = -1;

    LARGE_INTEGER freq{}, lastTime{}, statsTimer{}, graphTimer{};
    QueryPerformanceFrequency(&freq);
    QueryPerformanceCounter(&lastTime);
    statsTimer = lastTime;
    graphTimer = lastTime;

    double accumulator = 0.0;
    int simSteps = 0;
    int renderFrames = 0;

    while (window.processMessages()) {
        LARGE_INTEGER now{};
        QueryPerformanceCounter(&now);
        double frameDt = static_cast<double>(now.QuadPart - lastTime.QuadPart) / freq.QuadPart;
        lastTime = now;

        if (frameDt > 0.035) frameDt = 0.035;

        InputState in = window.consumeInput();

        if (in.selectedSlot >= 1 && in.selectedSlot <= 11) {
            hudState.selectedTool = static_cast<BrushTool>(in.selectedSlot);
        }
        if (in.wheelDelta != 0) {
            hudState.brushRadius = std::clamp(hudState.brushRadius + (in.wheelDelta > 0 ? 2 : -2), 1, 45);
        }
        if (in.clearPressed) hudState.clearRequested = true;
        if (in.pausePressed) hudState.paused = !hudState.paused;
        if (in.toggleHudPressed) hudState.visible = !hudState.visible;

        if (hudState.clearRequested) {
            world.clear();
            hudState.clearRequested = false;
        }

        // Only paint when the cursor is over the simulation canvas, not the HUD
        if (!hud.wantsMouse() && (in.leftDown || in.rightDown)) {
            BrushTool activeTool = in.rightDown ? BrushTool::Eraser : hudState.selectedTool;

            if (activeTool == BrushTool::Lightning) {
                world.castLightning(in.mouseX, in.mouseY);
            } else {
                Element elem = toolToElement(activeTool);
                if (prevMouseX >= 0) {
                    world.paintLine(prevMouseX, prevMouseY, in.mouseX, in.mouseY, hudState.brushRadius, elem);
                } else {
                    world.paintCircle(in.mouseX, in.mouseY, hudState.brushRadius, elem);
                }
            }
            prevMouseX = in.mouseX;
            prevMouseY = in.mouseY;
        } else {
            prevMouseX = -1;
            prevMouseY = -1;
        }

        if (hudState.paused) {
            accumulator = 0.0;
            if (hudState.stepOnce) {
                world.step();
                ++simSteps;
                hudState.stepOnce = false;
            }
        } else {
            accumulator += frameDt * static_cast<double>(hudState.timeScale);
            int safetyCap = 0;
            while (accumulator >= kSimStep && safetyCap < 4) {
                world.step();
                accumulator -= kSimStep;
                ++simSteps;
                ++safetyCap;
            }
        }

        world.render(buffer);
        if (!hud.wantsMouse()) {
            BrushTool cursorTool = in.rightDown ? BrushTool::Eraser : hudState.selectedTool;
            drawBrushRing(buffer, in.mouseX, in.mouseY, hudState.brushRadius, toolPreviewColor(cursorTool));
        }

        window.drawBuffer(buffer);
        hud.render(hudState, telemetry);
        window.present();
        ++renderFrames;

        double statsElapsed = static_cast<double>(now.QuadPart - statsTimer.QuadPart) / freq.QuadPart;
        if (statsElapsed >= 0.25) {
            telemetry.physicsHz = static_cast<float>(simSteps / statsElapsed);
            telemetry.displayFps = static_cast<float>(renderFrames / statsElapsed);
            telemetry.frameTimeMs = (telemetry.displayFps > 0.0f) ? (1000.0f / telemetry.displayFps) : 0.0f;
            telemetry.particleCount = world.particleCount();

            wchar_t title[220];
            std::swprintf(
                title, 220,
                L"Sand-Lab (%ls) // %.1f Hz | %.1f FPS | Particles: %d%ls",
                kBuildMode,
                telemetry.physicsHz,
                telemetry.displayFps,
                telemetry.particleCount,
                hudState.paused ? L" (PAUSED)" : L""
            );
            window.setTitle(title);

            simSteps = 0;
            renderFrames = 0;
            statsTimer = now;
        }

        double graphElapsed = static_cast<double>(now.QuadPart - graphTimer.QuadPart) / freq.QuadPart;
        if (graphElapsed >= 0.10) {
            hud.pushSample(telemetry.physicsHz, world.particleCount());
            graphTimer = now;
        }
    }

    timeEndPeriod(1);
    return 0;
}
