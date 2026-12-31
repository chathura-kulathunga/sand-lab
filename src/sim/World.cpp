#include "sim/World.hpp"
#include <algorithm>
#include <cmath>

namespace {
    inline bool isLiquid(Element e) {
        return e == Element::Water || e == Element::Acid || e == Element::Lava || e == Element::Oil;
    }

    inline bool isGas(Element e) {
        return e == Element::Fire || e == Element::Smoke;
    }

    inline bool isMovableByForce(Element e) {
        return e == Element::Sand || e == Element::Water || e == Element::Oil ||
               e == Element::Gunpowder || e == Element::Acid || e == Element::Lava ||
               e == Element::Fire || e == Element::Smoke || e == Element::Spark;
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

    inline void tintPixel(uint32_t& pixel, int addR, int addG, int addB) {
        int r = clampU8((pixel & 0xFF) + addR);
        int g = clampU8(((pixel >> 8) & 0xFF) + addG);
        int b = clampU8(((pixel >> 16) & 0xFF) + addB);
        pixel = PixelBuffer::packColor(static_cast<uint8_t>(r), static_cast<uint8_t>(g), static_cast<uint8_t>(b));
    }
}

World::World(int width, int height)
    : width_(width),
      height_(height),
      cells_(static_cast<size_t>(width) * height, Element::Empty),
      colors_(static_cast<size_t>(width) * height, 0xFF040508u),
      bgColors_(static_cast<size_t>(width) * height, 0xFF040508u),
      updated_(static_cast<size_t>(width) * height, 0),
      vx_(static_cast<size_t>(width) * height, 0),
      vy_(static_cast<size_t>(width) * height, 1),
      life_(static_cast<size_t>(width) * height, 0) {
    fillThemeSky();
}

void World::fillThemeSky() {
    for (int y = 0; y < height_; ++y) {
        for (int x = 0; x < width_; ++x) {
            bgColors_[index(x, y)] = makeThemeSkyColor(theme_, x, y, height_);
        }
    }
}

void World::setTheme(ThemeId theme) {
    theme_ = theme;
    fillThemeSky();
}

void World::addRestrictedZone(int x0, int y0, int x1, int y1) {
    RestrictedZone z{};
    z.x0 = std::clamp(std::min(x0, x1), 0, width_ - 1);
    z.y0 = std::clamp(std::min(y0, y1), 0, height_ - 1);
    z.x1 = std::clamp(std::max(x0, x1), 0, width_ - 1);
    z.y1 = std::clamp(std::max(y0, y1), 0, height_ - 1);
    restrictedZones_.push_back(z);
}

bool World::isRestricted(int x, int y) const {
    for (const auto& z : restrictedZones_) {
        if (x >= z.x0 && x <= z.x1 && y >= z.y0 && y <= z.y1) {
            return true;
        }
    }
    return false;
}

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
    std::fill(updated_.begin(), updated_.end(), 0);
    std::fill(vx_.begin(), vx_.end(), 0);
    std::fill(vy_.begin(), vy_.end(), 1);
    std::fill(life_.begin(), life_.end(), 0);
    restrictedZones_.clear();
    fillThemeSky();
    colors_ = bgColors_;
    particleCount_ = 0;
    coreTriggered_ = false;
    coreX_ = -1;
    coreY_ = -1;
    shakeIntensity_ = 0.0f;
    soundEvents_ = 0;
}

WorldSnapshot World::captureSnapshot() const {
    WorldSnapshot snap;
    snap.cells = cells_;
    snap.colors = colors_;
    snap.vx = vx_;
    snap.vy = vy_;
    snap.life = life_;
    snap.particleCount = particleCount_;
    snap.coreTriggered = coreTriggered_;
    snap.coreX = coreX_;
    snap.coreY = coreY_;
    return snap;
}

void World::restoreSnapshot(const WorldSnapshot& snap) {
    if (snap.cells.size() != cells_.size()) return;
    cells_ = snap.cells;
    colors_ = snap.colors;
    vx_ = snap.vx;
    vy_ = snap.vy;
    life_ = snap.life;
    particleCount_ = snap.particleCount;
    coreTriggered_ = snap.coreTriggered;
    coreX_ = snap.coreX;
    coreY_ = snap.coreY;
    shakeIntensity_ = 0.0f;
    std::fill(updated_.begin(), updated_.end(), 0);
}

void World::decayShake(float dt) {
    if (shakeIntensity_ > 0.0f) {
        shakeIntensity_ = std::max(0.0f, shakeIntensity_ - dt * 28.0f);
    }
}

void World::getShakeOffset(int& outX, int& outY) {
    if (shakeIntensity_ < 0.4f) {
        outX = 0;
        outY = 0;
        return;
    }
    int mag = static_cast<int>(std::lround(shakeIntensity_));
    if (mag < 1) {
        outX = 0;
        outY = 0;
        return;
    }
    outX = static_cast<int>(nextRand() % (mag * 2 + 1)) - mag;
    outY = static_cast<int>(nextRand() % (mag * 2 + 1)) - mag;
}

void World::setCell(int idx, Element e, uint8_t life, int8_t vx, int8_t vy) {
    if (cells_[idx] == Element::Empty && e != Element::Empty) {
        ++particleCount_;
    } else if (cells_[idx] != Element::Empty && e == Element::Empty) {
        --particleCount_;
    }
    int x = idx % width_;
    int y = idx / width_;
    cells_[idx] = e;
    colors_[idx] = (e == Element::Empty) ? bgColors_[idx] : makeTexturedColor(e, x, y, nextRand(), theme_);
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

void World::fillBgRect(int x0, int y0, int x1, int y1) {
    int minX = std::clamp(std::min(x0, x1), 0, width_ - 1);
    int maxX = std::clamp(std::max(x0, x1), 0, width_ - 1);
    int minY = std::clamp(std::min(y0, y1), 0, height_ - 1);
    int maxY = std::clamp(std::max(y0, y1), 0, height_ - 1);

    for (int y = minY; y <= maxY; ++y) {
        for (int x = minX; x <= maxX; ++x) {
            bgColors_[index(x, y)] = makeBunkerWallColor(theme_, x, y);
        }
    }
}

void World::fillRect(int x0, int y0, int x1, int y1, Element element, bool overwrite) {
    int minX = std::clamp(std::min(x0, x1), 0, width_ - 1);
    int maxX = std::clamp(std::max(x0, x1), 0, width_ - 1);
    int minY = std::clamp(std::min(y0, y1), 0, height_ - 1);
    int maxY = std::clamp(std::max(y0, y1), 0, height_ - 1);

    for (int y = minY; y <= maxY; ++y) {
        for (int x = minX; x <= maxX; ++x) {
            int idx = index(x, y);
            if (!overwrite && cells_[idx] != Element::Empty) continue;
            uint8_t initLife = (element == Element::Lava) ? 220 : 0;
            int8_t initVx = (nextRand() & 1) ? 1 : -1;
            setCell(idx, element, initLife, initVx, 1);
        }
    }
}

void World::fillCircleSolid(int cx, int cy, int radius, Element element, bool overwrite) {
    int r2 = radius * radius;
    for (int dy = -radius; dy <= radius; ++dy) {
        int y = cy + dy;
        if (y < 0 || y >= height_) continue;
        for (int dx = -radius; dx <= radius; ++dx) {
            if (dx * dx + dy * dy > r2) continue;
            int x = cx + dx;
            if (x < 0 || x >= width_) continue;
            int idx = index(x, y);
            if (!overwrite && cells_[idx] != Element::Empty) continue;
            uint8_t initLife = (element == Element::Lava) ? 220 : 0;
            setCell(idx, element, initLife, 0, 1);
        }
    }
}

void World::fillTriangle(int x0, int y0, int x1, int y1, int x2, int y2, Element element, bool overwrite) {
    int minX = std::clamp(std::min({ x0, x1, x2 }), 0, width_ - 1);
    int maxX = std::clamp(std::max({ x0, x1, x2 }), 0, width_ - 1);
    int minY = std::clamp(std::min({ y0, y1, y2 }), 0, height_ - 1);
    int maxY = std::clamp(std::max({ y0, y1, y2 }), 0, height_ - 1);

    auto edge = [](int ax, int ay, int bx, int by, int px, int py) {
        return (px - ax) * (by - ay) - (py - ay) * (bx - ax);
    };

    for (int y = minY; y <= maxY; ++y) {
        for (int x = minX; x <= maxX; ++x) {
            int e0 = edge(x0, y0, x1, y1, x, y);
            int e1 = edge(x1, y1, x2, y2, x, y);
            int e2 = edge(x2, y2, x0, y0, x, y);
            bool inside = ((e0 >= 0 && e1 >= 0 && e2 >= 0) || (e0 <= 0 && e1 <= 0 && e2 <= 0));
            if (!inside) continue;
            int idx = index(x, y);
            if (!overwrite && cells_[idx] != Element::Empty) continue;
            uint8_t initLife = (element == Element::Lava) ? 220 : 0;
            setCell(idx, element, initLife, 0, 1);
        }
    }
}

void World::placeCoreEmblem(int cx, int cy) {
    coreX_ = cx;
    coreY_ = cy;
    constexpr int kRadius = 18;
    const int r2 = kRadius * kRadius;

    for (int dy = -kRadius; dy <= kRadius; ++dy) {
        int y = cy + dy;
        if (y < 0 || y >= height_) continue;
        for (int dx = -kRadius; dx <= kRadius; ++dx) {
            int d2 = dx * dx + dy * dy;
            if (d2 > r2) continue;
            int x = cx + dx;
            if (x < 0 || x >= width_) continue;

            float dist = std::sqrt(static_cast<float>(d2));
            bool center = (dist <= 6.5f);
            bool outerRing = (dist >= 13.0f && dist <= 16.5f);
            bool spokeAxis = (std::abs(dx) <= 1 || std::abs(dy) <= 1);
            bool spokeDiag = (std::abs(std::abs(dx) - std::abs(dy)) <= 1);

            if (center || outerRing || spokeAxis || spokeDiag) {
                setCell(index(x, y), Element::Core, 0, 0, 0);
            }
        }
    }
}

int World::paintCircle(int cx, int cy, int radius, Element element, int maxPixels) {
    if (maxPixels == 0) return 0;

    int placed = 0;
    const int r2 = radius * radius;
    const int skipChance = (element == Element::Sand || element == Element::Gunpowder) ? 45 :
                           (element == Element::Water || element == Element::Acid || element == Element::Oil) ? 18 :
                           (element == Element::Fire) ? 30 : 0;

    for (int dy = -radius; dy <= radius; ++dy) {
        for (int dx = -radius; dx <= radius; ++dx) {
            if (maxPixels >= 0 && placed >= maxPixels) return placed;
            if (dx * dx + dy * dy > r2) continue;

            int x = cx + dx;
            int y = cy + dy;
            if (!inBounds(x, y)) continue;
            if (isRestricted(x, y)) continue; // Anti-cheat shield clip

            if (skipChance > 0 && radius > 2 && static_cast<int>(nextRand() % 100) < skipChance) {
                continue;
            }

            int idx = index(x, y);
            if (element == Element::Empty) {
                if (cells_[idx] != Element::Empty && cells_[idx] != Element::Core && cells_[idx] != Element::Armor) {
                    clearCell(idx);
                    ++placed;
                }
            } else if (cells_[idx] == Element::Empty || isGas(cells_[idx])) {
                int8_t initVx = (nextRand() & 1) ? 1 : -1;
                uint8_t initLife = (element == Element::Fire) ? static_cast<uint8_t>(28 + (nextRand() % 28)) :
                                   (element == Element::Lava) ? static_cast<uint8_t>(220) : 0;
                setCell(idx, element, initLife, initVx, 2);
                ++placed;
            }
        }
    }
    if (placed > 0 && element == Element::Fire) soundEvents_ |= SoundFire;
    return placed;
}

int World::paintLine(int x0, int y0, int x1, int y1, int radius, Element element, int maxPixels) {
    if (maxPixels == 0) return 0;

    int dx = std::abs(x1 - x0);
    int dy = std::abs(y1 - y0);
    int steps = std::max(dx, dy);

    if (steps == 0) {
        return paintCircle(x0, y0, radius, element, maxPixels);
    }

    int totalPlaced = 0;
    for (int i = 0; i <= steps; ++i) {
        int remaining = (maxPixels < 0) ? -1 : (maxPixels - totalPlaced);
        if (remaining == 0) break;
        float t = static_cast<float>(i) / static_cast<float>(steps);
        int x = static_cast<int>(std::lround(x0 + (x1 - x0) * t));
        int y = static_cast<int>(std::lround(y0 + (y1 - y0) * t));
        totalPlaced += paintCircle(x, y, radius, element, remaining);
    }
    return totalPlaced;
}

void World::applyVortex(int cx, int cy, int radius) {
    const int pullR = std::max(30, radius * 2 + 22);
    const int r2 = pullR * pullR;

    for (int dy = -pullR; dy <= pullR; ++dy) {
        int y = cy + dy;
        if (y < 0 || y >= height_) continue;
        for (int dx = -pullR; dx <= pullR; ++dx) {
            int d2 = dx * dx + dy * dy;
            if (d2 > r2 || d2 < 9) continue;
            int x = cx + dx;
            if (x < 0 || x >= width_) continue;
            if (isRestricted(x, y)) continue;

            int idx = index(x, y);
            if (!isMovableByForce(cells_[idx])) continue;
            if ((nextRand() % 100) < 32) continue;

            float dist = std::sqrt(static_cast<float>(d2));
            float nx = static_cast<float>(dx) / dist;
            float ny = static_cast<float>(dy) / dist;

            float swirlX = -ny * 4.0f - nx * 1.5f;
            float swirlY =  nx * 4.0f - ny * 1.5f;

            int tx = x + static_cast<int>(std::lround(swirlX));
            int ty = y + static_cast<int>(std::lround(swirlY));
            if (!inBounds(tx, ty) || isRestricted(tx, ty)) continue;

            int tIdx = index(tx, ty);
            if (cells_[tIdx] == Element::Empty || isGas(cells_[tIdx])) {
                swapCells(idx, tIdx);
            }
        }
    }
}

void World::energizeMetal(int x, int y) {
    if (!inBounds(x, y)) return;
    int idx = index(x, y);
    if (cells_[idx] == Element::Metal && life_[idx] == 0) {
        setCell(idx, Element::Charge, 3, 0, 0);
    }
}

void World::triggerCoreVictory(int cx, int cy) {
    if (coreTriggered_) return;
    coreTriggered_ = true;
    shakeIntensity_ = std::max(shakeIntensity_, 9.0f);
    soundEvents_ |= SoundWin;

    for (int i = 0; i < 120; ++i) {
        int sx = cx + static_cast<int>(nextRand() % 29) - 14;
        int sy = cy + static_cast<int>(nextRand() % 29) - 14;
        if (!inBounds(sx, sy)) continue;
        int sIdx = index(sx, sy);
        if (cells_[sIdx] == Element::Empty || isGas(cells_[sIdx]) || cells_[sIdx] == Element::Core) {
            int8_t svx = static_cast<int8_t>((nextRand() % 15) - 7);
            int8_t svy = static_cast<int8_t>(-2 - (nextRand() % 8));
            setCell(sIdx, Element::Spark, static_cast<uint8_t>(38 + (nextRand() % 38)), svx, svy);
            colors_[sIdx] = PixelBuffer::packColor(255, 224, 92);
        }
    }
}

bool World::castLightning(int startX, int startY) {
    if (!inBounds(startX, startY) || isRestricted(startX, startY)) {
        return false; // Shield blocks direct zap (does not waste budget)
    }

    shakeIntensity_ = std::max(shakeIntensity_, 3.5f);
    soundEvents_ |= SoundZap;
    int bolts = 2;
    for (int b = 0; b < bolts; ++b) {
        int x = startX + static_cast<int>(nextRand() % 7) - 3;
        int y = startY;
        int drift = static_cast<int>(nextRand() % 3) - 1;
        int maxSteps = 140 + static_cast<int>(nextRand() % 60);

        for (int step = 0; step < maxSteps; ++step) {
            if (!inBounds(x, y)) break;
            // Air-bolt cannot pierce into a shielded zone from above
            if (isRestricted(x, y)) {
                break;
            }

            int idx = index(x, y);
            Element hit = cells_[idx];

            if (hit == Element::Empty || isGas(hit)) {
                setCell(idx, Element::Spark, static_cast<uint8_t>(6 + (nextRand() % 6)), 0, 0);
                colors_[idx] = PixelBuffer::packColor(175, 245, 255);
            } else if (hit == Element::Metal) {
                energizeMetal(x, y);
                break;
            } else if (hit == Element::Core) {
                triggerCoreVictory(x, y);
                break;
            } else if (hit == Element::Gunpowder) {
                explode(x, y, 20);
                break;
            } else if (hit == Element::Wood || hit == Element::Vine || hit == Element::Oil) {
                setCell(idx, Element::Fire, 65, 0, -1);
                break;
            } else if (hit == Element::Water) {
                setCell(idx, Element::Smoke, 45, 0, -1);
                if ((nextRand() % 100) < 35) break;
            } else if (hit == Element::Sand) {
                setCell(idx, Element::Stone, 0, 0, 0);
                break;
            } else {
                // Armor, Stone, Lava: bounce harmless sparks
                for (int s = 0; s < 5; ++s) {
                    int sx = x + static_cast<int>(nextRand() % 5) - 2;
                    int sy = y - 1 - static_cast<int>(nextRand() % 3);
                    if (inBounds(sx, sy) && !isRestricted(sx, sy) && cells_[index(sx, sy)] == Element::Empty) {
                        int8_t svx = static_cast<int8_t>((nextRand() % 9) - 4);
                        int8_t svy = static_cast<int8_t>(-2 - (nextRand() % 4));
                        setCell(index(sx, sy), Element::Spark, 16, svx, svy);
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
    return true;
}

void World::explode(int cx, int cy, int radius) {
    shakeIntensity_ = std::min(12.0f, std::max(shakeIntensity_, radius * 0.36f));
    soundEvents_ |= SoundBoom;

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

            if (e == Element::Core) {
                triggerCoreVictory(x, y);
                continue;
            }
            if (e == Element::Armor || e == Element::Metal || e == Element::WaterTap || e == Element::LavaTap) continue;
            if (e == Element::Stone && d2 > innerR2) continue;

            if (e == Element::Gunpowder && (dx != 0 || dy != 0) && (nextRand() % 100) < 38) {
                setCell(idx, Element::Fire, 35, 0, -1);
                continue;
            }

            uint32_t roll = nextRand() % 100;
            if (d2 <= innerR2) {
                if (roll < 78) {
                    setCell(idx, Element::Fire, static_cast<uint8_t>(24 + (nextRand() % 28)), 0, -1);
                } else {
                    clearCell(idx);
                }
            } else {
                if (roll < 20) {
                    int8_t svx = static_cast<int8_t>(std::clamp(dx / 2 + static_cast<int>(nextRand() % 5) - 2, -9, 9));
                    int8_t svy = static_cast<int8_t>(std::clamp(dy / 2 - 4, -9, 6));
                    setCell(idx, Element::Spark, static_cast<uint8_t>(26 + (nextRand() % 32)), svx, svy);
                } else if (roll < 44) {
                    setCell(idx, Element::Fire, static_cast<uint8_t>(18 + (nextRand() % 22)), 0, -1);
                } else if (roll < 68) {
                    setCell(idx, Element::Smoke, static_cast<uint8_t>(48 + (nextRand() % 48)), 0, -1);
                } else {
                    clearCell(idx);
                }
            }
        }
    }

    // Physical shockwave fling
    const int shockR = radius + 14;
    const int shockR2 = shockR * shockR;
    for (int dy = -shockR; dy <= shockR; ++dy) {
        int y = cy + dy;
        if (y < 0 || y >= height_) continue;
        for (int dx = -shockR; dx <= shockR; ++dx) {
            int d2 = dx * dx + dy * dy;
            if (d2 <= r2 || d2 > shockR2) continue;
            int x = cx + dx;
            if (x < 0 || x >= width_) continue;

            int idx = index(x, y);
            if (!isMovableByForce(cells_[idx])) continue;
            if ((nextRand() % 100) < 55) continue;

            float dist = std::sqrt(static_cast<float>(d2));
            int tx = x + static_cast<int>(std::lround((dx / dist) * 6.0f));
            int ty = y + static_cast<int>(std::lround((dy / dist) * 6.0f - 2.5f));
            if (inBounds(tx, ty) && cells_[index(tx, ty)] == Element::Empty) {
                swapCells(idx, index(tx, ty));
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
                case Element::Oil:       updateOil(x, y);       break;
                case Element::Vine:      updateVine(x, y);      break;
                case Element::Acid:      updateAcid(x, y);      break;
                case Element::Lava:      updateLava(x, y);      break;
                case Element::Fire:      updateFire(x, y);      break;
                case Element::Smoke:     updateSmoke(x, y);     break;
                case Element::Spark:     updateSpark(x, y);     break;
                case Element::Metal:     updateMetal(x, y);     break;
                case Element::Stone:     updateStone(x, y);     break;
                case Element::Charge:    updateCharge(x, y);    break;
                case Element::Core:      updateCore(x, y);      break;
                case Element::WaterTap:  updateWaterTap(x, y);  break;
                case Element::LavaTap:   updateLavaTap(x, y);   break;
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
            explode(x, y, 18 + static_cast<int>(nextRand() % 5));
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
        return target == Element::Empty || isGas(target) || target == Element::Oil;
    };

    bool downEmpty = (y + 1 < height_) && canFlowInto(cells_[index(x, y + 1)]);
    bool downLeftEmpty = (y + 1 < height_) && (x > 0) && canFlowInto(cells_[index(x - 1, y + 1)]);
    bool downRightEmpty = (y + 1 < height_) && (x + 1 < width_) && canFlowInto(cells_[index(x + 1, y + 1)]);
    bool leftEmpty = (x > 0) && (cells_[index(x - 1, y)] == Element::Empty || isGas(cells_[index(x - 1, y)]));
    bool rightEmpty = (x + 1 < width_) && (cells_[index(x + 1, y)] == Element::Empty || isGas(cells_[index(x + 1, y)]));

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

    auto canSlideInto = [](Element target) {
        return target == Element::Empty || isGas(target);
    };

    for (int attempt = 0; attempt < 2; ++attempt) {
        int stepDir = (attempt == 0) ? d : -d;
        int bestX = curX;

        for (int dist = 1; dist <= 12; ++dist) {
            int nx = curX + stepDir * dist;
            if (!inBounds(nx, curY) || !canSlideInto(cells_[index(nx, curY)])) break;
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

void World::updateOil(int x, int y) {
    int idx = index(x, y);

    const int nxOff[4] = { 0, 0, -1, 1 };
    const int nyOff[4] = { -1, 1, 0, 0 };
    for (int k = 0; k < 4; ++k) {
        int nx = x + nxOff[k];
        int ny = y + nyOff[k];
        if (!inBounds(nx, ny)) continue;
        Element ne = cells_[index(nx, ny)];
        if (ne == Element::Fire || ne == Element::Lava || ne == Element::Spark || ne == Element::Charge) {
            setCell(idx, Element::Fire, static_cast<uint8_t>(52 + (nextRand() % 30)), 0, -1);
            if (y > 0 && cells_[index(x, y - 1)] == Element::Empty) {
                setCell(index(x, y - 1), Element::Fire, 36, 0, -1);
            }
            return;
        }
    }

    if (y > 0 && cells_[index(x, y - 1)] == Element::Water) {
        swapCells(idx, index(x, y - 1));
        return;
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
        for (int dist = 1; dist <= 14; ++dist) {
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

void World::updateVine(int x, int y) {
    int idx = index(x, y);
    const int nxOff[4] = { 0, 0, -1, 1 };
    const int nyOff[4] = { -1, 1, 0, 0 };

    for (int k = 0; k < 4; ++k) {
        int nx = x + nxOff[k];
        int ny = y + nyOff[k];
        if (!inBounds(nx, ny)) continue;
        int nIdx = index(nx, ny);
        Element ne = cells_[nIdx];

        if (ne == Element::Fire || ne == Element::Lava || ne == Element::Spark) {
            if ((nextRand() % 100) < 30) {
                setCell(idx, Element::Fire, static_cast<uint8_t>(48 + (nextRand() % 30)), 0, -1);
                return;
            }
        } else if (ne == Element::Water) {
            if ((nextRand() % 100) < 9) {
                setCell(nIdx, Element::Vine, 0, 0, 0);
                int gx = x + static_cast<int>(nextRand() % 3) - 1;
                int gy = y + ((nextRand() % 100) < 75 ? -1 : 0);
                if (inBounds(gx, gy) && cells_[index(gx, gy)] == Element::Empty) {
                    setCell(index(gx, gy), Element::Vine, 0, 0, 0);
                }
                return;
            }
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

        if (target == Element::Core) {
            triggerCoreVictory(nx, ny);
            return;
        } else if (target == Element::Armor) {
            continue; // Armor is 100% acid-proof
        } else if (target == Element::Water) {
            if ((nextRand() % 100) < 25) {
                setCell(idx, Element::Water, 0, 0, 1);
                return;
            }
        } else if (target == Element::Wood || target == Element::Gunpowder || target == Element::Vine ||
                   target == Element::Sand || target == Element::Stone || target == Element::Metal) {
            uint32_t meltChance = (target == Element::Metal) ? 2 :
                                  (target == Element::Stone) ? 6 : 16;
            if ((nextRand() % 100) < meltChance) {
                soundEvents_ |= SoundSizzle;
                setCell(nIdx, Element::Smoke, 35, 0, -1);
                colors_[nIdx] = PixelBuffer::packColor(90, 215, 112);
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

        if (ne == Element::Core) {
            triggerCoreVictory(nx, ny);
            return;
        } else if (ne == Element::Water) {
            touchedWater = true;
            soundEvents_ |= SoundSizzle;
            if ((nextRand() % 100) < 45) {
                setCell(nIdx, Element::Smoke, 55, 0, -1);
                colors_[nIdx] = PixelBuffer::packColor(210, 220, 230);
            }
            heat = std::max(0, heat - 60);
        } else if (ne == Element::Lava) {
            int otherHeat = (life_[nIdx] == 0) ? 220 : static_cast<int>(life_[nIdx]);
            int avg = (heat + otherHeat) / 2;
            heat = avg;
            life_[nIdx] = static_cast<uint8_t>(std::clamp(avg, 1, 255));
        } else if (ne == Element::Gunpowder) {
            explode(nx, ny, 18);
            return;
        } else if (ne == Element::Oil) {
            setCell(nIdx, Element::Fire, 65, 0, -1);
        } else if ((ne == Element::Wood || ne == Element::Vine) && (nextRand() % 100) < 15) {
            setCell(nIdx, Element::Fire, 60, 0, -1);
        }
    }

    if (heat <= 45) {
        uint8_t stoneState = touchedWater ? 90 : 140;
        setCell(idx, Element::Stone, stoneState, 0, 0);
        return;
    }

    life_[idx] = static_cast<uint8_t>(std::clamp(heat, 1, 255));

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
    if (life_[idx] > 28 && (nextRand() % 220) == 0) soundEvents_ |= SoundFire;

    uint8_t l = life_[idx];
    if (l > 35) {
        colors_[idx] = PixelBuffer::packColor(255, 238, 138);
    } else if (l > 16) {
        colors_[idx] = PixelBuffer::packColor(255, static_cast<uint8_t>(88 + l * 4), 20);
    } else {
        colors_[idx] = PixelBuffer::packColor(static_cast<uint8_t>(145 + l * 6), 28, 10);
    }

    const int nxOff[4] = { 0, 0, -1, 1 };
    const int nyOff[4] = { -1, 1, 0, 0 };
    for (int k = 0; k < 4; ++k) {
        int nx = x + nxOff[k];
        int ny = y + nyOff[k];
        if (!inBounds(nx, ny)) continue;
        int nIdx = index(nx, ny);
        Element ne = cells_[nIdx];

        if (ne == Element::Core) {
            triggerCoreVictory(nx, ny);
            return;
        } else if (ne == Element::Gunpowder) {
            explode(nx, ny, 18 + static_cast<int>(nextRand() % 5));
            return;
        } else if (ne == Element::Oil) {
            setCell(nIdx, Element::Fire, static_cast<uint8_t>(55 + (nextRand() % 28)), 0, -1);
        } else if (ne == Element::Vine && (nextRand() % 100) < 25) {
            setCell(nIdx, Element::Fire, static_cast<uint8_t>(50 + (nextRand() % 25)), 0, -1);
        } else if (ne == Element::Wood && (nextRand() % 100) < 6) {
            setCell(nIdx, Element::Fire, static_cast<uint8_t>(60 + (nextRand() % 35)), 0, -1);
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

    uint8_t shade = static_cast<uint8_t>(26 + std::min<int>(58, life_[idx]));
    colors_[idx] = PixelBuffer::packColor(shade, shade, static_cast<uint8_t>(shade + 5));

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
    } else if (target == Element::Core) {
        triggerCoreVictory(nx, ny);
        clearCell(idx);
    } else if (target == Element::Gunpowder) {
        explode(nx, ny, 18);
    } else if (target == Element::Wood || target == Element::Oil || target == Element::Vine) {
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
    if (state == 0) return;

    const int nxOff[4] = { 0, 0, -1, 1 };
    const int nyOff[4] = { -1, 1, 0, 0 };

    if (state > 100) {
        for (int k = 0; k < 4; ++k) {
            int nx = x + nxOff[k];
            int ny = y + nyOff[k];
            if (!inBounds(nx, ny)) continue;

            int nIdx = index(nx, ny);
            Element ne = cells_[nIdx];

            if (ne == Element::Water) {
                if ((nextRand() % 100) < 35) {
                    setCell(nIdx, Element::Smoke, 50, 0, -1);
                    colors_[nIdx] = PixelBuffer::packColor(210, 220, 230);
                }
                life_[idx] = 90;
                updated_[idx] = tick_;
                return;
            } else if (ne == Element::Stone && life_[nIdx] >= 1 && life_[nIdx] <= 100) {
                std::swap(life_[idx], life_[nIdx]);
                updated_[idx] = tick_;
                updated_[nIdx] = tick_;
                return;
            }
        }

        if ((tick_ & 7) == 0) {
            if (life_[idx] <= 102) {
                life_[idx] = 0;
            } else {
                --life_[idx];
            }
        }
    } else {
        for (int k = 0; k < 4; ++k) {
            int nx = x + nxOff[k];
            int ny = y + nyOff[k];
            if (!inBounds(nx, ny)) continue;

            int nIdx = index(nx, ny);
            Element ne = cells_[nIdx];

            if (ne == Element::Lava) {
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

            if (ne == Element::Core) {
                triggerCoreVictory(nx, ny);
            } else if (ne == Element::Metal && life_[nIdx] == 0) {
                setCell(nIdx, Element::Charge, 3, 0, 0);
            } else if (ne == Element::Gunpowder) {
                explode(nx, ny, 18);
            } else if ((ne == Element::Wood || ne == Element::Oil || ne == Element::Vine) && (nextRand() % 100) < 25) {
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

void World::updateCore(int x, int y) {
    int idx = index(x, y);

    if (coreX_ >= 0) {
        int dx = x - coreX_;
        int dy = y - coreY_;
        float dist = std::sqrt(static_cast<float>(dx * dx + dy * dy));
        float wave = std::sin(tick_ * 0.14f - dist * 0.42f);

        if (dist <= 4.0f) {
            colors_[idx] = PixelBuffer::packColor(
                255,
                clampU8(242 + static_cast<int>(wave * 12)),
                clampU8(178 + static_cast<int>(wave * 40))
            );
        } else if (dist >= 13.0f) {
            colors_[idx] = PixelBuffer::packColor(
                clampU8(224 + static_cast<int>(wave * 24)),
                clampU8(176 + static_cast<int>(wave * 24)),
                clampU8(42 + static_cast<int>(wave * 18))
            );
        } else {
            colors_[idx] = PixelBuffer::packColor(
                255,
                clampU8(204 + static_cast<int>(wave * 32)),
                clampU8(74 + static_cast<int>(wave * 28))
            );
        }
    } else {
        int pulse = static_cast<int>(std::sin((tick_ + x + y) * 0.14f) * 25.0f);
        colors_[idx] = PixelBuffer::packColor(255, clampU8(205 + pulse), clampU8(65 + pulse / 2));
    }

    if (coreTriggered_) return;

    const int nxOff[4] = { 0, 0, -1, 1 };
    const int nyOff[4] = { -1, 1, 0, 0 };
    for (int k = 0; k < 4; ++k) {
        int nx = x + nxOff[k];
        int ny = y + nyOff[k];
        if (!inBounds(nx, ny)) continue;
        Element ne = cells_[index(nx, ny)];
        if (ne == Element::Fire || ne == Element::Lava || ne == Element::Spark ||
            ne == Element::Charge || ne == Element::Acid) {
            triggerCoreVictory(x, y);
            return;
        }
    }
}

void World::updateWaterTap(int x, int y) {
    if ((tick_ & 1) != 0) return;
    if (y + 1 < height_ && cells_[index(x, y + 1)] == Element::Empty && (nextRand() % 100) < 65) {
        int8_t d = (nextRand() & 1) ? 1 : -1;
        setCell(index(x, y + 1), Element::Water, 0, d, 2);
    }
}

void World::updateLavaTap(int x, int y) {
    if ((tick_ & 3) != 0) return;
    // If open below (pipe nozzle), drip downward; if open above (volcano crater), erupt upward
    if (y + 1 < height_ && cells_[index(x, y + 1)] == Element::Empty && (nextRand() % 100) < 42) {
        int8_t d = (nextRand() & 1) ? 1 : -1;
        setCell(index(x, y + 1), Element::Lava, 235, d, 1);
    } else if (y > 0 && cells_[index(x, y - 1)] == Element::Empty && (nextRand() % 100) < 42) {
        int8_t d = (nextRand() & 1) ? 1 : -1;
        setCell(index(x, y - 1), Element::Lava, 235, d, 1);
        if (y > 2 && cells_[index(x, y - 2)] == Element::Empty && (nextRand() % 100) < 35) {
            setCell(index(x, y - 2), Element::Spark, 24, static_cast<int8_t>((nextRand() % 7) - 3), -5);
        }
    }
}

void World::render(PixelBuffer& buffer) const {
    const size_t n = cells_.size();
    for (size_t i = 0; i < n; ++i) {
        buffer.pixels[i] = (cells_[i] == Element::Empty) ? bgColors_[i] : colors_[i];
    }

    // Subtle translucent security field over anti-cheat Restricted Zones
    for (const auto& z : restrictedZones_) {
        for (int y = z.y0; y <= z.y1; ++y) {
            for (int x = z.x0; x <= z.x1; ++x) {
                bool onBorder = (x == z.x0 || x == z.x1 || y == z.y0 || y == z.y1);
                if (onBorder) {
                    if (((x + y) & 7) < 4) {
                        tintPixel(buffer.pixels[index(x, y)], 125, 28, 32);
                    }
                } else if (cells_[index(x, y)] == Element::Empty && ((x + y) % 14) == 0) {
                    tintPixel(buffer.pixels[index(x, y)], 20, 4, 6);
                }
            }
        }
    }

    for (int y = 0; y < height_; ++y) {
        for (int x = (y & 1); x < width_; x += 2) {
            Element e = cells_[index(x, y)];
            if (e == Element::Fire) {
                addGlow(buffer, x, y, 4, 72, 28, 5);
            } else if (e == Element::Lava) {
                addGlow(buffer, x, y, 3, 62, 18, 3);
            } else if (e == Element::Spark || e == Element::Charge) {
                addGlow(buffer, x, y, 4, 42, 74, 100);
            } else if (e == Element::Acid) {
                addGlow(buffer, x, y, 2, 12, 58, 18);
            } else if (e == Element::Core) {
                addGlow(buffer, x, y, 6, 76, 58, 14);
            }
        }
    }
}
