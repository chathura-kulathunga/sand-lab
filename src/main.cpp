#include "core/PixelBuffer.hpp"
#include "sim/Elements.hpp"
#include "sim/World.hpp"
#include "platform_win/Dx11Window.hpp"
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

    Element selected = Element::Sand;
    int brushRadius = 8;
    bool paused = false;
    int prevMouseX = -1;
    int prevMouseY = -1;

    LARGE_INTEGER freq{}, lastTime{}, statsTimer{};
    QueryPerformanceFrequency(&freq);
    QueryPerformanceCounter(&lastTime);
    statsTimer = lastTime;

    double accumulator = 0.0;
    int simSteps = 0;
    int renderFrames = 0;

    while (window.processMessages()) {
        LARGE_INTEGER now{};
        QueryPerformanceCounter(&now);
        double frameDt = static_cast<double>(now.QuadPart - lastTime.QuadPart) / freq.QuadPart;
        lastTime = now;

        if (frameDt > 0.025) frameDt = 0.025;
        accumulator += frameDt;

        InputState in = window.consumeInput();

        if (in.selectedSlot == 1) selected = Element::Sand;
        if (in.selectedSlot == 2) selected = Element::Water;
        if (in.selectedSlot == 3) selected = Element::Stone;
        if (in.selectedSlot == 4) selected = Element::Wood;
        if (in.selectedSlot == 5) selected = Element::Empty;

        if (in.wheelDelta != 0) {
            brushRadius = std::clamp(brushRadius + (in.wheelDelta > 0 ? 2 : -2), 1, 45);
        }
        if (in.clearPressed) world.clear();
        if (in.pausePressed) paused = !paused;

        if (in.leftDown || in.rightDown) {
            Element activeBrush = in.rightDown ? Element::Empty : selected;
            if (prevMouseX >= 0) {
                world.paintLine(prevMouseX, prevMouseY, in.mouseX, in.mouseY, brushRadius, activeBrush);
            } else {
                world.paintCircle(in.mouseX, in.mouseY, brushRadius, activeBrush);
            }
            prevMouseX = in.mouseX;
            prevMouseY = in.mouseY;
        } else {
            prevMouseX = -1;
            prevMouseY = -1;
        }

        int safetyCap = 0;
        while (accumulator >= kSimStep && safetyCap < 2) {
            if (!paused) {
                world.step();
            }
            accumulator -= kSimStep;
            ++simSteps;
            ++safetyCap;
        }

        world.render(buffer);
        drawBrushRing(buffer, in.mouseX, in.mouseY, brushRadius, elementPreviewColor(in.rightDown ? Element::Empty : selected));
        window.render(buffer);
        ++renderFrames;

        double statsElapsed = static_cast<double>(now.QuadPart - statsTimer.QuadPart) / freq.QuadPart;
        if (statsElapsed >= 0.35) {
            double simHz = simSteps / statsElapsed;
            double fps = renderFrames / statsElapsed;
            wchar_t title[240];
            std::swprintf(
                title, 240,
                L"Sand-Lab (%ls) // Physics: %.1f Hz  |  Display: %.1f FPS  |  Particles: %d  |  [%hs] Size: %d%ls",
                kBuildMode,
                simHz,
                fps,
                world.particleCount(),
                elementName(selected),
                brushRadius,
                paused ? L" (PAUSED)" : L""
            );
            window.setTitle(title);
            simSteps = 0;
            renderFrames = 0;
            statsTimer = now;
        }
    }

    timeEndPeriod(1);
    return 0;
}
