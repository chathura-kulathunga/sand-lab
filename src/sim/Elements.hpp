#pragma once

#include <cstdint>
#include "core/PixelBuffer.hpp"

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
    LavaTap   = 17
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
        case BrushTool::Sand:      return "Sand [1]: Heavy falling grain that sinks in liquids";
        case BrushTool::Water:     return "Water [2]: Flows flat, cools lava into stone, grows vines";
        case BrushTool::Stone:     return "Stone [3]: Solid wall (melts in acid, breaks in blasts)";
        case BrushTool::Wood:      return "Wood [4]: Solid timber that catches fire easily";
        case BrushTool::Oil:       return "Oil [5]: Floats on water and burns fast across surfaces";
        case BrushTool::Vines:     return "Vines [6]: Grows organically when watered, burns fast";
        case BrushTool::Gunpowder: return "Powder [7]: Explodes on contact with fire, lava, or zap";
        case BrushTool::Fire:      return "Fire [8]: Ignites wood, oil, vines, and powder";
        case BrushTool::Acid:      return "Acid [9]: Dissolves stone, metal, wood, and sand";
        case BrushTool::Metal:     return "Metal [0]: Blast-proof wire that conducts electricity";
        case BrushTool::Lava:      return "Lava: Molten rock that burns wood and turns to stone in water";
        case BrushTool::Lightning: return "Zap: Fires electric bolts that travel through metal wires";
        case BrushTool::Swirl:     return "Swirl: Gravity vortex that spins and flings nearby particles";
        case BrushTool::Tap:       return "Tap: Placeable faucet that continuously pours water";
        case BrushTool::Eraser:    return "Erase [E / RMB]: Removes painted pixels";
        default:                   return "";
    }
}

inline uint32_t toolPreviewColor(BrushTool tool) {
    switch (tool) {
        case BrushTool::Sand:      return PixelBuffer::packColor(228, 188, 78);
        case BrushTool::Water:     return PixelBuffer::packColor(45, 145, 245);
        case BrushTool::Stone:     return PixelBuffer::packColor(135, 140, 150);
        case BrushTool::Wood:      return PixelBuffer::packColor(148, 92, 48);
        case BrushTool::Oil:       return PixelBuffer::packColor(135, 88, 32);
        case BrushTool::Vines:     return PixelBuffer::packColor(68, 195, 78);
        case BrushTool::Gunpowder: return PixelBuffer::packColor(168, 158, 138);
        case BrushTool::Fire:      return PixelBuffer::packColor(255, 135, 35);
        case BrushTool::Acid:      return PixelBuffer::packColor(60, 255, 92);
        case BrushTool::Metal:     return PixelBuffer::packColor(180, 196, 216);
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

inline uint32_t makeParticleColor(Element e, uint32_t seed) {
    int jitter = static_cast<int>(seed % 25) - 12;
    auto clampByte = [](int v) -> uint8_t {
        if (v < 0) return 0;
        if (v > 255) return 255;
        return static_cast<uint8_t>(v);
    };

    switch (e) {
        case Element::Sand:
            return PixelBuffer::packColor(
                clampByte(224 + jitter),
                clampByte(182 + jitter),
                clampByte(72 + jitter / 2)
            );
        case Element::Water:
            return PixelBuffer::packColor(
                clampByte(38 + jitter / 2),
                clampByte(138 + jitter),
                clampByte(240 + jitter / 2)
            );
        case Element::Stone:
            return PixelBuffer::packColor(
                clampByte(115 + jitter),
                clampByte(120 + jitter),
                clampByte(128 + jitter)
            );
        case Element::Wood: {
            int grain = ((seed >> 3) % 18) - 9;
            return PixelBuffer::packColor(
                clampByte(132 + grain),
                clampByte(80 + grain / 2),
                clampByte(42 + grain / 3)
            );
        }
        case Element::Gunpowder:
            return PixelBuffer::packColor(
                clampByte(78 + jitter),
                clampByte(74 + jitter),
                clampByte(68 + jitter)
            );
        case Element::Fire:
            return PixelBuffer::packColor(255, clampByte(165 + jitter * 3), 35);
        case Element::Smoke: {
            uint8_t shade = clampByte(65 + jitter);
            return PixelBuffer::packColor(shade, shade, clampByte(shade + 4));
        }
        case Element::Acid:
            return PixelBuffer::packColor(
                clampByte(45 + jitter / 2),
                clampByte(238 + jitter / 2),
                clampByte(72 + jitter)
            );
        case Element::Metal: {
            int sheen = ((seed >> 2) % 14) - 7;
            return PixelBuffer::packColor(
                clampByte(155 + sheen),
                clampByte(168 + sheen),
                clampByte(185 + sheen)
            );
        }
        case Element::Lava:
            return PixelBuffer::packColor(
                255,
                clampByte(75 + (seed % 55)),
                clampByte(12 + (seed % 20))
            );
        case Element::Spark:
            return PixelBuffer::packColor(255, 225, 110);
        case Element::Charge:
            return PixelBuffer::packColor(150, 240, 255);
        case Element::Oil:
            return PixelBuffer::packColor(
                clampByte(76 + jitter / 2),
                clampByte(48 + jitter / 2),
                clampByte(22 + jitter / 3)
            );
        case Element::Vine:
            return PixelBuffer::packColor(
                clampByte(42 + jitter),
                clampByte(168 + jitter),
                clampByte(54 + jitter / 2)
            );
        case Element::Core:
            return PixelBuffer::packColor(
                255,
                clampByte(210 + jitter),
                clampByte(72 + jitter)
            );
        case Element::WaterTap:
            return PixelBuffer::packColor(212, 175, 55);
        case Element::LavaTap:
            return PixelBuffer::packColor(195, 72, 24);
        default:
            return PixelBuffer::packColor(3, 3, 3);
    }
}
