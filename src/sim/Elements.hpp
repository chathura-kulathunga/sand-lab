#pragma once

#include <cstdint>
#include "core/PixelBuffer.hpp"

enum class Element : uint8_t {
    Empty = 0,
    Sand  = 1,
    Water = 2,
    Stone = 3,
    Wood  = 4
};

inline const char* elementName(Element e) {
    switch (e) {
        case Element::Empty: return "Eraser";
        case Element::Sand:  return "Sand";
        case Element::Water: return "Water";
        case Element::Stone: return "Stone";
        case Element::Wood:  return "Wood";
        default:             return "Unknown";
    }
}

inline uint32_t elementPreviewColor(Element e) {
    switch (e) {
        case Element::Empty: return PixelBuffer::packColor(139, 0, 0);     // Rose-gem cursor for eraser
        case Element::Sand:  return PixelBuffer::packColor(225, 185, 75);  // Warm gold sand
        case Element::Water: return PixelBuffer::packColor(45, 145, 245);  // Clear blue water
        case Element::Stone: return PixelBuffer::packColor(125, 130, 140); // Slate grey stone
        case Element::Wood:  return PixelBuffer::packColor(135, 82, 42);   // Warm brown wood
        default:             return PixelBuffer::packColor(212, 175, 55);
    }
}

// Gives every particle slightly different shading so piles and walls look natural
inline uint32_t makeParticleColor(Element e, uint32_t seed) {
    int jitter = static_cast<int>(seed % 25) - 12; // -12 to +12 brightness shift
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
            int grain = ((seed >> 3) % 16) - 8;
            return PixelBuffer::packColor(
                clampByte(132 + grain),
                clampByte(80 + grain / 2),
                clampByte(42 + grain / 3)
            );
        }
        default:
            return PixelBuffer::packColor(3, 3, 3);
    }
}
