#include "sim/World.hpp"
#include <algorithm>
#include <cmath>

namespace {
    constexpr uint32_t kBgColor = 0xFF030303u;

    inline bool isLiquid(Element e) {
        return e == Element::Water || e == Element::Acid || e == Element::Lava;
    }

    inline bool isGas(Element e) {
        return e == Element::Fire || e == Element::Smoke;
    }

    inline uint8_t clampU8(int v) {
        if (v < 0) return 0;
        if (v > 255) return 255;
        return static_cast<uint8_t>(v);
    }

    inline void addGlow(PixelBuffer& buffer, int cx, int cy, int radius, int addR, int addG, int addB) {
        const int r2 = radius * radius;
        for (int dy = -radius; dy <= radius; ++dy) {
            int y = cy + dy;
            if (y < 0 || y >= buffer.height) continue;
            for (int dx = -radius; dx <= radius; ++dx) {
                int d2 = dx * dx + dy * dy;
                if (d2 > r2 || d2 == 0) continue;
                int x = cx + dx;
                if (x < 0 || x >= buffer.width) continue;

                size_t idx = static_cast<size_t>(y) * buffer.width + x;
                uint32_t c = buffer.pixels[idx];
                int r = c & 0xFF;
                int g = (c >> 8) & 0xFF;
                int b = (c >> 16) & 0xFF;

                int scale = (r2 - d2 + 1);
                r = clampU8(r + (addR * scale) / r2);
                g = clampU8(g + (addG * scale) / r2);
                b = clampU8(b + (addB * scale) / r2);

                buffer.pixels[idx] = PixelBuffer::packColor(
                    static_cast<uint8_t>(r),
                    static_cast<uint8_t>(g),
                    static_cast<uint8_t>(b)
                );
            }
        }
    }
}

World::World(int width, int height)
    : width_(width),
      height_(height),
      cells_(static_cast<size_t>(width) * height, Element::Empty),
      colors_(static_cast<size_t>(width) * height, kBgColor),
      updated_(static_cast<size_t>(width) * height, 0),
      vx_(static_cast<size_t>(width) * height, 0),
      vy_(static_cast<size_t>(width) * height, 1),
      life_(static_cast<size_t>(width) * height, 0) {}

uint32_t World::nextRand() {
    uint32_t x = rngState_;
    x ^= x << 13;
    x ^= x >> 17;
    x ^= x << 5;
    rngState_ = x;
    return x;
}

void World::clear() {
    std::fill(cells_.begin(), cells_.end(), Element::Empty);
    std::fill(colors_.begin(), colors_.end(), kBgColor);
    std::fill(updated_.begin(), updated_.end(), 0);
    std::fill(vx_.begin(), vx_.end(), 0);
    std::fill(vy_.begin(), vy_.end(), 1);
    std::fill(life_.begin(), life_.end(), 0);
    particleCount_ = 0;
}

void World::setCell(int idx, Element e, uint8_t life, int8_t vx, int8_t vy) {
    if (cells_[idx] == Element::Empty && e != Element::Empty) {
        ++particleCount_;
    } else if (cells_[idx] != Element::Empty && e == Element::Empty) {
        --particleCount_;
    }
    cells_[idx] = e;
    colors_[idx] = (e == Element::Empty) ? kBgColor : makeParticleColor(e, nextRand());
    updated_[idx] = tick_;
    vx_[idx] = vx;
    vy_[idx] = vy;
    life_[idx] = life;
}

void World::clearCell(int idx) {
    setCell(idx, Element::Empty, 0, 0, 1);
}

void World::swapCells(int idxA, int idxB) {
    std::swap(cells_[idxA], cells_[idxB]);
    std::swap(colors_[idxA], colors_[idxB]);
    std::swap(vx_[idxA], vx_[idxB]);
    std::swap(vy_[idxA], vy_[idxB]);
    std::swap(life_[idxA], life_[idxB]);
    updated_[idxA] = tick_;
    updated_[idxB] = tick_;
}

void World::paintCircle(int cx, int cy, int radius, Element element) {
    const int r2 = radius * radius;
    const int skipChance = (element == Element::Sand || element == Element::Gunpowder) ? 45 :
                           (element == Element::Water || element == Element::Acid)     ? 18 :
                           (element == Element::Fire)                                  ? 30 : 0;

    for (int dy = -radius; dy <= radius; ++dy) {
        for (int dx = -radius; dx <= radius; ++dx) {
            if (dx * dx + dy * dy > r2) continue;

            int x = cx + dx;
            int y = cy + dy;
            if (!inBounds(x, y)) continue;

            if (skipChance > 0 && radius > 2 && static_cast<int>(nextRand() % 100) < skipChance) {
                continue;
            }

            int idx = index(x, y);
            if (element == Element::Empty) {
                if (cells_[idx] != Element::Empty) {
                    clearCell(idx);
                }
            } else if (cells_[idx] == Element::Empty || isGas(cells_[idx])) {
                int8_t initVx = (nextRand() & 1) ? 1 : -1;
                uint8_t initLife = (element == Element::Fire) ? static_cast<uint8_t>(28 + (nextRand() % 28)) :
                                   (element == Element::Lava) ? static_cast<uint8_t>(220) : 0;
                setCell(idx, element, initLife, initVx, 2);
            }
        }
    }
}

void World::paintLine(int x0, int y0, int x1, int y1, int radius, Element element) {
    int dx = std::abs(x1 - x0);
    int dy = std::abs(y1 - y0);
    int steps = std::max(dx, dy);

    if (steps == 0) {
        paintCircle(x0, y0, radius, element);
        return;
    }

    for (int i = 0; i <= steps; ++i) {
        float t = static_cast<float>(i) / static_cast<float>(steps);
        int x = static_cast<int>(std::lround(x0 + (x1 - x0) * t));
        int y = static_cast<int>(std::lround(y0 + (y1 - y0) * t));
        paintCircle(x, y, radius, element);
    }
}

void World::energizeMetal(int x, int y) {
    if (!inBounds(x, y)) return;
    int idx = index(x, y);
    if (cells_[idx] == Element::Metal && life_[idx] == 0) {
        setCell(idx, Element::Charge, 3, 0, 0);
    }
}

void World::castLightning(int startX, int startY) {
    int bolts = 2;
    for (int b = 0; b < bolts; ++b) {
        int x = startX + static_cast<int>(nextRand() % 7) - 3;
        int y = startY;
        int drift = static_cast<int>(nextRand() % 3) - 1;
        int maxSteps = 120 + static_cast<int>(nextRand() % 60);

        for (int step = 0; step < maxSteps; ++step) {
            if (!inBounds(x, y)) break;
            int idx = index(x, y);
            Element hit = cells_[idx];

            if (hit == Element::Empty || isGas(hit)) {
                setCell(idx, Element::Spark, static_cast<uint8_t>(6 + (nextRand() % 6)), 0, 0);
                colors_[idx] = PixelBuffer::packColor(175, 245, 255);
            } else if (hit == Element::Metal) {
                energizeMetal(x, y);
                break;
            } else if (hit == Element::Gunpowder) {
                explode(x, y, 18);
                break;
            } else if (hit == Element::Wood) {
                setCell(idx, Element::Fire, 65, 0, -1);
                break;
            } else if (hit == Element::Water) {
                setCell(idx, Element::Smoke, 45, 0, -1);
                if ((nextRand() % 100) < 35) break;
            } else if (hit == Element::Sand) {
                setCell(idx, Element::Stone, 0, 0, 0);
                break;
            } else {
                for (int s = 0; s < 4; ++s) {
                    int sx = x + static_cast<int>(nextRand() % 5) - 2;
                    int sy = y - 1 - static_cast<int>(nextRand() % 3);
                    if (inBounds(sx, sy) && cells_[index(sx, sy)] == Element::Empty) {
                        int8_t svx = static_cast<int8_t>((nextRand() % 9) - 4);
                        int8_t svy = static_cast<int8_t>(-2 - (nextRand() % 4));
                        setCell(index(sx, sy), Element::Spark, 18, svx, svy);
                    }
                }
                break;
            }

            if ((nextRand() % 100) < 30) {
                drift = static_cast<int>(nextRand() % 3) - 1;
            }
            x += drift + (static_cast<int>(nextRand() % 3) - 1);
            y += 1;
        }
    }
}

void World::explode(int cx, int cy, int radius) {
    const int r2 = radius * radius;
    const int innerR2 = (radius * radius) / 3;

    for (int dy = -radius; dy <= radius; ++dy) {
        int y = cy + dy;
        if (y < 0 || y >= height_) continue;
        for (int dx = -radius; dx <= radius; ++dx) {
            int d2 = dx * dx + dy * dy;
            if (d2 > r2) continue;
            int x = cx + dx;
            if (x < 0 || x >= width_) continue;

            int idx = index(x, y);
            Element e = cells_[idx];

            if (e == Element::Metal) continue;
            if (e == Element::Stone && d2 > innerR2) continue;

            if (e == Element::Gunpowder && (dx != 0 || dy != 0) && (nextRand() % 100) < 35) {
                setCell(idx, Element::Fire, 35, 0, -1);
                continue;
            }

            uint32_t roll = nextRand() % 100;
            if (d2 <= innerR2) {
                if (roll < 75) {
                    setCell(idx, Element::Fire, static_cast<uint8_t>(22 + (nextRand() % 28)), 0, -1);
                } else {
                    clearCell(idx);
                }
            } else {
                if (roll < 16) {
                    int8_t svx = static_cast<int8_t>(std::clamp(dx / 2 + static_cast<int>(nextRand() % 5) - 2, -8, 8));
                    int8_t svy = static_cast<int8_t>(std::clamp(dy / 2 - 3, -9, 6));
                    setCell(idx, Element::Spark, static_cast<uint8_t>(24 + (nextRand() % 30)), svx, svy);
                } else if (roll < 42) {
                    setCell(idx, Element::Fire, static_cast<uint8_t>(16 + (nextRand() % 22)), 0, -1);
                } else if (roll < 65) {
                    setCell(idx, Element::Smoke, static_cast<uint8_t>(45 + (nextRand() % 45)), 0, -1);
                } else {
                    clearCell(idx);
                }
            }
        }
    }
}

void World::step() {
    ++tick_;
    if (tick_ == 0) {
        std::fill(updated_.begin(), updated_.end(), 0);
        tick_ = 1;
    }

    for (int y = height_ - 1; y >= 0; --y) {
        bool leftToRight = ((y + tick_) & 1) == 0;
        for (int i = 0; i < width_; ++i) {
            int x = leftToRight ? i : (width_ - 1 - i);
            int idx = index(x, y);

            if (updated_[idx] == tick_) continue;

            switch (cells_[idx]) {
                case Element::Sand:      updateSand(x, y);      break;
                case Element::Gunpowder: updateGunpowder(x, y); break;
                case Element::Water:     updateWater(x, y);     break;
                case Element::Acid:      updateAcid(x, y);      break;
                case Element::Lava:      updateLava(x, y);      break;
                case Element::Fire:      updateFire(x, y);      break;
                case Element::Smoke:     updateSmoke(x, y);     break;
                case Element::Spark:     updateSpark(x, y);     break;
                case Element::Metal:     updateMetal(x, y);     break;
                case Element::Stone:     updateStone(x, y);     break;
                case Element::Charge:    updateCharge(x, y);    break;
                default: break;
            }
        }
    }
}

void World::updateSand(int x, int y) {
    if (y + 1 >= height_) return;
    int idx = index(x, y);

    auto canDisplace = [](Element target) {
        return target == Element::Empty || isLiquid(target) || isGas(target);
    };

    bool downFree = canDisplace(cells_[index(x, y + 1)]);
    bool leftFree = (x > 0) && canDisplace(cells_[index(x - 1, y + 1)]);
    bool rightFree = (x + 1 < width_) && canDisplace(cells_[index(x + 1, y + 1)]);
    if (!downFree && !leftFree && !rightFree) {
        vy_[idx] = 1;
        return;
    }

    int speed = std::min<int>(6, vy_[idx] + 1);
    int curX = x;
    int curY = y;
    int curIdx = idx;
    bool fell = false;

    for (int s = 0; s < speed; ++s) {
        if (curY + 1 >= height_) break;
        int below = index(curX, curY + 1);
        if (!canDisplace(cells_[below])) break;

        vy_[curIdx] = static_cast<int8_t>(speed);
        swapCells(curIdx, below);
        curY += 1;
        curIdx = below;
        fell = true;
    }

    if (fell) return;

    vy_[curIdx] = 1;
    int d = (nextRand() & 1) ? 1 : -1;
    int xA = curX + d;
    int xB = curX - d;

    if (inBounds(xA, curY + 1) && canDisplace(cells_[index(xA, curY + 1)])) {
        swapCells(curIdx, index(xA, curY + 1));
        return;
    }
    if (inBounds(xB, curY + 1) && canDisplace(cells_[index(xB, curY + 1)])) {
        swapCells(curIdx, index(xB, curY + 1));
    }
}

void World::updateGunpowder(int x, int y) {
    int idx = index(x, y);

    const int nxOff[4] = { 0, 0, -1, 1 };
    const int nyOff[4] = { -1, 1, 0, 0 };
    for (int k = 0; k < 4; ++k) {
        int nx = x + nxOff[k];
        int ny = y + nyOff[k];
        if (!inBounds(nx, ny)) continue;
        Element ne = cells_[index(nx, ny)];
        if (ne == Element::Fire || ne == Element::Lava || ne == Element::Spark || ne == Element::Charge) {
            explode(x, y, 16 + static_cast<int>(nextRand() % 6));
            return;
        }
    }

    if (y + 1 >= height_) return;

    auto canDisplace = [](Element target) {
        return target == Element::Empty || isLiquid(target) || isGas(target);
    };

    bool downFree = canDisplace(cells_[index(x, y + 1)]);
    bool leftFree = (x > 0) && canDisplace(cells_[index(x - 1, y + 1)]);
    bool rightFree = (x + 1 < width_) && canDisplace(cells_[index(x + 1, y + 1)]);
    if (!downFree && !leftFree && !rightFree) {
        vy_[idx] = 1;
        return;
    }

    int speed = std::min<int>(6, vy_[idx] + 1);
    int curX = x;
    int curY = y;
    int curIdx = idx;
    bool fell = false;

    for (int s = 0; s < speed; ++s) {
        if (curY + 1 >= height_) break;
        int below = index(curX, curY + 1);
        if (!canDisplace(cells_[below])) break;

        vy_[curIdx] = static_cast<int8_t>(speed);
        swapCells(curIdx, below);
        curY += 1;
        curIdx = below;
        fell = true;
    }

    if (fell) return;

    vy_[curIdx] = 1;
    int d = (nextRand() & 1) ? 1 : -1;
    int xA = curX + d;
    int xB = curX - d;

    if (inBounds(xA, curY + 1) && canDisplace(cells_[index(xA, curY + 1)])) {
        swapCells(curIdx, index(xA, curY + 1));
        return;
    }
    if (inBounds(xB, curY + 1) && canDisplace(cells_[index(xB, curY + 1)])) {
        swapCells(curIdx, index(xB, curY + 1));
    }
}

void World::updateWater(int x, int y) {
    int idx = index(x, y);

    auto canFlowInto = [](Element target) {
        return target == Element::Empty || isGas(target);
    };

    bool downEmpty = (y + 1 < height_) && canFlowInto(cells_[index(x, y + 1)]);
    bool downLeftEmpty = (y + 1 < height_) && (x > 0) && canFlowInto(cells_[index(x - 1, y + 1)]);
    bool downRightEmpty = (y + 1 < height_) && (x + 1 < width_) && canFlowInto(cells_[index(x + 1, y + 1)]);
    bool leftEmpty = (x > 0) && canFlowInto(cells_[index(x - 1, y)]);
    bool rightEmpty = (x + 1 < width_) && canFlowInto(cells_[index(x + 1, y)]);

    if (!downEmpty && !downLeftEmpty && !downRightEmpty && !leftEmpty && !rightEmpty) {
        vy_[idx] = 1;
        return;
    }

    int speed = std::min<int>(6, vy_[idx] + 1);
    int curX = x;
    int curY = y;
    int curIdx = idx;
    bool fell = false;

    for (int s = 0; s < speed; ++s) {
        if (curY + 1 >= height_) break;
        int below = index(curX, curY + 1);
        if (!canFlowInto(cells_[below])) break;

        vy_[curIdx] = static_cast<int8_t>(speed);
        swapCells(curIdx, below);
        curY += 1;
        curIdx = below;
        fell = true;
    }

    if (fell) return;
    vy_[curIdx] = 1;

    int d = (vx_[curIdx] >= 0) ? 1 : -1;
    if (curY + 1 < height_) {
        int xA = curX + d;
        int xB = curX - d;

        if (inBounds(xA, curY + 1) && canFlowInto(cells_[index(xA, curY + 1)])) {
            vx_[curIdx] = static_cast<int8_t>(d);
            swapCells(curIdx, index(xA, curY + 1));
            return;
        }
        if (inBounds(xB, curY + 1) && canFlowInto(cells_[index(xB, curY + 1)])) {
            vx_[curIdx] = static_cast<int8_t>(-d);
            swapCells(curIdx, index(xB, curY + 1));
            return;
        }
    }

    for (int attempt = 0; attempt < 2; ++attempt) {
        int stepDir = (attempt == 0) ? d : -d;
        int bestX = curX;

        for (int dist = 1; dist <= 12; ++dist) {
            int nx = curX + stepDir * dist;
            if (!inBounds(nx, curY) || !canFlowInto(cells_[index(nx, curY)])) break;
            bestX = nx;
            if (curY + 1 < height_ && canFlowInto(cells_[index(nx, curY + 1)])) {
                break;
            }
        }

        if (bestX != curX) {
            vx_[curIdx] = static_cast<int8_t>(stepDir);
            swapCells(curIdx, index(bestX, curY));
            return;
        }
    }
}

void World::updateAcid(int x, int y) {
    int idx = index(x, y);

    const int nxOff[4] = { 0, -1, 1, 0 };
    const int nyOff[4] = { 1, 0, 0, -1 };
    for (int k = 0; k < 4; ++k) {
        int nx = x + nxOff[k];
        int ny = y + nyOff[k];
        if (!inBounds(nx, ny)) continue;

        int nIdx = index(nx, ny);
        Element target = cells_[nIdx];

        if (target == Element::Water) {
            if ((nextRand() % 100) < 25) {
                setCell(idx, Element::Water, 0, 0, 1);
                return;
            }
        } else if (target == Element::Wood || target == Element::Gunpowder ||
                   target == Element::Sand || target == Element::Stone || target == Element::Metal) {
            uint32_t meltChance = (target == Element::Stone || target == Element::Metal) ? 4 : 14;
            if ((nextRand() % 100) < meltChance) {
                setCell(nIdx, Element::Smoke, 35, 0, -1);
                colors_[nIdx] = PixelBuffer::packColor(90, 210, 110);
                clearCell(idx);
                return;
            }
        }
    }

    auto canFlowInto = [](Element target) {
        return target == Element::Empty || isGas(target);
    };

    int speed = std::min<int>(5, vy_[idx] + 1);
    int curX = x;
    int curY = y;
    int curIdx = idx;
    bool fell = false;

    for (int s = 0; s < speed; ++s) {
        if (curY + 1 >= height_) break;
        int below = index(curX, curY + 1);
        if (!canFlowInto(cells_[below])) break;

        vy_[curIdx] = static_cast<int8_t>(speed);
        swapCells(curIdx, below);
        curY += 1;
        curIdx = below;
        fell = true;
    }

    if (fell) return;
    vy_[curIdx] = 1;

    int d = (vx_[curIdx] >= 0) ? 1 : -1;
    if (curY + 1 < height_) {
        int xA = curX + d;
        int xB = curX - d;
        if (inBounds(xA, curY + 1) && canFlowInto(cells_[index(xA, curY + 1)])) {
            vx_[curIdx] = static_cast<int8_t>(d);
            swapCells(curIdx, index(xA, curY + 1));
            return;
        }
        if (inBounds(xB, curY + 1) && canFlowInto(cells_[index(xB, curY + 1)])) {
            vx_[curIdx] = static_cast<int8_t>(-d);
            swapCells(curIdx, index(xB, curY + 1));
            return;
        }
    }

    for (int attempt = 0; attempt < 2; ++attempt) {
        int stepDir = (attempt == 0) ? d : -d;
        int bestX = curX;
        for (int dist = 1; dist <= 10; ++dist) {
            int nx = curX + stepDir * dist;
            if (!inBounds(nx, curY) || !canFlowInto(cells_[index(nx, curY)])) break;
            bestX = nx;
            if (curY + 1 < height_ && canFlowInto(cells_[index(nx, curY + 1)])) break;
        }
        if (bestX != curX) {
            vx_[curIdx] = static_cast<int8_t>(stepDir);
            swapCells(curIdx, index(bestX, curY));
            return;
        }
    }
}

void World::updateLava(int x, int y) {
    int idx = index(x, y);
    int heat = (life_[idx] == 0) ? 220 : static_cast<int>(life_[idx]);
    bool touchedWater = false;

    const int nxOff[4] = { 0, 0, -1, 1 };
    const int nyOff[4] = { -1, 1, 0, 0 };

    for (int k = 0; k < 4; ++k) {
        int nx = x + nxOff[k];
        int ny = y + nyOff[k];
        if (!inBounds(nx, ny)) continue;

        int nIdx = index(nx, ny);
        Element ne = cells_[nIdx];

        if (ne == Element::Water) {
            touchedWater = true;
            if ((nextRand() % 100) < 45) {
                setCell(nIdx, Element::Smoke, 55, 0, -1);
                colors_[nIdx] = PixelBuffer::packColor(210, 220, 230); // White steam
            }
            heat = std::max(0, heat - 60);
        } else if (ne == Element::Lava) {
            int otherHeat = (life_[nIdx] == 0) ? 220 : static_cast<int>(life_[nIdx]);
            int avg = (heat + otherHeat) / 2;
            heat = avg;
            life_[nIdx] = static_cast<uint8_t>(std::clamp(avg, 1, 255));
        } else if (ne == Element::Gunpowder) {
            explode(nx, ny, 16);
            return;
        } else if (ne == Element::Wood && (nextRand() % 100) < 15) {
            setCell(nIdx, Element::Fire, 60, 0, -1);
        }
    }

    // Freeze into Stone when cooled below threshold:
    // 90 = water-chilled crust (conducts cooling inward), 140 = hot crust
    if (heat <= 45) {
        uint8_t stoneState = touchedWater ? 90 : 140;
        setCell(idx, Element::Stone, stoneState, 0, 0);
        return;
    }

    life_[idx] = static_cast<uint8_t>(std::clamp(heat, 1, 255));

    // Shift color from bright yellow-orange (hot) to deep crimson (cooling)
    if ((nextRand() % 100) < 25) {
        int hotness = std::clamp((heat - 45) * 255 / 175, 0, 255);
        uint8_t g = static_cast<uint8_t>(25 + (hotness * 105) / 255 + (nextRand() % 20));
        uint8_t b = static_cast<uint8_t>((hotness * 28) / 255);
        colors_[idx] = PixelBuffer::packColor(255, g, b);
    }

    if (heat > 130 && y > 0 && cells_[index(x, y - 1)] == Element::Empty && (nextRand() % 1000) < 6) {
        setCell(index(x, y - 1), Element::Fire, 22, 0, -1);
    }

    auto canFlowInto = [](Element target) {
        return target == Element::Empty || isGas(target) || target == Element::Water;
    };

    if (y + 1 < height_ && canFlowInto(cells_[index(x, y + 1)])) {
        swapCells(idx, index(x, y + 1));
        return;
    }

    int d = (vx_[idx] >= 0) ? 1 : -1;
    if (y + 1 < height_) {
        if (inBounds(x + d, y + 1) && canFlowInto(cells_[index(x + d, y + 1)])) {
            vx_[idx] = static_cast<int8_t>(d);
            swapCells(idx, index(x + d, y + 1));
            return;
        }
        if (inBounds(x - d, y + 1) && canFlowInto(cells_[index(x - d, y + 1)])) {
            vx_[idx] = static_cast<int8_t>(-d);
            swapCells(idx, index(x - d, y + 1));
            return;
        }
    }

    for (int attempt = 0; attempt < 2; ++attempt) {
        int stepDir = (attempt == 0) ? d : -d;
        int bestX = x;
        for (int dist = 1; dist <= 3; ++dist) {
            int nx = x + stepDir * dist;
            if (!inBounds(nx, y) || !canFlowInto(cells_[index(nx, y)])) break;
            bestX = nx;
        }
        if (bestX != x) {
            vx_[idx] = static_cast<int8_t>(stepDir);
            swapCells(idx, index(bestX, y));
            return;
        }
    }
}

void World::updateFire(int x, int y) {
    int idx = index(x, y);

    if (life_[idx] <= 1) {
        if ((nextRand() % 100) < 38) {
            setCell(idx, Element::Smoke, static_cast<uint8_t>(45 + (nextRand() % 55)), 0, -1);
        } else {
            clearCell(idx);
        }
        return;
    }
    --life_[idx];

    uint8_t l = life_[idx];
    if (l > 35) {
        colors_[idx] = PixelBuffer::packColor(255, 235, 130);
    } else if (l > 16) {
        colors_[idx] = PixelBuffer::packColor(255, static_cast<uint8_t>(85 + l * 4), 20);
    } else {
        colors_[idx] = PixelBuffer::packColor(static_cast<uint8_t>(140 + l * 6), 25, 10);
    }

    const int nxOff[4] = { 0, 0, -1, 1 };
    const int nyOff[4] = { -1, 1, 0, 0 };
    for (int k = 0; k < 4; ++k) {
        int nx = x + nxOff[k];
        int ny = y + nyOff[k];
        if (!inBounds(nx, ny)) continue;
        int nIdx = index(nx, ny);
        Element ne = cells_[nIdx];

        if (ne == Element::Gunpowder) {
            explode(nx, ny, 16 + static_cast<int>(nextRand() % 6));
            return;
        } else if (ne == Element::Wood && (nextRand() % 100) < 4) {
            setCell(nIdx, Element::Fire, static_cast<uint8_t>(55 + (nextRand() % 35)), 0, -1);
        } else if (ne == Element::Water) {
            setCell(idx, Element::Smoke, 45, 0, -1);
            return;
        }
    }

    int wiggle = static_cast<int>(nextRand() % 3) - 1;
    int tx = x + wiggle;
    int ty = y - 1;
    if (inBounds(tx, ty) && (cells_[index(tx, ty)] == Element::Empty || cells_[index(tx, ty)] == Element::Smoke)) {
        swapCells(idx, index(tx, ty));
    } else if (y > 0 && cells_[index(x, y - 1)] == Element::Empty) {
        swapCells(idx, index(x, y - 1));
    }
}

void World::updateSmoke(int x, int y) {
    int idx = index(x, y);

    if (life_[idx] <= 1) {
        clearCell(idx);
        return;
    }
    --life_[idx];

    uint8_t shade = static_cast<uint8_t>(22 + std::min<int>(55, life_[idx]));
    colors_[idx] = PixelBuffer::packColor(shade, shade, static_cast<uint8_t>(shade + 4));

    int wiggle = static_cast<int>(nextRand() % 3) - 1;
    int tx = x + wiggle;
    int ty = y - 1;

    if (inBounds(tx, ty) && cells_[index(tx, ty)] == Element::Empty) {
        swapCells(idx, index(tx, ty));
    } else if (y > 0 && cells_[index(x, y - 1)] == Element::Empty) {
        swapCells(idx, index(x, y - 1));
    } else if (inBounds(x + wiggle, y) && cells_[index(x + wiggle, y)] == Element::Empty) {
        swapCells(idx, index(x + wiggle, y));
    }
}

void World::updateSpark(int x, int y) {
    int idx = index(x, y);

    if (life_[idx] <= 1) {
        clearCell(idx);
        return;
    }
    --life_[idx];

    int stepX = (vx_[idx] > 0) ? 1 : (vx_[idx] < 0 ? -1 : 0);
    int stepY = (vy_[idx] > 0) ? 1 : (vy_[idx] < 0 ? -1 : 0);

    if ((tick_ & 1) == 0 && vy_[idx] < 6) {
        ++vy_[idx];
    }

    int nx = x + stepX;
    int ny = y + stepY;
    if (!inBounds(nx, ny)) {
        clearCell(idx);
        return;
    }

    int nIdx = index(nx, ny);
    Element target = cells_[nIdx];

    if (target == Element::Empty || isGas(target)) {
        swapCells(idx, nIdx);
    } else if (target == Element::Gunpowder) {
        explode(nx, ny, 16);
    } else if (target == Element::Wood) {
        setCell(nIdx, Element::Fire, 60, 0, -1);
        clearCell(idx);
    } else if (target == Element::Metal) {
        energizeMetal(nx, ny);
        clearCell(idx);
    } else {
        vx_[idx] = static_cast<int8_t>(-vx_[idx] / 2);
        vy_[idx] = static_cast<int8_t>(-vy_[idx] / 2);
        if (vx_[idx] == 0 && vy_[idx] == 0) {
            setCell(idx, Element::Fire, 14, 0, -1);
        }
    }
}

void World::updateMetal(int x, int y) {
    int idx = index(x, y);
    if (life_[idx] > 0) {
        --life_[idx];
    }
}

void World::updateStone(int x, int y) {
    int idx = index(x, y);
    uint8_t state = life_[idx];
    if (state == 0) return; // Dormant dry stone: skip immediately (zero FPS cost)

    // State encoding for volcanic stone crusts:
    //   1..100  = Water-chilled crust (conducts cooling inward to trapped lava)
    //   101..255 = Hot crust (conducts heat outward to water, where it boils steam)
    const int nxOff[4] = { 0, 0, -1, 1 };
    const int nyOff[4] = { -1, 1, 0, 0 };

    if (state > 100) {
        // Hot volcanic crust
        for (int k = 0; k < 4; ++k) {
            int nx = x + nxOff[k];
            int ny = y + nyOff[k];
            if (!inBounds(nx, ny)) continue;

            int nIdx = index(nx, ny);
            Element ne = cells_[nIdx];

            if (ne == Element::Water) {
                // Dump heat into water -> boil steam and become chilled crust
                if ((nextRand() % 100) < 35) {
                    setCell(nIdx, Element::Smoke, 50, 0, -1);
                    colors_[nIdx] = PixelBuffer::packColor(210, 220, 230);
                }
                life_[idx] = 90;
                updated_[idx] = tick_;
                return;
            } else if (ne == Element::Stone && life_[nIdx] >= 1 && life_[nIdx] <= 100) {
                // Pass heat outward and pull chill inward through multi-pixel crusts
                std::swap(life_[idx], life_[nIdx]);
                updated_[idx] = tick_;
                updated_[nIdx] = tick_;
                return;
            }
        }

        // If no water remains, hot crust cools back to dormant stone
        if ((tick_ & 7) == 0) {
            if (life_[idx] <= 102) {
                life_[idx] = 0;
            } else {
                --life_[idx];
            }
        }
    } else {
        // Water-chilled volcanic crust (1..100)
        for (int k = 0; k < 4; ++k) {
            int nx = x + nxOff[k];
            int ny = y + nyOff[k];
            if (!inBounds(nx, ny)) continue;

            int nIdx = index(nx, ny);
            Element ne = cells_[nIdx];

            if (ne == Element::Lava) {
                // Drain heat from inner lava; this stone absorbs the heat and turns hot
                int lavaHeat = (life_[nIdx] == 0) ? 220 : static_cast<int>(life_[nIdx]);
                lavaHeat -= 32;
                if (lavaHeat <= 45) {
                    setCell(nIdx, Element::Stone, 150, 0, 0);
                } else {
                    life_[nIdx] = static_cast<uint8_t>(lavaHeat);
                }
                life_[idx] = 160;
                updated_[idx] = tick_;
                return;
            } else if (ne == Element::Stone && life_[nIdx] > 100) {
                std::swap(life_[idx], life_[nIdx]);
                updated_[idx] = tick_;
                updated_[nIdx] = tick_;
                return;
            }
        }

        // Decay back to dormant stone once all nearby lava is solidified
        if ((tick_ & 3) == 0) {
            --life_[idx];
        }
    }
}

void World::updateCharge(int x, int y) {
    int idx = index(x, y);

    for (int dy = -1; dy <= 1; ++dy) {
        for (int dx = -1; dx <= 1; ++dx) {
            if (dx == 0 && dy == 0) continue;
            int nx = x + dx;
            int ny = y + dy;
            if (!inBounds(nx, ny)) continue;

            int nIdx = index(nx, ny);
            Element ne = cells_[nIdx];

            if (ne == Element::Metal && life_[nIdx] == 0) {
                setCell(nIdx, Element::Charge, 3, 0, 0);
            } else if (ne == Element::Gunpowder) {
                explode(nx, ny, 16);
            } else if (ne == Element::Wood && (nextRand() % 100) < 25) {
                setCell(nIdx, Element::Fire, 65, 0, -1);
            } else if (ne == Element::Water && (nextRand() % 100) < 8) {
                setCell(nIdx, Element::Smoke, 35, 0, -1);
            }
        }
    }

    if (life_[idx] <= 1) {
        setCell(idx, Element::Metal, 12, 0, 0);
    } else {
        --life_[idx];
    }
}

void World::render(PixelBuffer& buffer) const {
    buffer.pixels = colors_;

    for (int y = 0; y < height_; ++y) {
        for (int x = (y & 1); x < width_; x += 2) {
            Element e = cells_[index(x, y)];
            if (e == Element::Fire) {
                addGlow(buffer, x, y, 4, 70, 28, 5);
            } else if (e == Element::Lava) {
                addGlow(buffer, x, y, 3, 60, 18, 3);
            } else if (e == Element::Spark || e == Element::Charge) {
                addGlow(buffer, x, y, 4, 40, 70, 95);
            } else if (e == Element::Acid) {
                addGlow(buffer, x, y, 2, 10, 55, 16);
            }
        }
    }
}
