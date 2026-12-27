#pragma once

#include <cstdint>
#include <cmath>
#include "core/PixelBuffer.hpp"

enum class ThemeId : uint8_t {
    ZenGarden        = 0,
    ObsidianVault    = 1,
    CrimsonCaldera   = 2,
    EmeraldBioLab    = 3,
    StarlightCitadel = 4
};

constexpr int kThemeCount = 5;

struct RGB {
    uint8_t r;
    uint8_t g;
    uint8_t b;
};

struct ThemePalette {
    const char* name;
    const char* subtitle;
    RGB skyTop;
    RGB skyMid;
    RGB skyBottom;
    RGB hillFar;
    RGB hillNear;
    RGB stoneBase;
    RGB armorBase;
    RGB woodBase;
    RGB bunkerWall;
    RGB ambientParticle;
};

inline const ThemePalette& getThemePalette(ThemeId id) {
    static constexpr ThemePalette kPalettes[kThemeCount] = {
        // 0: Zen Garden — calming twilight teal, mossy warm sandstone, golden fireflies
        {
            "Zen Garden",
            "Chapter I // Tranquil Physics",
            { 10, 28, 38 },
            { 20, 52, 60 },
            { 38, 72, 68 },
            { 16, 40, 46 },
            { 12, 30, 34 },
            { 132, 134, 118 },
            { 64, 78, 84 },
            { 148, 96, 52 },
            { 22, 36, 40 },
            { 255, 224, 115 }
        },
        // 1: Obsidian Vaults — sleek dark slate, brushed steel & gold dust
        {
            "Obsidian Vaults",
            "Chapter II // High-Voltage Heists",
            { 6, 7, 11 },
            { 12, 14, 21 },
            { 22, 20, 17 },
            { 15, 17, 24 },
            { 10, 11, 16 },
            { 118, 124, 136 },
            { 72, 78, 92 },
            { 136, 84, 44 },
            { 24, 27, 34 },
            { 228, 188, 72 }
        },
        // 2: Crimson Caldera — deep volcanic twilight, basalt stone & rising embers
        {
            "Crimson Caldera",
            "Chapter III // Thermal Engineering",
            { 18, 7, 12 },
            { 42, 13, 18 },
            { 74, 24, 18 },
            { 32, 12, 15 },
            { 22, 9, 11 },
            { 96, 88, 92 },
            { 66, 56, 62 },
            { 128, 72, 38 },
            { 34, 18, 22 },
            { 255, 130, 48 }
        },
        // 3: Emerald Bio-Lab — cool midnight emerald, glass columns & rising bubbles
        {
            "Emerald Bio-Lab",
            "Chapter IV // Chemical Precision",
            { 5, 20, 22 },
            { 10, 38, 36 },
            { 16, 56, 48 },
            { 8, 30, 30 },
            { 6, 22, 24 },
            { 108, 128, 126 },
            { 56, 78, 80 },
            { 122, 86, 48 },
            { 14, 34, 34 },
            { 115, 255, 170 }
        },
        // 4: Starlight Citadel — calming cosmic indigo-violet, twinkling stars & gilded stone
        {
            "Starlight Citadel",
            "Chapter V // Grand Mastermind",
            { 8, 9, 28 },
            { 18, 17, 54 },
            { 38, 28, 76 },
            { 22, 18, 52 },
            { 15, 13, 38 },
            { 138, 130, 154 },
            { 76, 68, 98 },
            { 144, 90, 56 },
            { 24, 20, 44 },
            { 230, 220, 255 }
        }
    };

    int idx = static_cast<int>(id);
    if (idx < 0 || idx >= kThemeCount) idx = 0;
    return kPalettes[idx];
}

inline uint8_t lerpU8(uint8_t a, uint8_t b, float t) {
    float v = static_cast<float>(a) + (static_cast<float>(b) - static_cast<float>(a)) * t;
    if (v < 0.0f) return 0;
    if (v > 255.0f) return 255;
    return static_cast<uint8_t>(v);
}

inline uint32_t sampleScenicSky(ThemeId theme, int x, int y, int width, int height) {
    const ThemePalette& p = getThemePalette(theme);
    float v = static_cast<float>(y) / static_cast<float>(height > 1 ? height - 1 : 1);

    RGB c{};
    if (v < 0.55f) {
        float t = v / 0.55f;
        c.r = lerpU8(p.skyTop.r, p.skyMid.r, t);
        c.g = lerpU8(p.skyTop.g, p.skyMid.g, t);
        c.b = lerpU8(p.skyTop.b, p.skyMid.b, t);
    } else {
        float t = (v - 0.55f) / 0.45f;
        c.r = lerpU8(p.skyMid.r, p.skyBottom.r, t);
        c.g = lerpU8(p.skyMid.g, p.skyBottom.g, t);
        c.b = lerpU8(p.skyMid.b, p.skyBottom.b, t);
    }

    float fx = static_cast<float>(x);

    // Subtle biome-specific architectural / landscape silhouettes in background
    if (theme == ThemeId::ZenGarden) {
        // Soft misty mountain waves + faint moon glow in upper-right
        float farH = height * 0.64f + std::sin(fx * 0.0085f) * 34.0f + std::cos(fx * 0.021f) * 14.0f;
        float nearH = height * 0.77f + std::sin(fx * 0.013f + 2.1f) * 24.0f;
        float dx = fx - width * 0.80f;
        float dy = static_cast<float>(y) - height * 0.22f;
        float moonD = std::sqrt(dx * dx + dy * dy);
        if (moonD < 26.0f) {
            c.r = lerpU8(c.r, 235, 0.35f);
            c.g = lerpU8(c.g, 240, 0.35f);
            c.b = lerpU8(c.b, 215, 0.35f);
        } else if (moonD < 80.0f) {
            float glow = (1.0f - (moonD - 26.0f) / 54.0f) * 0.16f;
            c.r = lerpU8(c.r, 220, glow);
            c.g = lerpU8(c.g, 235, glow);
            c.b = lerpU8(c.b, 210, glow);
        }
        if (y > static_cast<int>(farH))  c = p.hillFar;
        if (y > static_cast<int>(nearH)) c = p.hillNear;
    } else if (theme == ThemeId::ObsidianVault) {
        // Subtle blueprint grid lines
        if ((x % 48) == 0 || (y % 48) == 0) {
            c.r = lerpU8(c.r, 212, 0.06f);
            c.g = lerpU8(c.g, 175, 0.06f);
            c.b = lerpU8(c.b, 55,  0.04f);
        }
    } else if (theme == ThemeId::CrimsonCaldera) {
        float ridge = height * 0.66f + std::sin(fx * 0.011f) * 38.0f + std::abs(std::sin(fx * 0.031f)) * 22.0f;
        float nearR = height * 0.80f + std::cos(fx * 0.017f) * 20.0f;
        if (y > static_cast<int>(ridge)) c = p.hillFar;
        if (y > static_cast<int>(nearR)) c = p.hillNear;
    } else if (theme == ThemeId::EmeraldBioLab) {
        // Subtle vertical laboratory glass tubes
        int modX = x % 96;
        if (modX >= 40 && modX <= 56) {
            c.r = lerpU8(c.r, 40, 0.10f);
            c.g = lerpU8(c.g, 130, 0.12f);
            c.b = lerpU8(c.b, 110, 0.10f);
            if (modX == 40 || modX == 56) {
                c.g = lerpU8(c.g, 180, 0.18f);
            }
        }
        if ((y % 40) == 0 && (x % 96) >= 42 && (x % 96) <= 48) {
            c.g = lerpU8(c.g, 200, 0.22f);
        }
    } else if (theme == ThemeId::StarlightCitadel) {
        // Soft aurora ribbon + distant citadel silhouettes
        float auroraY = height * 0.26f + std::sin(fx * 0.009f) * 28.0f;
        float distA = std::abs(static_cast<float>(y) - auroraY);
        if (distA < 42.0f) {
            float glow = (1.0f - distA / 42.0f) * 0.22f;
            c.r = lerpU8(c.r, 110, glow);
            c.g = lerpU8(c.g, 90,  glow);
            c.b = lerpU8(c.b, 235, glow);
        }
        int towerCol = x / 64;
        int towerH = height - 48 - ((towerCol * 37) % 52);
        if (y > towerH && (x % 64) > 10 && (x % 64) < 54) {
            c = p.hillFar;
        }
    }

    return PixelBuffer::packColor(c.r, c.g, c.b);
}
