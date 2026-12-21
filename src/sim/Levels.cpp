#include "sim/Levels.hpp"
#include <algorithm>

namespace {
    std::array<int, kBrushToolCount + 1> makeBudget(std::initializer_list<std::pair<BrushTool, int>> items) {
        std::array<int, kBrushToolCount + 1> b{};
        b.fill(0);
        for (const auto& [tool, amount] : items) {
            b[static_cast<size_t>(tool)] = amount;
        }
        return b;
    }

    void drawCoreEmblem(World& w, int cx, int cy) {
        // Golden target core block (26x26)
        w.fillRect(cx - 13, cy - 13, cx + 13, cy + 13, Element::Core);
        w.fillCircleSolid(cx, cy, 5, Element::Core);
    }
}

const PuzzleLevelInfo& getPuzzleInfo(int levelIndex) {
    static const std::array<PuzzleLevelInfo, kPuzzleCount> kLevels = {{
        {
            1,
            "LEVEL 01: THE FUSE",
            "Ignite the fuse to detonate the Gold Core inside the bunker.",
            "Select FIRE and drop a tiny flame on the brown wood fuse at the left ledge. Watch the chain reaction!",
            BrushTool::Fire,
            makeBudget({ { BrushTool::Fire, 450 } })
        },
        {
            2,
            "LEVEL 02: HIGH VOLTAGE",
            "Bridge the broken wire and send a Zap into the sealed metal vault.",
            "1) Select METAL and connect the gap in the upper wire. 2) Switch to ZAP and click the left metal antenna.",
            BrushTool::Metal,
            makeBudget({ { BrushTool::Metal, 1400 }, { BrushTool::Lightning, 12 } })
        },
        {
            3,
            "LEVEL 03: ACID MELT",
            "Melt the stone plug to drop molten lava onto the bunker's powder shaft.",
            "Pour ACID into the small catch pocket right next to the left wall of the lava tank. It will eat through and drop lava straight down!",
            BrushTool::Acid,
            makeBudget({ { BrushTool::Acid, 1600 } })
        },
        {
            4,
            "LEVEL 04: BURNING BRIDGE",
            "Cross the water moat under the metal roof to ignite the vault on the right.",
            "Remember: OIL floats on WATER! Pour Oil on the left side of the water until it spreads right under the roof, then light it with FIRE.",
            BrushTool::Oil,
            makeBudget({ { BrushTool::Oil, 3200 }, { BrushTool::Fire, 350 } })
        },
        {
            5,
            "LEVEL 05: THE MASTER HEIST",
            "Lay an oil trail below, bridge the upper wire, and zap to trigger the lava breach.",
            "1) Pour OIL into the bottom-center channel first. 2) Connect the broken upper-left METAL wire. 3) ZAP the antenna to blast open the lava tank!",
            BrushTool::Oil,
            makeBudget({ { BrushTool::Oil, 3000 }, { BrushTool::Metal, 1400 }, { BrushTool::Lightning, 12 } })
        }
    }};

    int safeIdx = std::clamp(levelIndex, 0, kPuzzleCount - 1);
    return kLevels[safeIdx];
}

void loadPuzzleLevel(World& world, int levelIndex) {
    world.clear();

    switch (levelIndex) {
        case 0: {
            // LEVEL 01: THE FUSE
            // Stone bunker holding Core + Gunpowder
            world.fillRect(320, 260, 480, 395, Element::Stone);
            world.fillRect(334, 274, 466, 381, Element::Empty);

            // Shaft opening at top of bunker plugged by Wood
            world.fillRect(386, 258, 414, 276, Element::Wood);

            // Gunpowder chamber + Gold Core at bottom
            world.fillRect(336, 330, 464, 380, Element::Gunpowder);
            drawCoreEmblem(world, 400, 355);

            // Fuse bridge from left stone pedestal to the wooden hatch
            world.fillRect(210, 272, 320, 286, Element::Stone);
            world.fillRect(220, 263, 386, 271, Element::Wood);
            world.fillRect(290, 257, 384, 262, Element::Gunpowder);
            break;
        }

        case 1: {
            // LEVEL 02: HIGH VOLTAGE
            // Blast-proof sealed Metal vault
            world.fillRect(330, 255, 470, 390, Element::Metal);
            world.fillRect(344, 269, 456, 376, Element::Empty);

            // Gunpowder & Core inside
            world.fillRect(346, 315, 454, 375, Element::Gunpowder);
            drawCoreEmblem(world, 400, 345);

            // Left antenna wire (ends at x=290)
            world.fillRect(160, 175, 174, 215, Element::Metal);
            world.fillRect(160, 204, 290, 212, Element::Metal);

            // Gap from x=291..354 (player bridges with Metal)
            // Right wire continuing down into the vault's gunpowder
            world.fillRect(355, 204, 406, 212, Element::Metal);
            world.fillRect(396, 212, 404, 325, Element::Metal);

            // Stone shelf below gap to guide visually
            world.fillRect(275, 232, 370, 240, Element::Stone);
            break;
        }

        case 2: {
            // LEVEL 03: ACID MELT
            // Upper-right Stone tank holding Molten Lava
            world.fillRect(468, 115, 610, 214, Element::Stone);
            world.fillRect(478, 125, 598, 202, Element::Empty);
            world.fillRect(479, 145, 597, 201, Element::Lava);

            // Thin 9px Stone plug on left wall (x=468..477, y=170..202)
            // Acid catch trough right outside the left wall
            world.fillRect(422, 202, 478, 226, Element::Stone); // Thick floor under trough
            world.fillRect(422, 191, 429, 202, Element::Stone); // Low lip so acid pools against plug

            // Lower vault: Metal roof shields the Gold Core on the left so Acid can't cheat it
            world.fillRect(280, 285, 450, 400, Element::Stone);
            world.fillRect(294, 299, 436, 386, Element::Empty);
            world.fillRect(276, 276, 392, 292, Element::Metal); // Blast-proof roof over Core
            world.fillRect(393, 276, 438, 300, Element::Empty); // Open shaft right under Lava waterfall

            // Gunpowder spans from the open shaft all the way to the Core
            world.fillRect(296, 336, 434, 385, Element::Gunpowder);
            drawCoreEmblem(world, 332, 358);
            break;
        }

        case 3: {
            // LEVEL 04: BURNING BRIDGE
            // Wide Stone basin filled with Water
            world.fillRect(150, 275, 665, 390, Element::Stone);
            world.fillRect(164, 270, 565, 376, Element::Empty);
            world.fillRect(165, 295, 564, 375, Element::Water);

            // Metal roof prevents dropping Fire directly on the right-side vault
            world.fillRect(305, 232, 675, 248, Element::Metal);
            world.fillRect(652, 248, 668, 390, Element::Metal);

            // Right vault separated by a Wood bulkhead right at water surface (y=276..310)
            world.fillRect(565, 248, 578, 376, Element::Wood);
            world.fillRect(579, 249, 651, 376, Element::Empty);
            world.fillRect(579, 282, 651, 375, Element::Gunpowder);
            drawCoreEmblem(world, 616, 332);
            break;
        }

        case 4:
        default: {
            // LEVEL 05: THE MASTER HEIST
            // Stage 1: Upper-left Metal antenna + gap + Gunpowder breach charge
            world.fillRect(140, 120, 152, 156, Element::Metal);
            world.fillRect(140, 146, 224, 154, Element::Metal);
            // Gap x=225..274 for player's Metal wire
            world.fillRect(275, 146, 335, 154, Element::Metal);

            // Upper Lava reservoir sealed by a thin 7px Stone floor over the breach Gunpowder
            world.fillRect(320, 82, 465, 174, Element::Stone);
            world.fillRect(332, 92, 453, 158, Element::Empty);
            world.fillRect(333, 108, 452, 157, Element::Lava);
            // Thin 7px stone plug at y=159..165 right above breach charge
            world.fillRect(332, 166, 386, 186, Element::Empty);
            world.fillRect(334, 167, 382, 185, Element::Gunpowder);
            // Touch metal wire to breach gunpowder
            world.fillRect(330, 154, 338, 176, Element::Metal);

            // Chimney walls guiding dropped Lava straight into the lower Oil channel
            world.fillRect(318, 174, 330, 355, Element::Stone);
            world.fillRect(386, 174, 398, 295, Element::Stone);

            // Lower horizontal channel (player pours Oil here) under a Metal roof
            world.fillRect(318, 356, 625, 372, Element::Stone);
            world.fillRect(398, 282, 625, 296, Element::Metal);
            world.fillRect(612, 296, 626, 372, Element::Metal);

            // Right vault at end of channel: Wood door + Gunpowder + Gold Core
            world.fillRect(515, 297, 526, 355, Element::Wood);
            world.fillRect(527, 308, 611, 355, Element::Gunpowder);
            drawCoreEmblem(world, 570, 330);
            break;
        }
    }
}

void loadSandboxPreset(World& world, SandboxPreset preset) {
    world.clear();

    switch (preset) {
        case SandboxPreset::VolcanoVsDam: {
            // Left reservoir + thick Stone dam + Sandy seabed
            world.fillRect(0, 395, 799, 449, Element::Stone);
            world.fillRect(0, 365, 460, 394, Element::Sand);

            // Dam wall at x=210..248
            world.fillRect(210, 180, 248, 394, Element::Stone);
            // Deep water behind dam
            world.fillRect(0, 195, 209, 364, Element::Water);
            // Small spillway notch at top of dam so waterfall flows live
            world.fillRect(210, 180, 248, 194, Element::Empty);
            // Water tap keeping reservoir topped up
            world.fillRect(40, 150, 56, 156, Element::WaterTap);

            // Right Volcano mountain (triangular stone silhouette)
            world.fillTriangle(430, 395, 799, 395, 650, 145, Element::Stone);
            // Hollow crater throat
            world.fillRect(634, 138, 666, 215, Element::Empty);
            world.fillRect(636, 185, 664, 214, Element::Lava);
            // Erupting Lava emitters inside crater
            world.fillRect(640, 208, 660, 214, Element::LavaTap);
            break;
        }

        case SandboxPreset::FortressBreach: {
            // Ground
            world.fillRect(0, 395, 799, 449, Element::Stone);
            world.fillRect(0, 378, 799, 394, Element::Sand);

            // Multi-room Castle (Stone outer walls, Wood floors, Gunpowder vaults)
            world.fillRect(220, 190, 580, 378, Element::Stone);
            world.fillRect(236, 206, 564, 377, Element::Empty);

            // Floors & inner pillars
            world.fillRect(236, 290, 564, 302, Element::Wood);
            world.fillRect(394, 206, 406, 377, Element::Wood);

            // Gunpowder caches in all 4 rooms
            world.fillRect(255, 332, 340, 376, Element::Gunpowder);
            world.fillRect(460, 332, 545, 376, Element::Gunpowder);
            world.fillRect(265, 248, 345, 289, Element::Gunpowder);
            world.fillRect(455, 248, 535, 289, Element::Gunpowder);

            // Lightning rod running down the left tower into the bottom vault
            world.fillRect(195, 135, 203, 210, Element::Metal);
            world.fillRect(195, 206, 260, 212, Element::Metal);
            world.fillRect(252, 212, 258, 255, Element::Metal);

            // Oil pool moat in front of castle
            world.fillRect(70, 372, 219, 394, Element::Water);
            world.fillRect(75, 364, 214, 371, Element::Oil);
            break;
        }

        case SandboxPreset::AcidVinesLab: {
            // Tiered garden & lab platforms
            world.fillRect(0, 415, 799, 449, Element::Stone);

            // Left water waterfall feeding lush Vines
            world.fillRect(110, 120, 128, 126, Element::WaterTap);
            world.fillRect(60, 210, 240, 224, Element::Wood);
            world.fillRect(90, 196, 210, 209, Element::Vine);

            // Center oil & water basin
            world.fillRect(290, 320, 530, 415, Element::Stone);
            world.fillRect(304, 320, 516, 402, Element::Empty);
            world.fillRect(305, 355, 515, 401, Element::Water);
            world.fillRect(310, 342, 510, 354, Element::Oil);

            // Right Acid tank slowly eating through stacked shelves
            world.fillRect(585, 160, 725, 245, Element::Stone);
            world.fillRect(598, 160, 712, 232, Element::Empty);
            world.fillRect(600, 190, 710, 231, Element::Acid);

            world.fillRect(575, 310, 735, 326, Element::Wood);
            world.fillRect(610, 290, 700, 309, Element::Sand);
            break;
        }

        case SandboxPreset::BlankCanvas:
        default:
            break;
    }
}
