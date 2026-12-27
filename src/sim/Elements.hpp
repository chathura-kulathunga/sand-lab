#pragma once

#include <cstdint>
#include "core/PixelBuffer.hpp"

enum class ThemeId : uint8_t {
    ObsidianVault = 0, // Sleek Noir & Gold
    JadeZen       = 1, // Calming Emerald Mist & Bamboo
    CrimsonCaldera= 2, // Volcanic Basalt & Warm Embers
    BiolumeTrench = 3, // Deep Midnight Ocean & Cyan Glow
    GoldenCitadel = 4  // Royal Starry Indigo & Gilded Stone
};

enum class Element : uint8_t {
    Empty     = 0,
    Sand      = 1,
    Water     = 2,
    Stone     = 3,
    Wood      = 4,
    Gunpowder = 5,
    Fire      = 6,
    Smoke     = 7,
    Acid      = 8,
    Metal     = 9,
    Lava      = 10,
    Spark     = 11,
    Charge    = 12,
    Oil       = 13,
    Vine      = 14,
    Core      = 15,
    WaterTap  = 16,
    LavaTap   = 17,
    Armor     = 18  // Acid-proof, blast-proof, non-conductive vault wall
};

enum class BrushTool : uint8_t {
    Sand      = 1,
    Water     = 2,
    Stone     = 3,
    Wood      = 4,
    Oil       = 5,
    Vines     = 6,
    Gunpowder = 7,
    Fire      = 8,
    Acid      = 9,
    Metal     = 10,
    Lava      = 11,
    Lightning = 12,
    Swirl     = 13,
    Tap       = 14,
    Eraser    = 15
};

constexpr int kBrushToolCount = 15;

inline const char* themeName(ThemeId t) {
    switch (t) {
        case ThemeId::ObsidianVault:  return "Obsidian Vault";
        case ThemeId::JadeZen:        return "Jade Zen Garden";
        case ThemeId::CrimsonCaldera: return "Crimson Caldera";
        case ThemeId::BiolumeTrench:  return "Biolume Trench";
        case ThemeId::GoldenCitadel:  return "Golden Citadel";
        default:                      return "Obsidian Vault";
    }
}

inline const char* toolLabel(BrushTool tool) {
    switch (tool) {
        case BrushTool::Sand:      return "Sand";
        case BrushTool::Water:     return "Water";
        case BrushTool::Stone:     return "Stone";
        case BrushTool::Wood:      return "Wood";
        case BrushTool::Oil:       return "Oil";
        case BrushTool::Vines:     return "Vines";
        case BrushTool::Gunpowder: return "Powder";
        case BrushTool::Fire:      return "Fire";
        case BrushTool::Acid:      return "Acid";
        case BrushTool::Metal:     return "Metal";
        case BrushTool::Lava:      return "Lava";
        case BrushTool::Lightning: return "Zap";
        case BrushTool::Swirl:     return "Swirl";
        case BrushTool::Tap:       return "Tap";
        case BrushTool::Eraser:    return "Erase";
        default:                   return "Tool";
    }
}

inline const char* toolTooltip(BrushTool tool) {
    switch (tool) {
        case BrushTool::Sand:      return "Sand [1]: Heavy falling grain that sinks through water & oil";
        case BrushTool::Water:     return "Water [2]: Levels flat, cools lava into solid stone, grows vines";
        case BrushTool::Stone:     return "Stone [3]: Solid brick wall (melts in acid, cracks in blasts)";
        case BrushTool::Wood:      return "Wood [4]: Solid timber planks that burn cleanly";
        case BrushTool::Oil:       return "Oil [5]: Light liquid that floats on water and carries fire";
        case BrushTool::Vines:     return "Vines [6]: Grows upward when watered; burns rapidly like a fuse";
        case BrushTool::Gunpowder: return "Powder [7]: Detonates on contact with fire, lava, or electricity";
        case BrushTool::Fire:      return "Fire [8]: Ignites wood, vines, oil, and powder";
        case BrushTool::Acid:      return "Acid [9]: Dissolves stone, wood, sand, and metal (NOT dark Armor)";
        case BrushTool::Metal:     return "Metal [0]: Conductive silver wire that carries lightning bolts";
        case BrushTool::Lava:      return "Lava: Molten rock that burns wood and freezes into stone in water";
        case BrushTool::Lightning: return "Zap: Fires electric bolts into silver Metal circuits";
        case BrushTool::Swirl:     return "Swirl: Gravity vortex that spins and flings nearby particles";
        case BrushTool::Tap:       return "Tap: Placeable faucet that continuously pours water";
        case BrushTool::Eraser:    return "Erase [E / RMB]: Removes painted pixels";
        default:                   return "";
    }
}

inline uint32_t toolPreviewColor(BrushTool tool) {
    switch (tool) {
        case BrushTool::Sand:      return PixelBuffer::packColor(228, 188, 78);
        case BrushTool::Water:     return PixelBuffer::packColor(45, 148, 248);
        case BrushTool::Stone:     return PixelBuffer::packColor(145, 152, 165);
        case BrushTool::Wood:      return PixelBuffer::packColor(156, 98, 52);
        case BrushTool::Oil:       return PixelBuffer::packColor(138, 90, 34);
        case BrushTool::Vines:     return PixelBuffer::packColor(68, 202, 82);
        case BrushTool::Gunpowder: return PixelBuffer::packColor(168, 158, 138);
        case BrushTool::Fire:      return PixelBuffer::packColor(255, 135, 35);
        case BrushTool::Acid:      return PixelBuffer::packColor(60, 255, 92);
        case BrushTool::Metal:     return PixelBuffer::packColor(186, 204, 224);
        case BrushTool::Lava:      return PixelBuffer::packColor(255, 82, 22);
        case BrushTool::Lightning: return PixelBuffer::packColor(130, 238, 255);
        case BrushTool::Swirl:     return PixelBuffer::packColor(85, 220, 255);
        case BrushTool::Tap:       return PixelBuffer::packColor(212, 175, 55);
        case BrushTool::Eraser:    return PixelBuffer::packColor(185, 45, 55);
        default:                   return PixelBuffer::packColor(212, 175, 55);
    }
}

inline Element toolToElement(BrushTool tool) {
    switch (tool) {
        case BrushTool::Sand:      return Element::Sand;
        case BrushTool::Water:     return Element::Water;
        case BrushTool::Stone:     return Element::Stone;
        case BrushTool::Wood:      return Element::Wood;
        case BrushTool::Oil:       return Element::Oil;
        case BrushTool::Vines:     return Element::Vine;
        case BrushTool::Gunpowder: return Element::Gunpowder;
        case BrushTool::Fire:      return Element::Fire;
        case BrushTool::Acid:      return Element::Acid;
        case BrushTool::Metal:     return Element::Metal;
        case BrushTool::Lava:      return Element::Lava;
        case BrushTool::Tap:       return Element::WaterTap;
        default:                   return Element::Empty;
    }
}

inline uint8_t clampColorByte(int v) {
    if (v < 0) return 0;
    if (v > 255) return 255;
    return static_cast<uint8_t>(v);
}

inline uint32_t coordHash(int x, int y) {
    uint32_t h = static_cast<uint32_t>(x * 374761393 + y * 668265263);
    h = (h ^ (h >> 13)) * 1274126177u;
    return h ^ (h >> 16);
}

// Rich atmospheric sky gradient + subtle ambient specks per theme
inline uint32_t makeThemeSkyColor(ThemeId theme, int x, int y, int height) {
    float t = (height > 1) ? static_cast<float>(y) / static_cast<float>(height - 1) : 0.0f;
    int r0 = 4, g0 = 5, b0 = 8, r1 = 10, g1 = 12, b1 = 18;

    switch (theme) {
        case ThemeId::ObsidianVault:
            r0 = 4;  g0 = 5;  b0 = 9;   r1 = 14; g1 = 15; b1 = 22; break;
        case ThemeId::JadeZen:
            r0 = 6;  g0 = 20; b0 = 18;  r1 = 14; g1 = 42; b1 = 34; break;
        case ThemeId::CrimsonCaldera:
            r0 = 16; g0 = 6;  b0 = 7;   r1 = 42; g1 = 15; b1 = 10; break;
        case ThemeId::BiolumeTrench:
            r0 = 4;  g0 = 11; b0 = 26;  r1 = 9;  g1 = 28; b1 = 52; break;
        case ThemeId::GoldenCitadel:
            r0 = 12; g0 = 9;  b0 = 24;  r1 = 28; g1 = 21; b1 = 42; break;
    }

    int r = static_cast<int>(r0 + (r1 - r0) * t);
    int g = static_cast<int>(g0 + (g1 - g0) * t);
    int b = static_cast<int>(b0 + (b1 - b0) * t);

    // Subtle atmospheric stars / fireflies / embers / ocean motes
    uint32_t h = coordHash(x, y);
    if ((h % 1400u) == 0u) {
        switch (theme) {
            case ThemeId::JadeZen:        return PixelBuffer::packColor(115, 225, 165);
            case ThemeId::CrimsonCaldera: return PixelBuffer::packColor(225, 105, 45);
            case ThemeId::BiolumeTrench:  return PixelBuffer::packColor(70, 215, 245);
            case ThemeId::GoldenCitadel:  return PixelBuffer::packColor(235, 198, 95);
            default:                      return PixelBuffer::packColor(95, 98, 118);
        }
    }

    int dither = static_cast<int>(h % 3u) - 1;
    return PixelBuffer::packColor(
        clampColorByte(r + dither),
        clampColorByte(g + dither),
        clampColorByte(b + dither)
    );
}

// Recessed architectural interior wall matched to each chapter's biome
inline uint32_t makeBunkerWallColor(ThemeId theme, int x, int y) {
    int px = x % 24;
    int py = y % 24;
    int panelTone = static_cast<int>(coordHash(x / 24, y / 24) % 9) - 4;
    int grain = static_cast<int>(coordHash(x, y) % 5) - 2;

    int br = 24, bg = 27, bb = 34;
    switch (theme) {
        case ThemeId::JadeZen:        br = 18; bg = 36; bb = 30; break;
        case ThemeId::CrimsonCaldera: br = 36; bg = 20; bb = 18; break;
        case ThemeId::BiolumeTrench:  br = 14; bg = 28; bb = 44; break;
        case ThemeId::GoldenCitadel:  br = 30; bg = 26; bb = 42; break;
        default:                      br = 24; bg = 27; bb = 34; break;
    }

    if (px == 0 || py == 0) {
        return PixelBuffer::packColor(clampColorByte(br - 11), clampColorByte(bg - 11), clampColorByte(bb - 11));
    }
    if (px == 1 || py == 1) {
        return PixelBuffer::packColor(clampColorByte(br + 10 + panelTone), clampColorByte(bg + 10 + panelTone), clampColorByte(bb + 12 + panelTone));
    }
    bool rivet = ((px == 4 || px == 20) && (py == 4 || py == 20));
    if (rivet) {
        return PixelBuffer::packColor(clampColorByte(br + 20), clampColorByte(bg + 20), clampColorByte(bb + 22));
    }
    return PixelBuffer::packColor(
        clampColorByte(br + panelTone + grain),
        clampColorByte(bg + panelTone + grain),
        clampColorByte(bb + panelTone + grain)
    );
}

inline uint32_t makeTexturedColor(Element e, int x, int y, uint32_t seed, ThemeId theme = ThemeId::ObsidianVault) {
    int jitter = static_cast<int>(seed % 23) - 11;

    switch (e) {
        case Element::Armor: {
            // Heavy chamfered obsidian-titanium armor (clearly distinct from silver Metal & brick Stone)
            int px = x % 16;
            int py = y % 16;
            int tone = static_cast<int>(coordHash(x / 16, y / 16) % 9) - 4;
            int ar = 46, ag = 49, ab = 58;
            if (theme == ThemeId::JadeZen)        { ar = 34; ag = 54; ab = 48; }
            else if (theme == ThemeId::CrimsonCaldera) { ar = 54; ag = 38; ab = 38; }
            else if (theme == ThemeId::BiolumeTrench)  { ar = 32; ag = 46; ab = 64; }
            else if (theme == ThemeId::GoldenCitadel)  { ar = 50; ag = 44; ab = 62; }

            if (px == 0 || py == 0 || px == 15 || py == 15) {
                return PixelBuffer::packColor(clampColorByte(ar - 24), clampColorByte(ag - 24), clampColorByte(ab - 24));
            }
            // Gold corner bolts mark indestructible armor
            bool bolt = ((px == 3 || px == 12) && (py == 3 || py == 12));
            if (bolt) {
                return PixelBuffer::packColor(196, 162, 62);
            }
            if (px == 1 || py == 1) {
                return PixelBuffer::packColor(clampColorByte(ar + 20 + tone), clampColorByte(ag + 20 + tone), clampColorByte(ab + 22 + tone));
            }
            // Subtle diagonal armor rib
            if (((px + py) & 7) == 0) {
                return PixelBuffer::packColor(clampColorByte(ar - 8 + tone), clampColorByte(ag - 8 + tone), clampColorByte(ab - 8 + tone));
            }
            return PixelBuffer::packColor(clampColorByte(ar + tone), clampColorByte(ag + tone), clampColorByte(ab + tone));
        }

        case Element::Stone: {
            // Staggered masonry bricks (16x8 px) tinted gently by biome
            int row = y / 8;
            int offsetX = x + ((row & 1) ? 8 : 0);
            int col = offsetX / 16;
            int bx = offsetX % 16;
            int by = y % 8;

            int brickTone = static_cast<int>(coordHash(col, row) % 21) - 10;
            int micro = static_cast<int>(coordHash(x, y) % 9) - 4;

            int sr = 118, sg = 122, sb = 132;
            if (theme == ThemeId::JadeZen)        { sr = 98;  sg = 126; sb = 114; }
            else if (theme == ThemeId::CrimsonCaldera) { sr = 126; sg = 104; sb = 100; }
            else if (theme == ThemeId::BiolumeTrench)  { sr = 96;  sg = 118; sb = 138; }
            else if (theme == ThemeId::GoldenCitadel)  { sr = 134; sg = 126; sb = 114; }

            if (by == 0 || bx == 0) {
                return PixelBuffer::packColor(clampColorByte(sr - 66 + micro), clampColorByte(sg - 66 + micro), clampColorByte(sb - 66 + micro));
            }
            if (by == 1 || bx == 1) {
                return PixelBuffer::packColor(clampColorByte(sr + 28 + brickTone + micro), clampColorByte(sg + 28 + brickTone + micro), clampColorByte(sb + 28 + brickTone + micro));
            }
            if (by == 7 || bx == 15) {
                return PixelBuffer::packColor(clampColorByte(sr - 28 + brickTone + micro), clampColorByte(sg - 28 + brickTone + micro), clampColorByte(sb - 28 + brickTone + micro));
            }
            return PixelBuffer::packColor(clampColorByte(sr + brickTone + micro), clampColorByte(sg + brickTone + micro), clampColorByte(sb + brickTone + micro));
        }

        case Element::Wood: {
            int row = y / 6;
            int offsetX = x + ((row & 1) ? 14 : 0);
            int col = offsetX / 28;
            int wx = offsetX % 28;
            int wy = y % 6;

            int plankTone = static_cast<int>(coordHash(col, row) % 19) - 9;
            int grain = static_cast<int>(coordHash(x / 3, y) % 13) - 6;

            if (wy == 0 || wx == 0) return PixelBuffer::packColor(66, 38, 20);
            if (wy == 1) {
                return PixelBuffer::packColor(
                    clampColorByte(170 + plankTone),
                    clampColorByte(110 + plankTone / 2),
                    clampColorByte(58 + plankTone / 3)
                );
            }
            return PixelBuffer::packColor(
                clampColorByte(140 + plankTone + grain),
                clampColorByte(86 + plankTone / 2 + grain / 2),
                clampColorByte(45 + plankTone / 3 + grain / 3)
            );
        }

        case Element::Metal: {
            // Bright conductive silver-cyan steel plates (visually unmistakable from dark Armor)
            int px = x % 12;
            int py = y % 12;
            int plateTone = static_cast<int>(coordHash(x / 12, y / 12) % 13) - 6;
            int brush = static_cast<int>(coordHash(x / 2, y) % 7) - 3;

            if (px == 0 || py == 0) return PixelBuffer::packColor(94, 114, 134);
            if (px == 1 || py == 1) {
                return PixelBuffer::packColor(
                    clampColorByte(216 + plateTone),
                    clampColorByte(230 + plateTone),
                    clampColorByte(246 + plateTone)
                );
            }
            if ((px == 3 || px == 8) && (py == 3 || py == 8)) {
                return PixelBuffer::packColor(240, 248, 255);
            }
            return PixelBuffer::packColor(
                clampColorByte(172 + plateTone + brush),
                clampColorByte(192 + plateTone + brush),
                clampColorByte(212 + plateTone + brush)
            );
        }

        case Element::Sand:
            return PixelBuffer::packColor(clampColorByte(230 + jitter), clampColorByte(186 + jitter), clampColorByte(76 + jitter / 2));
        case Element::Water:
            return PixelBuffer::packColor(clampColorByte(36 + jitter / 2), clampColorByte(148 + jitter), clampColorByte(248 + jitter / 2));
        case Element::Gunpowder:
            return PixelBuffer::packColor(clampColorByte(86 + jitter), clampColorByte(82 + jitter), clampColorByte(76 + jitter));
        case Element::Fire:
            return PixelBuffer::packColor(255, clampColorByte(168 + jitter * 3), 35);
        case Element::Smoke: {
            uint8_t shade = clampColorByte(72 + jitter);
            return PixelBuffer::packColor(shade, shade, clampColorByte(shade + 6));
        }
        case Element::Acid:
            return PixelBuffer::packColor(clampColorByte(52 + jitter / 2), clampColorByte(246 + jitter / 2), clampColorByte(78 + jitter));
        case Element::Lava:
            return PixelBuffer::packColor(255, clampColorByte(80 + (seed % 58)), clampColorByte(14 + (seed % 22)));
        case Element::Spark:
            return PixelBuffer::packColor(255, 228, 118);
        case Element::Charge:
            return PixelBuffer::packColor(145, 246, 255);
        case Element::Oil:
            return PixelBuffer::packColor(clampColorByte(86 + jitter / 2), clampColorByte(52 + jitter / 2), clampColorByte(24 + jitter / 3));
        case Element::Vine:
            return PixelBuffer::packColor(clampColorByte(44 + jitter), clampColorByte(182 + jitter), clampColorByte(64 + jitter / 2));
        case Element::Core:
            return PixelBuffer::packColor(255, 212, 74);
        case Element::WaterTap:
            return PixelBuffer::packColor(218, 182, 58);
        case Element::LavaTap:
            return PixelBuffer::packColor(214, 78, 26);
        default:
            return PixelBuffer::packColor(4, 5, 8);
    }
}

inline uint32_t makeParticleColor(Element e, uint32_t seed) {
    return makeTexturedColor(e, 0, 0, seed, ThemeId::ObsidianVault);
}
