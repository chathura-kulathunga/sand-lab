#pragma once

#include <cstdint>
#include <vector>
#include "sim/Elements.hpp"
#include "core/PixelBuffer.hpp"

struct WorldSnapshot {
    std::vector<Element> cells;
    std::vector<uint32_t> colors;
    std::vector<int8_t> vx;
    std::vector<int8_t> vy;
    std::vector<uint8_t> life;
    int particleCount = 0;
    bool coreTriggered = false;
};

class World {
public:
    World(int width, int height);

    void clear();
    void step();
    void render(PixelBuffer& buffer) const;

    // Returns number of pixels actually placed (respects maxPixels budget if >= 0)
    int paintCircle(int cx, int cy, int radius, Element element, int maxPixels = -1);
    int paintLine(int x0, int y0, int x1, int y1, int radius, Element element, int maxPixels = -1);
    void castLightning(int startX, int startY);
    void applyVortex(int cx, int cy, int radius);

    // Direct builders for levels & playable presets
    void fillRect(int x0, int y0, int x1, int y1, Element element, bool overwrite = true);
    void fillCircleSolid(int cx, int cy, int radius, Element element, bool overwrite = true);
    void fillTriangle(int x0, int y0, int x1, int y1, int x2, int y2, Element element, bool overwrite = true);

    WorldSnapshot captureSnapshot() const;
    void restoreSnapshot(const WorldSnapshot& snap);

    int width() const { return width_; }
    int height() const { return height_; }
    int particleCount() const { return particleCount_; }
    bool isCoreTriggered() const { return coreTriggered_; }

private:
    bool inBounds(int x, int y) const {
        return x >= 0 && x < width_ && y >= 0 && y < height_;
    }

    int index(int x, int y) const {
        return y * width_ + x;
    }

    uint32_t nextRand();
    void setCell(int idx, Element e, uint8_t life = 0, int8_t vx = 0, int8_t vy = 1);
    void clearCell(int idx);
    void swapCells(int idxA, int idxB);

    void explode(int cx, int cy, int radius);
    void triggerCoreVictory(int cx, int cy);
    void energizeMetal(int x, int y);

    void updateSand(int x, int y);
    void updateGunpowder(int x, int y);
    void updateWater(int x, int y);
    void updateOil(int x, int y);
    void updateVine(int x, int y);
    void updateAcid(int x, int y);
    void updateLava(int x, int y);
    void updateFire(int x, int y);
    void updateSmoke(int x, int y);
    void updateSpark(int x, int y);
    void updateMetal(int x, int y);
    void updateStone(int x, int y);
    void updateCharge(int x, int y);
    void updateCore(int x, int y);
    void updateWaterTap(int x, int y);
    void updateLavaTap(int x, int y);

    int width_;
    int height_;
    int particleCount_ = 0;
    bool coreTriggered_ = false;
    uint8_t tick_ = 1;
    uint32_t rngState_ = 0x9E3779B9u;

    std::vector<Element> cells_;
    std::vector<uint32_t> colors_;
    std::vector<uint8_t> updated_;
    std::vector<int8_t> vx_;
    std::vector<int8_t> vy_;
    std::vector<uint8_t> life_;
};
