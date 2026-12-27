#pragma once

#include <array>
#include "sim/Elements.hpp"
#include "sim/World.hpp"

enum class GameMode : uint8_t {
    Sandbox = 0,
    Puzzle  = 1
};

enum class SandboxPreset : uint8_t {
    VolcanoVsDam   = 0,
    FortressBreach = 1,
    AcidVinesLab   = 2,
    BlankCanvas    = 3
};

struct PuzzleLevelInfo {
    int id;
    ThemeId theme;
    const char* chapter;
    const char* title;
    const char* objective;
    const char* hint;
    BrushTool defaultTool;
    std::array<int, kBrushToolCount + 1> budgets; // 0 = locked, -1 = infinite, >0 = budget
};

constexpr int kPuzzleCount = 15;

const PuzzleLevelInfo& getPuzzleInfo(int levelIndex);
void loadPuzzleLevel(World& world, int levelIndex);
void loadSandboxPreset(World& world, SandboxPreset preset);
