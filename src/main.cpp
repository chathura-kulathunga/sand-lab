#include "core/PixelBuffer.hpp"
#include "platform_win/Dx11Window.hpp"
#include <cmath>
#include <cstdio>

int WINAPI wWinMain(HINSTANCE, HINSTANCE, PWSTR, int) {
    constexpr int kSimWidth = 800;
    constexpr int kSimHeight = 450;
    constexpr double kTargetFps = 120.0;
    constexpr double kFrameDuration = 1.0 / kTargetFps;

    PixelBuffer buffer(kSimWidth, kSimHeight);
    Dx11Window window(1280, 720, kSimWidth, kSimHeight, L"Sand-Lab // 120 FPS Engine");
    if (!window.isValid()) return 1;

    const uint32_t colObsidian = PixelBuffer::packColor(3, 3, 3);
    const uint32_t colGold     = PixelBuffer::packColor(212, 175, 55);
    const uint32_t colRoseGem  = PixelBuffer::packColor(139, 0, 0);

    LARGE_INTEGER freq{}, lastTime{}, fpsTimer{};
    QueryPerformanceFrequency(&freq);
    QueryPerformanceCounter(&lastTime);
    fpsTimer = lastTime;

    int frameCount = 0;
    double elapsed = 0.0;

    while (window.processMessages()) {
        LARGE_INTEGER now{};
        QueryPerformanceCounter(&now);
        double dt = static_cast<double>(now.QuadPart - lastTime.QuadPart) / freq.QuadPart;

        if (dt < kFrameDuration) {
            if (kFrameDuration - dt > 0.002) {
                Sleep(1);
            }
            continue;
        }

        lastTime = now;
        elapsed += dt;

        // Clear to obsidian and draw a test gold & rose-gem signal wave
        buffer.clear(colObsidian);
        for (int x = 0; x < kSimWidth; ++x) {
            buffer.setPixel(x, 0, colGold);
            buffer.setPixel(x, kSimHeight - 1, colGold);

            int y1 = static_cast<int>(kSimHeight * 0.5 + std::sin(x * 0.025 + elapsed * 6.0) * 70.0);
            int y2 = static_cast<int>(kSimHeight * 0.5 + std::cos(x * 0.025 - elapsed * 4.5) * 70.0);
            buffer.setPixel(x, y1, colGold);
            buffer.setPixel(x, y1 + 1, colGold);
            buffer.setPixel(x, y2, colRoseGem);
            buffer.setPixel(x, y2 + 1, colRoseGem);
        }

        window.render(buffer);

        ++frameCount;
        double fpsElapsed = static_cast<double>(now.QuadPart - fpsTimer.QuadPart) / freq.QuadPart;
        if (fpsElapsed >= 0.5) {
            double fps = frameCount / fpsElapsed;
            wchar_t title[128];
            std::swprintf(title, 128, L"Sand-Lab // %.1f FPS  |  Grid: %dx%d", fps, kSimWidth, kSimHeight);
            window.setTitle(title);
            frameCount = 0;
            fpsTimer = now;
        }
    }

    return 0;
}
