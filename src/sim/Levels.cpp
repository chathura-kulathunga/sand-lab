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
}

const PuzzleLevelInfo& getPuzzleInfo(int levelIndex) {
    static const std::array<PuzzleLevelInfo, kPuzzleCount> kLevels = {{
        // CHAPTER 1: OBSIDIAN VAULT
        {
            1, ThemeId::ObsidianVault, "CH 1 // OBSIDIAN VAULT",
            "01: FLOODGATE FUSE",
            "The dripping tap extinguishes the fuse. Divert the water, then ignite the vault.",
            "Build an angled STONE roof above the fuse (under the tap) to deflect the water left, then light the left wood tip with FIRE.",
            BrushTool::Stone,
            makeBudget({ { BrushTool::Stone, 1200 }, { BrushTool::Fire, 450 }, { BrushTool::Sand, 800 } })
        },
        {
            2, ThemeId::ObsidianVault, "CH 1 // OBSIDIAN VAULT",
            "02: ACID SHORT",
            "Acid blocks the circuit trough beneath the armor arch. Neutralize, bridge, and zap.",
            "1) Pour WATER into the green acid trough to neutralize it. 2) Connect the broken wire with METAL. 3) ZAP the left antenna.",
            BrushTool::Water,
            makeBudget({ { BrushTool::Water, 2600 }, { BrushTool::Metal, 1200 }, { BrushTool::Lightning, 10 }, { BrushTool::Stone, 800 } })
        },
        {
            3, ThemeId::ObsidianVault, "CH 1 // OBSIDIAN VAULT",
            "03: DEMOLITION SHELF",
            "No acid available! Breach the stone lava plug using a custom blast charge.",
            "Build a small STONE shelf right next to the brick plug on the lava tank's left wall, pile POWDER on it, and light with FIRE so lava drops into the vault.",
            BrushTool::Stone,
            makeBudget({ { BrushTool::Stone, 1000 }, { BrushTool::Gunpowder, 1600 }, { BrushTool::Fire, 450 }, { BrushTool::Water, 800 } })
        },

        // CHAPTER 2: JADE ZEN GARDEN
        {
            4, ThemeId::JadeZen, "CH 2 // JADE ZEN GARDEN",
            "04: LIVING FUSE",
            "The garden vine is too short to reach the upper beam. Water it to grow a bridge.",
            "1) Pour ACID on the stone plug of the upper-left water tank so water splashes the vines below. 2) Once the vine grows up to the wood beam, light the left vine root with FIRE.",
            BrushTool::Acid,
            makeBudget({ { BrushTool::Acid, 1400 }, { BrushTool::Fire, 450 }, { BrushTool::Stone, 900 }, { BrushTool::Sand, 900 } })
        },
        {
            5, ThemeId::JadeZen, "CH 2 // JADE ZEN GARDEN",
            "05: RISING TIDE",
            "The lotus pond is too low to carry fire to the temple gate. Raise it first.",
            "1) Pour WATER (or drop SAND) into the pond until it rises to the raised wood gate level. 2) Float OIL across the top to the gate, then ignite with FIRE.",
            BrushTool::Water,
            makeBudget({ { BrushTool::Water, 6800 }, { BrushTool::Oil, 2800 }, { BrushTool::Fire, 450 }, { BrushTool::Sand, 3800 } })
        },
        {
            6, ThemeId::JadeZen, "CH 2 // JADE ZEN GARDEN",
            "06: BAMBOO AQUEDUCT",
            "Cross the flooded waterfall chasm to ignite the shielded temple vault.",
            "Either build a high WOOD umbrella to block the waterfall and burn a low WOOD bridge across, OR let water fill the chasm and float burning OIL across!",
            BrushTool::Wood,
            makeBudget({ { BrushTool::Wood, 2400 }, { BrushTool::Oil, 3200 }, { BrushTool::Fire, 450 }, { BrushTool::Sand, 1800 } })
        },

        // CHAPTER 3: CRIMSON CALDERA
        {
            7, ThemeId::CrimsonCaldera, "CH 3 // CRIMSON CALDERA",
            "07: OBSIDIAN BRIDGE",
            "Oil burns instantly on raw lava. Forge a solid stone crust to carry fire across.",
            "1) Pour WATER over the lava cauldron to harden a flat stone crust. 2) Float OIL across the cooled bridge to the right wood gate, then light with FIRE.",
            BrushTool::Water,
            makeBudget({ { BrushTool::Water, 4200 }, { BrushTool::Oil, 3000 }, { BrushTool::Fire, 450 }, { BrushTool::Sand, 1500 } })
        },
        {
            8, ThemeId::CrimsonCaldera, "CH 3 // CRIMSON CALDERA",
            "08: THERMAL CHUTE",
            "A water trap sits beneath the lava tank. Redirect the magma into the offset shaft.",
            "1) Build a sloped STONE ramp above the water trap aiming left into the open vault shaft. 2) Melt the lava tank's stone plug with ACID.",
            BrushTool::Stone,
            makeBudget({ { BrushTool::Stone, 1500 }, { BrushTool::Acid, 1600 }, { BrushTool::Sand, 1200 }, { BrushTool::Water, 800 } })
        },
        {
            9, ThemeId::CrimsonCaldera, "CH 3 // CRIMSON CALDERA",
            "09: MAGMA AQUEDUCT",
            "Steer the continuous lava stream over the water pit to burn the citadel door.",
            "Build a sloped STONE bridge from the upper-left lava chute across the gap straight down onto the right wood door (or float OIL over the pit to catch a lava drip).",
            BrushTool::Stone,
            makeBudget({ { BrushTool::Stone, 2200 }, { BrushTool::Oil, 2600 }, { BrushTool::Wood, 1200 }, { BrushTool::Water, 1000 } })
        },

        // CHAPTER 4: BIOLUME TRENCH
        {
            10, ThemeId::BiolumeTrench, "CH 4 // BIOLUME TRENCH",
            "10: SUBMERGED CONDUIT",
            "An armor wall blocks the surface. Route high voltage through the deep-sea tunnel.",
            "Draw a continuous METAL wire down from the left terminal, through the flooded bottom trench to the right conduit, then ZAP the left antenna.",
            BrushTool::Metal,
            makeBudget({ { BrushTool::Metal, 2800 }, { BrushTool::Lightning, 10 }, { BrushTool::Stone, 1000 }, { BrushTool::Oil, 1200 } })
        },
        {
            11, ThemeId::BiolumeTrench, "CH 4 // BIOLUME TRENCH",
            "11: ORDER OF OPERATIONS",
            "Lava above, water in the middle, vault below. Choose the right sequence!",
            "1) Melt the LEFT stone plug of the middle water tank with ACID so it drains away. 2) Then melt the middle floor and top lava plug so molten lava drops straight onto the gunpowder.",
            BrushTool::Acid,
            makeBudget({ { BrushTool::Acid, 2400 }, { BrushTool::Stone, 1200 }, { BrushTool::Sand, 1200 }, { BrushTool::Water, 800 } })
        },
        {
            12, ThemeId::BiolumeTrench, "CH 4 // BIOLUME TRENCH",
            "12: ABYSSAL SWIRL",
            "No fire or acid! Use gravity physics to fling molten lava up onto the high chute.",
            "Select SWIRL (hold mouse clockwise just above-right of the lava pit) to whip lava droplets UP and RIGHT onto the upper chute into the vault!",
            BrushTool::Swirl,
            makeBudget({ { BrushTool::Swirl, -1 }, { BrushTool::Stone, 1200 }, { BrushTool::Water, 800 }, { BrushTool::Sand, 1000 } })
        },

        // CHAPTER 5: GOLDEN CITADEL
        {
            13, ThemeId::GoldenCitadel, "CH 5 // GOLDEN CITADEL",
            "13: TWIN LOCKS",
            "Divert the cooling waterfall, neutralize the acid circuit, and trigger the roof breach.",
            "1) Cap the water tap's funnel with STONE so water stops flooding the right shaft. 2) Neutralize the acid trough with WATER. 3) Bridge METAL and ZAP the left antenna.",
            BrushTool::Stone,
            makeBudget({ { BrushTool::Stone, 1400 }, { BrushTool::Water, 2600 }, { BrushTool::Metal, 1200 }, { BrushTool::Lightning, 10 } })
        },
        {
            14, ThemeId::GoldenCitadel, "CH 5 // GOLDEN CITADEL",
            "14: ALCHEMIST'S TOWER",
            "Three stacked chambers guard the royal vault. Drain the moat to unleash the drop.",
            "1) Melt the left stone drain plug on Floor 2 with ACID so the water empties. 2) Melt Floor 1's lava plug (or pour OIL + FIRE on Floor 2's dry wood hatch) to breach Floor 3.",
            BrushTool::Acid,
            makeBudget({ { BrushTool::Acid, 2000 }, { BrushTool::Oil, 2400 }, { BrushTool::Fire, 450 }, { BrushTool::Stone, 1000 } })
        },
        {
            15, ThemeId::GoldenCitadel, "CH 5 // GOLDEN CITADEL",
            "15: THE GRAND HEIST",
            "No water or fire! Chain swirl, lava, a water release, and high voltage to crack the vault.",
            "1) SWIRL lava from the bottom-left pit onto the hanging wood fuse. 2) Fire burns the water tank plug, neutralizing the acid below. 3) Bridge METAL across the gap and ZAP the antenna!",
            BrushTool::Swirl,
            makeBudget({ { BrushTool::Swirl, -1 }, { BrushTool::Metal, 1800 }, { BrushTool::Lightning, 10 }, { BrushTool::Stone, 1200 } })
        }
    }};

    int safeIdx = std::clamp(levelIndex, 0, kPuzzleCount - 1);
    return kLevels[safeIdx];
}

void loadPuzzleLevel(World& world, int levelIndex) {
    const PuzzleLevelInfo& info = getPuzzleInfo(levelIndex);
    world.setTheme(info.theme);
    world.clear();

    switch (levelIndex) {
        case 0: {
            // 01: FLOODGATE FUSE (Obsidian Vault)
            world.fillBgRect(374, 272, 514, 362);
            world.fillRect(360, 258, 528, 376, Element::Armor);
            world.fillRect(374, 272, 514, 362, Element::Empty);
            world.fillRect(410, 256, 438, 274, Element::Wood); // Top hatch
            world.fillRect(375, 316, 513, 361, Element::Gunpowder);
            world.placeCoreEmblem(462, 334);

            // Fuse ledge from left into top hatch
            world.fillRect(205, 270, 360, 284, Element::Armor);
            world.fillRect(212, 260, 412, 269, Element::Wood);
            world.fillRect(310, 254, 410, 259, Element::Gunpowder);

            // Dripping WaterTap directly above middle of fuse
            world.fillRect(284, 112, 312, 122, Element::Armor);
            world.fillRect(292, 123, 304, 128, Element::WaterTap);

            // Anti-cheat shield over right fuse & vault
            world.addRestrictedZone(326, 232, 534, 380);
            break;
        }

        case 1: {
            // 02: ACID SHORT (Obsidian Vault)
            world.fillBgRect(454, 266, 594, 362);
            world.fillRect(440, 252, 608, 376, Element::Armor);
            world.fillRect(454, 266, 594, 362, Element::Empty);
            world.fillRect(455, 312, 593, 361, Element::Gunpowder);
            world.placeCoreEmblem(524, 332);

            // Left antenna + wire up to acid trough
            world.fillRect(156, 178, 168, 224, Element::Metal);
            world.fillRect(156, 214, 278, 222, Element::Metal);

            // Acid trough with Armor floor and low Armor overhang (forces going through trough)
            world.fillRect(268, 240, 376, 256, Element::Armor);
            world.fillRect(268, 200, 278, 240, Element::Armor);
            world.fillRect(366, 200, 376, 240, Element::Armor);
            world.fillRect(272, 162, 372, 184, Element::Armor); // Overhang
            world.fillRect(279, 205, 365, 239, Element::Acid);

            // Right wire continuing into vault
            world.fillRect(366, 214, 526, 222, Element::Metal);
            world.fillRect(518, 222, 526, 322, Element::Metal);

            world.addRestrictedZone(382, 158, 614, 380);
            break;
        }

        case 2: {
            // 03: DEMOLITION SHELF (Obsidian Vault)
            world.fillBgRect(486, 124, 610, 198);
            world.fillBgRect(322, 286, 464, 364);

            // Upper-right Lava tank (Armor shell + 9px Stone plug on left wall)
            world.fillRect(474, 112, 622, 210, Element::Armor);
            world.fillRect(486, 124, 610, 198, Element::Empty);
            world.fillRect(486, 138, 610, 197, Element::Lava);
            world.fillRect(474, 156, 485, 196, Element::Empty);
            world.fillRect(477, 156, 485, 196, Element::Stone); // 9px blastable plug

            // Lower vault with open shaft directly beneath spill
            world.fillRect(308, 272, 478, 376, Element::Armor);
            world.fillRect(322, 286, 464, 364, Element::Empty);
            world.fillRect(408, 270, 462, 290, Element::Empty); // Open shaft
            world.fillRect(323, 320, 463, 363, Element::Gunpowder);
            world.placeCoreEmblem(362, 338);

            world.addRestrictedZone(302, 246, 484, 380);
            break;
        }

        case 3: {
            // 04: LIVING FUSE (Jade Zen Garden)
            world.fillBgRect(204, 140, 304, 216);
            world.fillBgRect(344, 214, 466, 356);
            world.fillBgRect(482, 228, 610, 356);

            // Upper-left Water tank with Stone side plug
            world.fillRect(192, 128, 316, 228, Element::Armor);
            world.fillRect(204, 140, 304, 216, Element::Empty);
            world.fillRect(204, 148, 304, 215, Element::Water);
            world.fillRect(305, 186, 316, 215, Element::Stone); // Melt with Acid
            // Acid catch lip right outside plug
            world.fillRect(316, 215, 344, 228, Element::Armor);

            // Garden atrium floor + starter Vines (root pokes out left at x=316..344)
            world.fillRect(308, 356, 474, 370, Element::Armor);
            world.fillRect(314, 342, 444, 355, Element::Vine);

            // Hanging Wood beam 36px ABOVE starter vines (unreachable until watered!)
            world.fillRect(378, 296, 484, 308, Element::Wood);

            // Right sealed Armor vault
            world.fillRect(470, 216, 622, 370, Element::Armor);
            world.fillRect(482, 228, 610, 356, Element::Empty);
            world.fillRect(470, 294, 482, 312, Element::Wood); // Vault burn-through door
            world.fillRect(483, 306, 609, 355, Element::Gunpowder);
            world.placeCoreEmblem(550, 330);

            // Shield covers garden & vault (only left water plug & vine root are outside)
            world.addRestrictedZone(348, 212, 626, 374);
            break;
        }

        case 4: {
            // 05: RISING TIDE (Jade Zen Garden)
            world.fillBgRect(320, 236, 624, 360);

            // Wide stone/armor pond basin
            world.fillRect(184, 272, 636, 374, Element::Armor);
            world.fillRect(198, 265, 512, 360, Element::Empty);
            // Water starts 20px TOO LOW to reach the raised wood gate (y=292)
            world.fillRect(198, 318, 511, 359, Element::Water);

            // Low Armor roof over right half so you can't drop fire from above
            world.fillRect(320, 220, 636, 236, Element::Armor);
            world.fillRect(622, 236, 636, 374, Element::Armor);

            // Raised Armor sill (y=302..360) + Wood gate on top (y=268..301)
            world.fillRect(512, 302, 526, 360, Element::Armor);
            world.fillRect(512, 268, 525, 301, Element::Wood);

            // Right temple vault
            world.fillRect(526, 236, 621, 360, Element::Empty);
            world.fillRect(526, 286, 621, 359, Element::Gunpowder);
            world.placeCoreEmblem(574, 326);

            world.addRestrictedZone(336, 216, 640, 376);
            break;
        }

        case 5: {
            // 06: BAMBOO AQUEDUCT (Jade Zen Garden)
            world.fillBgRect(474, 224, 610, 358);

            // Left ledge + chasm walls + floor
            world.fillRect(150, 288, 252, 304, Element::Armor);
            world.fillRect(236, 288, 252, 372, Element::Armor);
            world.fillRect(236, 358, 464, 372, Element::Armor);

            // Center WaterTap raining straight down into the chasm
            world.fillRect(324, 112, 350, 122, Element::Armor);
            world.fillRect(331, 123, 343, 128, Element::WaterTap);

            // Right ledge with starter Wood fuse leading into vault door
            world.fillRect(408, 288, 462, 304, Element::Armor);
            world.fillRect(412, 278, 464, 287, Element::Wood);

            // Right Armor vault
            world.fillRect(462, 212, 622, 372, Element::Armor);
            world.fillRect(474, 224, 610, 358, Element::Empty);
            world.fillRect(462, 266, 474, 290, Element::Wood);
            world.fillRect(475, 298, 609, 357, Element::Gunpowder);
            world.placeCoreEmblem(544, 328);

            world.addRestrictedZone(414, 206, 626, 376);
            break;
        }

        case 6: {
            // 07: OBSIDIAN BRIDGE (Crimson Caldera)
            world.fillBgRect(330, 226, 626, 360);

            // Left shore + deep Lava cauldron
            world.fillRect(156, 286, 232, 374, Element::Armor);
            world.fillRect(156, 360, 636, 374, Element::Armor);
            world.fillRect(233, 294, 498, 359, Element::Lava);

            // Armor roof over right side of lava & vault
            world.fillRect(330, 210, 636, 226, Element::Armor);
            world.fillRect(622, 226, 636, 374, Element::Armor);

            // Raised Armor sill (protects Wood door from touching Lava directly) + Wood door above
            world.fillRect(499, 286, 514, 360, Element::Armor);
            world.fillRect(499, 254, 513, 285, Element::Wood);

            // Right vault
            world.fillRect(514, 226, 621, 359, Element::Empty);
            world.fillRect(514, 284, 621, 359, Element::Gunpowder);
            world.placeCoreEmblem(568, 324);

            world.addRestrictedZone(398, 206, 640, 376);
            break;
        }

        case 7: {
            // 08: THERMAL CHUTE (Crimson Caldera)
            world.fillBgRect(496, 120, 616, 192);
            world.fillBgRect(262, 286, 422, 364);

            // Upper-right Lava tank + Stone plug on left wall
            world.fillRect(484, 108, 628, 204, Element::Armor);
            world.fillRect(496, 120, 616, 192, Element::Empty);
            world.fillRect(496, 134, 616, 191, Element::Lava);
            world.fillRect(484, 160, 495, 191, Element::Stone);
            // Acid catch pocket on outside left of plug
            world.fillRect(466, 192, 496, 204, Element::Armor);
            world.fillRect(466, 182, 472, 192, Element::Armor);

            // Water trap sitting directly below the lava spill (freezes lava unless redirected!)
            world.fillRect(442, 236, 512, 266, Element::Armor);
            world.fillRect(450, 234, 504, 256, Element::Empty);
            world.fillRect(450, 240, 504, 255, Element::Water);

            // Armor baffle above shaft (blocks dropping Acid vertically into vault)
            world.fillRect(354, 202, 426, 216, Element::Armor);

            // Lower vault with open shaft offset to the left
            world.fillRect(248, 274, 436, 376, Element::Armor);
            world.fillRect(262, 286, 422, 364, Element::Empty);
            world.fillRect(374, 272, 422, 290, Element::Empty);
            world.fillRect(263, 320, 421, 363, Element::Gunpowder);
            world.placeCoreEmblem(304, 338);

            world.addRestrictedZone(244, 216, 438, 378);
            break;
        }

        case 8: {
            // 09: MAGMA AQUEDUCT (Crimson Caldera)
            world.fillBgRect(522, 258, 636, 358);

            // Upper-left LavaTap + Armor chute
            world.fillRect(156, 114, 196, 126, Element::Armor);
            world.fillRect(168, 127, 184, 132, Element::LavaTap);
            world.fillRect(142, 178, 272, 194, Element::Armor);
            world.fillRect(142, 126, 156, 194, Element::Armor);

            // Deep Water pit in center floor
            world.fillRect(310, 316, 464, 374, Element::Armor);
            world.fillRect(322, 312, 452, 360, Element::Empty);
            world.fillRect(322, 326, 452, 359, Element::Water);

            // Right Armor vault with Wood door at y=288..324
            world.fillRect(510, 246, 648, 372, Element::Armor);
            world.fillRect(522, 258, 636, 358, Element::Empty);
            world.fillRect(510, 288, 522, 324, Element::Wood);
            world.fillRect(486, 324, 522, 338, Element::Armor); // Door sill
            world.fillRect(523, 306, 635, 357, Element::Gunpowder);
            world.placeCoreEmblem(584, 330);

            world.addRestrictedZone(478, 232, 652, 376);
            break;
        }

        case 9: {
            // 10: SUBMERGED CONDUIT (Biolume Trench)
            world.fillBgRect(518, 258, 638, 358);

            // Left antenna + terminal wire
            world.fillRect(154, 144, 166, 196, Element::Metal);
            world.fillRect(154, 188, 266, 196, Element::Metal);

            // Tall central Armor divider forcing route down through submerged water tunnel
            world.fillRect(366, 110, 390, 272, Element::Armor);

            // Submerged ocean trench along bottom (x=210..506)
            world.fillRect(196, 280, 514, 372, Element::Armor);
            world.fillRect(210, 274, 504, 358, Element::Empty);
            world.fillRect(210, 290, 504, 357, Element::Water);

            // Right conduit stub entering sealed Armor vault
            world.fillRect(450, 304, 534, 312, Element::Metal);

            // Deep-sea Armor vault
            world.fillRect(506, 246, 650, 372, Element::Armor);
            world.fillRect(518, 258, 638, 358, Element::Empty);
            world.fillRect(506, 304, 542, 312, Element::Metal); // Pierces vault wall
            world.fillRect(519, 304, 637, 357, Element::Gunpowder);
            world.placeCoreEmblem(586, 328);

            world.addRestrictedZone(442, 110, 654, 376);
            break;
        }

        case 10: {
            // 11: ORDER OF OPERATIONS (Biolume Trench)
            world.fillBgRect(262, 116, 376, 174);
            world.fillBgRect(262, 210, 376, 262);
            world.fillBgRect(272, 302, 444, 366);

            // Top tank: Lava with bottom Stone plug
            world.fillRect(250, 104, 388, 186, Element::Armor);
            world.fillRect(262, 116, 376, 174, Element::Empty);
            world.fillRect(262, 126, 376, 173, Element::Lava);
            world.fillRect(302, 175, 336, 186, Element::Stone);

            // Middle tank: Water with LEFT drain plug (Stone) AND bottom floor plug (Stone)
            world.fillRect(250, 198, 388, 274, Element::Armor);
            world.fillRect(262, 210, 376, 262, Element::Empty);
            world.fillRect(262, 218, 376, 261, Element::Water);
            world.fillRect(250, 232, 261, 261, Element::Stone); // Left drain plug
            world.fillRect(302, 263, 336, 274, Element::Stone); // Bottom plug
            // Acid catch lip on left side
            world.fillRect(228, 262, 260, 274, Element::Armor);

            // Bottom vault: Gunpowder under shaft, Core offset right so Acid alone can't cheat it
            world.fillRect(260, 290, 456, 378, Element::Armor);
            world.fillRect(272, 302, 444, 366, Element::Empty);
            world.fillRect(300, 288, 338, 304, Element::Empty); // Shaft
            world.fillRect(273, 326, 443, 365, Element::Gunpowder);
            world.placeCoreEmblem(408, 342);

            world.addRestrictedZone(256, 284, 460, 380);
            break;
        }

        case 11: {
            // 12: ABYSSAL SWIRL (Biolume Trench)
            world.fillBgRect(492, 224, 622, 356);

            // Left Lava cauldron pit
            world.fillRect(160, 268, 294, 370, Element::Armor);
            world.fillRect(174, 262, 280, 356, Element::Empty);
            world.fillRect(174, 292, 280, 355, Element::Lava);

            // Elevated Armor chute on the right (55px higher than lava!)
            world.fillRect(344, 240, 480, 256, Element::Armor);
            world.fillRect(344, 240, 358, 370, Element::Armor); // Divider wall

            // Right sealed vault with open mouth at y=224..266
            world.fillRect(480, 212, 634, 370, Element::Armor);
            world.fillRect(492, 224, 622, 356, Element::Empty);
            world.fillRect(480, 224, 492, 256, Element::Empty); // Intake mouth
            world.fillRect(493, 298, 621, 355, Element::Gunpowder);
            world.placeCoreEmblem(564, 328);

            world.addRestrictedZone(398, 180, 638, 374);
            break;
        }

        case 12: {
            // 13: TWIN LOCKS (Golden Citadel)
            world.fillBgRect(490, 120, 610, 184);
            world.fillBgRect(484, 282, 616, 362);

            // Left antenna + wire into Acid trough
            world.fillRect(142, 168, 154, 214, Element::Metal);
            world.fillRect(142, 204, 262, 212, Element::Metal);

            // Acid trough under Armor overhang
            world.fillRect(252, 232, 352, 246, Element::Armor);
            world.fillRect(252, 194, 262, 232, Element::Armor);
            world.fillRect(342, 194, 352, 232, Element::Armor);
            world.fillRect(256, 156, 348, 176, Element::Armor);
            world.fillRect(263, 198, 341, 231, Element::Acid);

            // Right wire continuing into breach charge under Lava tank
            world.fillRect(342, 204, 512, 212, Element::Metal);

            // Upper-right Lava tank with thin 8px Stone floor over breach Gunpowder
            world.fillRect(478, 108, 622, 196, Element::Armor);
            world.fillRect(490, 120, 610, 184, Element::Empty);
            world.fillRect(490, 134, 610, 183, Element::Lava);
            world.fillRect(496, 185, 544, 193, Element::Stone); // 9px blastable floor
            world.fillRect(496, 194, 544, 214, Element::Gunpowder); // Breach charge

            // WaterTap funnel on center-top flooding the drop zone unless capped with Stone!
            world.fillRect(386, 108, 414, 118, Element::Armor);
            world.fillRect(394, 119, 406, 124, Element::WaterTap);
            // Sloped chute guiding water right into the vault shaft
            for (int i = 0; i < 95; ++i) {
                world.fillRect(394 + i, 218 + (i * 3) / 10, 398 + i, 226 + (i * 3) / 10, Element::Armor);
            }

            // Lower Citadel Vault
            world.fillRect(472, 270, 628, 374, Element::Armor);
            world.fillRect(484, 282, 616, 362, Element::Empty);
            world.fillRect(496, 268, 544, 284, Element::Empty);
            world.fillRect(485, 316, 615, 361, Element::Gunpowder);
            world.placeCoreEmblem(566, 336);

            world.addRestrictedZone(458, 104, 632, 378);
            break;
        }

        case 13: {
            // 14: ALCHEMIST'S TOWER (Golden Citadel)
            world.fillBgRect(318, 112, 482, 168);
            world.fillBgRect(318, 204, 482, 262);
            world.fillBgRect(318, 294, 482, 364);

            // Floor 1: Lava reservoir + bottom Stone plug
            world.fillRect(306, 100, 494, 180, Element::Armor);
            world.fillRect(318, 112, 482, 168, Element::Empty);
            world.fillRect(318, 124, 482, 167, Element::Lava);
            world.fillRect(382, 169, 418, 180, Element::Stone);

            // Floor 2: Water moat + LEFT Stone drain plug + bottom Wood hatch
            world.fillRect(306, 192, 494, 274, Element::Armor);
            world.fillRect(318, 204, 482, 262, Element::Empty);
            world.fillRect(318, 222, 482, 261, Element::Water);
            world.fillRect(306, 232, 317, 261, Element::Stone); // Drain plug
            world.fillRect(284, 262, 316, 274, Element::Armor); // Acid catch lip
            world.fillRect(382, 263, 418, 274, Element::Wood);  // Burnable floor hatch

            // Floor 3: Royal Core Vault
            world.fillRect(306, 282, 494, 376, Element::Armor);
            world.fillRect(318, 294, 482, 364, Element::Empty);
            world.fillRect(382, 275, 418, 296, Element::Empty);
            world.fillRect(319, 322, 481, 363, Element::Gunpowder);
            world.placeCoreEmblem(400, 340);

            world.addRestrictedZone(308, 276, 492, 378);
            break;
        }

        case 14:
        default: {
            // 15: THE GRAND HEIST (Golden Citadel — Finale!)
            world.fillBgRect(352, 148, 434, 212);
            world.fillBgRect(528, 240, 646, 356);

            // Stage 1 (Left): Lava cauldron to Swirl upward
            world.fillRect(142, 262, 248, 368, Element::Armor);
            world.fillRect(154, 256, 236, 354, Element::Empty);
            world.fillRect(154, 284, 236, 353, Element::Lava);

            // Elevated Wood fuse leading right to bottom plug of Water tank
            world.fillRect(292, 226, 368, 234, Element::Armor);
            world.fillRect(294, 218, 370, 225, Element::Wood);

            // Overhead Water tank with 7px Wood floor plug directly over Acid moat
            world.fillRect(340, 136, 446, 224, Element::Armor);
            world.fillRect(352, 148, 434, 212, Element::Empty);
            world.fillRect(352, 154, 434, 211, Element::Water);
            world.fillRect(370, 213, 414, 224, Element::Wood);

            // Stage 2 (Center): Acid moat blocking broken Metal wire (with drain slit above)
            world.fillRect(342, 256, 378, 270, Element::Armor);
            world.fillRect(406, 256, 444, 270, Element::Armor);
            world.fillRect(340, 318, 446, 332, Element::Armor);
            world.fillRect(340, 282, 350, 318, Element::Armor);
            world.fillRect(436, 282, 446, 318, Element::Armor);
            world.fillRect(351, 284, 435, 317, Element::Acid);

            // Left antenna + wire stub up to Acid moat
            world.fillRect(272, 264, 284, 304, Element::Metal);
            world.fillRect(272, 294, 350, 302, Element::Metal);

            // Right wire continuing into Grand Citadel Vault
            world.fillRect(436, 294, 548, 302, Element::Metal);

            // Stage 3 (Right): Grand Citadel Core Vault
            world.fillRect(516, 228, 658, 368, Element::Armor);
            world.fillRect(528, 240, 646, 356, Element::Empty);
            world.fillRect(516, 294, 552, 302, Element::Metal);
            world.fillRect(529, 296, 645, 355, Element::Gunpowder);
            world.placeCoreEmblem(592, 326);

            // Anti-cheat shields over Water tank & Right Citadel Vault
            world.addRestrictedZone(342, 132, 448, 272);
            world.addRestrictedZone(442, 218, 662, 372);
            break;
        }
    }
}

void loadSandboxPreset(World& world, SandboxPreset preset) {
    switch (preset) {
        case SandboxPreset::VolcanoVsDam:
            world.setTheme(ThemeId::CrimsonCaldera);
            world.clear();
            world.fillRect(0, 395, 799, 449, Element::Stone);
            world.fillRect(0, 365, 460, 394, Element::Sand);
            world.fillRect(210, 180, 248, 394, Element::Stone);
            world.fillRect(0, 195, 209, 364, Element::Water);
            world.fillRect(210, 180, 248, 194, Element::Empty);
            world.fillRect(40, 150, 56, 156, Element::WaterTap);
            world.fillTriangle(430, 395, 799, 395, 650, 145, Element::Stone);
            world.fillRect(634, 138, 666, 215, Element::Empty);
            world.fillRect(636, 185, 664, 214, Element::Lava);
            world.fillRect(640, 208, 660, 214, Element::LavaTap);
            break;

        case SandboxPreset::FortressBreach:
            world.setTheme(ThemeId::ObsidianVault);
            world.clear();
            world.fillBgRect(236, 206, 564, 377);
            world.fillRect(0, 395, 799, 449, Element::Stone);
            world.fillRect(0, 378, 799, 394, Element::Sand);
            world.fillRect(220, 190, 580, 378, Element::Stone);
            world.fillRect(236, 206, 564, 377, Element::Empty);
            world.fillRect(236, 290, 564, 302, Element::Wood);
            world.fillRect(394, 206, 406, 377, Element::Wood);
            world.fillRect(255, 332, 340, 376, Element::Gunpowder);
            world.fillRect(460, 332, 545, 376, Element::Gunpowder);
            world.fillRect(265, 248, 345, 289, Element::Gunpowder);
            world.fillRect(455, 248, 535, 289, Element::Gunpowder);
            world.fillRect(195, 135, 203, 210, Element::Metal);
            world.fillRect(195, 206, 260, 212, Element::Metal);
            world.fillRect(252, 212, 258, 255, Element::Metal);
            world.fillRect(70, 372, 219, 394, Element::Water);
            world.fillRect(75, 364, 214, 371, Element::Oil);
            break;

        case SandboxPreset::AcidVinesLab:
            world.setTheme(ThemeId::JadeZen);
            world.clear();
            world.fillBgRect(598, 160, 712, 232);
            world.fillRect(0, 415, 799, 449, Element::Stone);
            world.fillRect(110, 120, 128, 126, Element::WaterTap);
            world.fillRect(60, 210, 240, 224, Element::Wood);
            world.fillRect(90, 196, 210, 209, Element::Vine);
            world.fillRect(290, 320, 530, 415, Element::Stone);
            world.fillRect(304, 320, 516, 402, Element::Empty);
            world.fillRect(305, 355, 515, 401, Element::Water);
            world.fillRect(310, 342, 510, 354, Element::Oil);
            world.fillRect(585, 160, 725, 245, Element::Stone);
            world.fillRect(598, 160, 712, 232, Element::Empty);
            world.fillRect(600, 190, 710, 231, Element::Acid);
            world.fillRect(575, 310, 735, 326, Element::Wood);
            world.fillRect(610, 290, 700, 309, Element::Sand);
            break;

        case SandboxPreset::BlankCanvas:
        default:
            world.setTheme(ThemeId::GoldenCitadel);
            world.clear();
            break;
    }
}
