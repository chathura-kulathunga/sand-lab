#pragma once

#include <array>
#include <string>
#include <vector>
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

struct LevelOp {
    enum class Kind : uint8_t {
        BgRect,
        Rect,
        Circle,
        Triangle,
        Slope,
        Core,
        Shield
    };

    Kind kind = Kind::Rect;
    int a = 0, b = 0, c = 0, d = 0, e = 0, f = 0, g = 0;
    Element elem = Element::Stone;
};

struct PuzzleLevelInfo {
    int id = 1;
    ThemeId theme = ThemeId::ObsidianVault;
    std::string chapter = "CH 1 // CUSTOM";
    std::string title = "UNTITLED";
    std::string objective = "Trigger the Gold Core.";
    std::string hint = "Use physics reactions to reach the core.";
    BrushTool defaultTool = BrushTool::Stone;
    std::array<int, kBrushToolCount + 1> budgets{};
    std::vector<LevelOp> ops;
};

void initLevels();
int getPuzzleCount();
const PuzzleLevelInfo& getPuzzleInfo(int levelIndex);
void loadPuzzleLevel(World& world, int levelIndex);
bool exportBuiltinLevelsToFolder();
bool isUsingExternalLevels();
void loadSandboxPreset(World& world, SandboxPreset preset);
