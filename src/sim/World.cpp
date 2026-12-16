#include "sim/World.hpp"
#include <algorithm>
#include <cmath>

World::World(int width, int height)
    : width_(width),
      height_(height),
      cells_(static_cast<size_t>(width) * height, Element::Empty),
      colors_(static_cast<size_t>(width) * height, PixelBuffer::packColor(3, 3, 3)),
      updated_(static_cast<size_t>(width) * height, 0),
      vy_(static_cast<size_t>(width) * height, 1),
      dir_(static_cast<size_t>(width) * height, 1) {}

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
    std::fill(colors_.begin(), colors_.end(), PixelBuffer::packColor(3, 3, 3));
    std::fill(updated_.begin(), updated_.end(), 0);
    std::fill(vy_.begin(), vy_.end(), 1);
    std::fill(dir_.begin(), dir_.end(), 1);
    particleCount_ = 0;
}

void World::swapCells(int idxA, int idxB) {
    std::swap(cells_[idxA], cells_[idxB]);
    std::swap(colors_[idxA], colors_[idxB]);
    std::swap(vy_[idxA], vy_[idxB]);
    std::swap(dir_[idxA], dir_[idxB]);
    updated_[idxA] = tick_;
    updated_[idxB] = tick_;
}

void World::paintCircle(int cx, int cy, int radius, Element element) {
    const int r2 = radius * radius;
    const int skipChance = (element == Element::Sand)  ? 45 :
                           (element == Element::Water) ? 18 : 0;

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
                    cells_[idx] = Element::Empty;
                    colors_[idx] = PixelBuffer::packColor(3, 3, 3);
                    vy_[idx] = 1;
                    dir_[idx] = 1;
                    --particleCount_;
                }
            } else if (cells_[idx] == Element::Empty) {
                cells_[idx] = element;
                colors_[idx] = makeParticleColor(element, nextRand());
                vy_[idx] = 2;
                dir_[idx] = (nextRand() & 1) ? 1 : -1;
                ++particleCount_;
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

            Element e = cells_[idx];
            if (e == Element::Sand) {
                updateSand(x, y);
            } else if (e == Element::Water) {
                updateWater(x, y);
            }
        }
    }
}

void World::updateSand(int x, int y) {
    if (y + 1 >= height_) return;
    int idx = index(x, y);

    auto canDisplace = [](Element target) {
        return target == Element::Empty || target == Element::Water;
    };

    // Fast exit if sand is completely supported underneath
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

        vy_[curIdx] = static_cast<uint8_t>(speed);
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

    // Fast exit: if boxed in on bottom, diagonals, and sides, do nothing
    bool downEmpty = (y + 1 < height_) && (cells_[index(x, y + 1)] == Element::Empty);
    bool downLeftEmpty = (y + 1 < height_) && (x > 0) && (cells_[index(x - 1, y + 1)] == Element::Empty);
    bool downRightEmpty = (y + 1 < height_) && (x + 1 < width_) && (cells_[index(x + 1, y + 1)] == Element::Empty);
    bool leftEmpty = (x > 0) && (cells_[index(x - 1, y)] == Element::Empty);
    bool rightEmpty = (x + 1 < width_) && (cells_[index(x + 1, y)] == Element::Empty);

    if (!downEmpty && !downLeftEmpty && !downRightEmpty && !leftEmpty && !rightEmpty) {
        vy_[idx] = 1;
        return;
    }

    // 1. Fall straight down with gravity
    int speed = std::min<int>(6, vy_[idx] + 1);
    int curX = x;
    int curY = y;
    int curIdx = idx;
    bool fell = false;

    for (int s = 0; s < speed; ++s) {
        if (curY + 1 >= height_) break;
        int below = index(curX, curY + 1);
        if (cells_[below] != Element::Empty) break;

        vy_[curIdx] = static_cast<uint8_t>(speed);
        swapCells(curIdx, below);
        curY += 1;
        curIdx = below;
        fell = true;
    }

    if (fell) return;
    vy_[curIdx] = 1;

    // 2. Slide diagonally down in current flow direction first
    int d = (dir_[curIdx] >= 0) ? 1 : -1;
    if (curY + 1 < height_) {
        int xA = curX + d;
        int xB = curX - d;

        if (inBounds(xA, curY + 1) && cells_[index(xA, curY + 1)] == Element::Empty) {
            dir_[curIdx] = static_cast<int8_t>(d);
            swapCells(curIdx, index(xA, curY + 1));
            return;
        }
        if (inBounds(xB, curY + 1) && cells_[index(xB, curY + 1)] == Element::Empty) {
            dir_[curIdx] = static_cast<int8_t>(-d);
            swapCells(curIdx, index(xB, curY + 1));
            return;
        }
    }

    // 3. Glide smoothly across the surface in the same direction (up to 12 px)
    // Stops immediately if it reaches a ledge where it can drop down
    for (int attempt = 0; attempt < 2; ++attempt) {
        int stepDir = (attempt == 0) ? d : -d;
        int bestX = curX;

        for (int dist = 1; dist <= 12; ++dist) {
            int nx = curX + stepDir * dist;
            if (!inBounds(nx, curY) || cells_[index(nx, curY)] != Element::Empty) break;
            bestX = nx;
            if (curY + 1 < height_ && cells_[index(nx, curY + 1)] == Element::Empty) {
                break; // Found a drop-off edge, pour down here
            }
        }

        if (bestX != curX) {
            dir_[curIdx] = static_cast<int8_t>(stepDir);
            swapCells(curIdx, index(bestX, curY));
            return;
        }
    }
}

void World::render(PixelBuffer& buffer) const {
    buffer.pixels = colors_;
}
