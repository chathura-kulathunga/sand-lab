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
    Charge    = 12
};

enum class BrushTool : uint8_t {
    Sand      = 1,
    Water     = 2,
    Stone     = 3,
    Wood      = 4,
    Gunpowder = 5,
    Fire      = 6,
    Acid      = 7,
    Metal     = 8,
    Lava      = 9,
    Lightning = 10,
    Eraser    = 11
};

inline const char* toolName(BrushTool tool) {
    switch (tool) {
        case BrushTool::Sand:      return "1:Sand";
        case BrushTool::Water:     return "2:Water";
        case BrushTool::Stone:     return "3:Stone";
        case BrushTool::Wood:      return "4:Wood";
        case BrushTool::Gunpowder: return "5:Gunpowder";
        case BrushTool::Fire:      return "6:Fire";
        case BrushTool::Acid:      return "7:Acid";
        case BrushTool::Metal:     return "8:Metal";
        case BrushTool::Lava:      return "9:Lava";
        case BrushTool::Lightning: return "0:Lightning";
        case BrushTool::Eraser:    return "E:Eraser";
        default:                   return "Unknown";
    }
}

inline uint32_t toolPreviewColor(BrushTool tool) {
    switch (tool) {
        case BrushTool::Sand:      return PixelBuffer::packColor(225, 185, 75);
        case BrushTool::Water:     return PixelBuffer::packColor(45, 145, 245);
        case BrushTool::Stone:     return PixelBuffer::packColor(125, 130, 140);
        case BrushTool::Wood:      return PixelBuffer::packColor(145, 88, 45);
        case BrushTool::Gunpowder: return PixelBuffer::packColor(175, 160, 125);
        case BrushTool::Fire:      return PixelBuffer::packColor(255, 130, 30);
        case BrushTool::Acid:      return PixelBuffer::packColor(55, 255, 85);
        case BrushTool::Metal:     return PixelBuffer::packColor(175, 190, 210);
        case BrushTool::Lava:      return PixelBuffer::packColor(255, 80, 20);
        case BrushTool::Lightning: return PixelBuffer::packColor(130, 235, 255);
        case BrushTool::Eraser:    return PixelBuffer::packColor(139, 0, 0);
        default:                   return PixelBuffer::packColor(212, 175, 55);
    }
}

inline Element toolToElement(BrushTool tool) {
    switch (tool) {
        case BrushTool::Sand:      return Element::Sand;
        case BrushTool::Water:     return Element::Water;
        case BrushTool::Stone:     return Element::Stone;
        case BrushTool::Wood:      return Element::Wood;
        case BrushTool::Gunpowder: return Element::Gunpowder;
        case BrushTool::Fire:      return Element::Fire;
        case BrushTool::Acid:      return Element::Acid;
        case BrushTool::Metal:     return Element::Metal;
        case BrushTool::Lava:      return Element::Lava;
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
        default:
            return PixelBuffer::packColor(3, 3, 3);
    }
}
