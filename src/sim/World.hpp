#pragma once

#include <cstdint>
#include <vector>
#include "sim/Elements.hpp"
#include "core/PixelBuffer.hpp"

class World {
public:
    World(int width, int height);

    void clear();
    void step();
    void render(PixelBuffer& buffer) const;

    void paintCircle(int cx, int cy, int radius, Element element);
    void paintLine(int x0, int y0, int x1, int y1, int radius, Element element);

    int width() const { return width_; }
    int height() const { return height_; }
    int particleCount() const { return particleCount_; }

private:
    bool inBounds(int x, int y) const {
        return x >= 0 && x < width_ && y >= 0 && y < height_;
    }

    int index(int x, int y) const {
        return y * width_ + x;
    }

    uint32_t nextRand();
    void swapCells(int idxA, int idxB);
    void updateSand(int x, int y);
    void updateWater(int x, int y);

    int width_;
    int height_;
    int particleCount_ = 0;
    uint8_t tick_ = 1;
    uint32_t rngState_ = 0x9E3779B9u;

    std::vector<Element> cells_;
    std::vector<uint32_t> colors_;
    std::vector<uint8_t> updated_;
    std::vector<uint8_t> vy_;  // Fall speed (1..6)
    std::vector<int8_t> dir_;  // Horizontal flow direction (-1 left, +1 right)
};
