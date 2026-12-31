#include "sim/Levels.hpp"
#include <algorithm>
#include <cmath>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <utility>

namespace fs = std::filesystem;

namespace {
    std::vector<PuzzleLevelInfo> gLevels;
    bool gUsingExternal = false;

    std::string trim(const std::string& s) {
        size_t a = s.find_first_not_of(" \t\r\n");
        if (a == std::string::npos) return "";
        size_t b = s.find_last_not_of(" \t\r\n");
        return s.substr(a, b - a + 1);
    }

    ThemeId parseTheme(const std::string& s) {
        if (s == "JadeZen")        return ThemeId::JadeZen;
        if (s == "CrimsonCaldera") return ThemeId::CrimsonCaldera;
        if (s == "BiolumeTrench")  return ThemeId::BiolumeTrench;
        if (s == "GoldenCitadel")  return ThemeId::GoldenCitadel;
        return ThemeId::ObsidianVault;
    }

    Element parseElement(const std::string& s) {
        if (s == "Empty")     return Element::Empty;
        if (s == "Sand")      return Element::Sand;
        if (s == "Water")     return Element::Water;
        if (s == "Stone")     return Element::Stone;
        if (s == "Wood")      return Element::Wood;
        if (s == "Gunpowder" || s == "Powder") return Element::Gunpowder;
        if (s == "Fire")      return Element::Fire;
        if (s == "Smoke")     return Element::Smoke;
        if (s == "Acid")      return Element::Acid;
        if (s == "Metal")     return Element::Metal;
        if (s == "Lava")      return Element::Lava;
        if (s == "Spark")     return Element::Spark;
        if (s == "Charge")    return Element::Charge;
        if (s == "Oil")       return Element::Oil;
        if (s == "Vine" || s == "Vines") return Element::Vine;
        if (s == "Core")      return Element::Core;
        if (s == "WaterTap")  return Element::WaterTap;
        if (s == "LavaTap")   return Element::LavaTap;
        if (s == "Armor")     return Element::Armor;
        return Element::Stone;
    }

    BrushTool parseTool(const std::string& s) {
        if (s == "Sand")      return BrushTool::Sand;
        if (s == "Water")     return BrushTool::Water;
        if (s == "Stone")     return BrushTool::Stone;
        if (s == "Wood")      return BrushTool::Wood;
        if (s == "Oil")       return BrushTool::Oil;
        if (s == "Vines" || s == "Vine") return BrushTool::Vines;
        if (s == "Gunpowder" || s == "Powder") return BrushTool::Gunpowder;
        if (s == "Fire")      return BrushTool::Fire;
        if (s == "Acid")      return BrushTool::Acid;
        if (s == "Metal")     return BrushTool::Metal;
        if (s == "Lava")      return BrushTool::Lava;
        if (s == "Lightning" || s == "Zap") return BrushTool::Lightning;
        if (s == "Swirl")     return BrushTool::Swirl;
        if (s == "Tap")       return BrushTool::Tap;
        if (s == "Eraser" || s == "Erase") return BrushTool::Eraser;
        return BrushTool::Stone;
    }

    bool parseLevelText(const std::string& text, PuzzleLevelInfo& out) {
        out = PuzzleLevelInfo{};
        out.budgets.fill(0);

        std::istringstream iss(text);
        std::string rawLine;
        while (std::getline(iss, rawLine)) {
            std::string line = trim(rawLine);
            if (line.empty() || line[0] == '#') continue;

            size_t colon = line.find(':');
            if (colon == std::string::npos) continue;

            std::string key = trim(line.substr(0, colon));
            std::string val = trim(line.substr(colon + 1));
            std::istringstream vs(val);

            if (key == "theme") {
                out.theme = parseTheme(val);
            } else if (key == "chapter") {
                out.chapter = val;
            } else if (key == "title") {
                out.title = val;
            } else if (key == "objective") {
                out.objective = val;
            } else if (key == "hint") {
                out.hint = val;
            } else if (key == "default") {
                out.defaultTool = parseTool(val);
            } else if (key == "budget") {
                std::string toolStr;
                int amount = 0;
                if (vs >> toolStr >> amount) {
                    out.budgets[static_cast<size_t>(parseTool(toolStr))] = amount;
                }
            } else if (key == "bg") {
                LevelOp op{};
                op.kind = LevelOp::Kind::BgRect;
                if (vs >> op.a >> op.b >> op.c >> op.d) out.ops.push_back(op);
            } else if (key == "rect") {
                LevelOp op{};
                op.kind = LevelOp::Kind::Rect;
                std::string elemStr;
                if (vs >> elemStr >> op.a >> op.b >> op.c >> op.d) {
                    op.elem = parseElement(elemStr);
                    out.ops.push_back(op);
                }
            } else if (key == "circle") {
                LevelOp op{};
                op.kind = LevelOp::Kind::Circle;
                std::string elemStr;
                if (vs >> elemStr >> op.a >> op.b >> op.c) {
                    op.elem = parseElement(elemStr);
                    out.ops.push_back(op);
                }
            } else if (key == "tri") {
                LevelOp op{};
                op.kind = LevelOp::Kind::Triangle;
                std::string elemStr;
                if (vs >> elemStr >> op.a >> op.b >> op.c >> op.d >> op.e >> op.f) {
                    op.elem = parseElement(elemStr);
                    out.ops.push_back(op);
                }
            } else if (key == "slope") {
                LevelOp op{};
                op.kind = LevelOp::Kind::Slope;
                std::string elemStr;
                if (vs >> elemStr >> op.a >> op.b >> op.c >> op.d >> op.e >> op.f) {
                    op.elem = parseElement(elemStr);
                    out.ops.push_back(op);
                }
            } else if (key == "core") {
                LevelOp op{};
                op.kind = LevelOp::Kind::Core;
                if (vs >> op.a >> op.b) out.ops.push_back(op);
            } else if (key == "shield") {
                LevelOp op{};
                op.kind = LevelOp::Kind::Shield;
                if (vs >> op.a >> op.b >> op.c >> op.d) out.ops.push_back(op);
            }
        }
        return !out.ops.empty();
    }

    fs::path resolveLevelsDir() {
        if (fs::exists("levels") && fs::is_directory("levels")) return "levels";
        if (fs::exists("../levels") && fs::is_directory("../levels")) return "../levels";
        if (fs::exists("../CMakeLists.txt")) return "../levels";
        return "levels";
    }

    struct BuiltinLevelDef {
        const char* filename;
        const char* content;
    };

    const BuiltinLevelDef kBuiltinLevels[] = {
        { "01_floodgate_fuse.lvl", R"(
theme: ObsidianVault
chapter: CH 1 // OBSIDIAN VAULT
title: 01: FLOODGATE FUSE
objective: The dripping tap extinguishes the fuse. Divert the water, then ignite the vault.
hint: Build an angled STONE roof above the fuse (under the tap) to deflect water left, then light the left wood tip with FIRE.
default: Stone
budget: Stone 1200
budget: Fire 450
budget: Sand 800
bg: 374 272 514 362
rect: Armor 360 258 528 376
rect: Empty 374 272 514 362
rect: Wood 410 256 438 274
rect: Gunpowder 375 316 513 361
core: 462 334
rect: Armor 205 270 360 284
rect: Wood 212 260 412 269
rect: Gunpowder 310 254 410 259
rect: Armor 284 112 312 122
rect: WaterTap 292 123 304 128
shield: 326 232 534 380
)" },
        { "02_acid_short.lvl", R"(
theme: ObsidianVault
chapter: CH 1 // OBSIDIAN VAULT
title: 02: ACID SHORT
objective: Acid blocks the circuit trough beneath the armor arch. Neutralize, bridge, and zap.
hint: 1) Pour WATER into the green acid trough to neutralize it. 2) Connect the broken wire with METAL. 3) ZAP the left antenna.
default: Water
budget: Water 2600
budget: Metal 1200
budget: Lightning 10
budget: Stone 800
bg: 454 266 594 362
rect: Armor 440 252 608 376
rect: Empty 454 266 594 362
rect: Gunpowder 455 312 593 361
core: 524 332
rect: Metal 156 178 168 224
rect: Metal 156 214 278 222
rect: Armor 268 240 376 256
rect: Armor 268 200 278 240
rect: Armor 366 200 376 240
rect: Armor 272 162 372 184
rect: Acid 279 205 365 239
rect: Metal 366 214 526 222
rect: Metal 518 222 526 322
shield: 382 158 614 380
)" },
        { "03_demolition_shelf.lvl", R"(
theme: ObsidianVault
chapter: CH 1 // OBSIDIAN VAULT
title: 03: DEMOLITION SHELF
objective: No acid available! Breach the stone lava plug using a custom blast charge.
hint: Build a small STONE shelf next to the brick plug on the lava tank's left wall, pile POWDER on it, and light with FIRE.
default: Stone
budget: Stone 1000
budget: Gunpowder 1600
budget: Fire 450
budget: Water 800
bg: 486 124 610 198
bg: 322 286 464 364
rect: Armor 474 112 622 210
rect: Empty 486 124 610 198
rect: Lava 486 138 610 197
rect: Empty 474 156 485 196
rect: Stone 477 156 485 196
rect: Armor 308 272 478 376
rect: Empty 322 286 464 364
rect: Empty 408 270 462 290
rect: Gunpowder 323 320 463 363
core: 362 338
shield: 302 246 484 380
)" },
        { "04_living_fuse.lvl", R"(
theme: JadeZen
chapter: CH 2 // JADE ZEN GARDEN
title: 04: LIVING FUSE
objective: The garden vine is too short to reach the upper beam. Water it to grow a bridge.
hint: 1) Pour ACID on the stone plug of the upper-left water tank so water splashes the vines. 2) Once grown up to the wood beam, light the left vine with FIRE.
default: Acid
budget: Acid 1400
budget: Fire 450
budget: Stone 900
budget: Sand 900
bg: 204 140 304 216
bg: 344 214 466 356
bg: 482 228 610 356
rect: Armor 192 128 316 228
rect: Empty 204 140 304 216
rect: Water 204 148 304 215
rect: Stone 305 186 316 215
rect: Armor 316 215 344 228
rect: Armor 308 356 474 370
rect: Vine 314 342 444 355
rect: Wood 378 296 484 308
rect: Armor 470 216 622 370
rect: Empty 482 228 610 356
rect: Wood 470 294 482 312
rect: Gunpowder 483 306 609 355
core: 550 330
shield: 348 212 626 374
)" },
        { "05_rising_tide.lvl", R"(
theme: JadeZen
chapter: CH 2 // JADE ZEN GARDEN
title: 05: RISING TIDE
objective: The lotus pond is too low to carry fire to the temple gate. Raise it first.
hint: 1) Pour WATER (or drop SAND) into the pond until it reaches the wood gate. 2) Float OIL across to the gate, then ignite with FIRE.
default: Water
budget: Water 6800
budget: Oil 2800
budget: Fire 450
budget: Sand 3800
bg: 320 236 624 360
rect: Armor 184 272 636 374
rect: Empty 198 265 512 360
rect: Water 198 318 511 359
rect: Armor 320 220 636 236
rect: Armor 622 236 636 374
rect: Armor 512 302 526 360
rect: Wood 512 268 525 301
rect: Empty 526 236 621 360
rect: Gunpowder 526 286 621 359
core: 574 326
shield: 336 216 640 376
)" },
        { "06_bamboo_aqueduct.lvl", R"(
theme: JadeZen
chapter: CH 2 // JADE ZEN GARDEN
title: 06: BAMBOO AQUEDUCT
objective: Cross the flooded waterfall chasm to ignite the shielded temple vault.
hint: Build a high WOOD roof to block the waterfall and burn a low WOOD bridge across, OR let water fill the pit and float burning OIL across!
default: Wood
budget: Wood 2400
budget: Oil 3200
budget: Fire 450
budget: Sand 1800
bg: 474 224 610 358
rect: Armor 150 288 252 304
rect: Armor 236 288 252 372
rect: Armor 236 358 464 372
rect: Armor 324 112 350 122
rect: WaterTap 331 123 343 128
rect: Armor 408 288 462 304
rect: Wood 412 278 464 287
rect: Armor 462 212 622 372
rect: Empty 474 224 610 358
rect: Wood 462 266 474 290
rect: Gunpowder 475 298 609 357
core: 544 328
shield: 414 206 626 376
)" },
        { "07_obsidian_bridge.lvl", R"(
theme: CrimsonCaldera
chapter: CH 3 // CRIMSON CALDERA
title: 07: OBSIDIAN BRIDGE
objective: Oil burns instantly on raw lava. Forge a solid stone crust to carry fire across.
hint: 1) Pour WATER over the lava cauldron to harden a flat stone crust. 2) Float OIL across to the right wood gate, then light with FIRE.
default: Water
budget: Water 4200
budget: Oil 3000
budget: Fire 450
budget: Sand 1500
bg: 330 226 626 360
rect: Armor 156 286 232 374
rect: Armor 156 360 636 374
rect: Lava 233 294 498 359
rect: Armor 330 210 636 226
rect: Armor 622 226 636 374
rect: Armor 499 286 514 360
rect: Wood 499 254 513 285
rect: Empty 514 226 621 359
rect: Gunpowder 514 284 621 359
core: 568 324
shield: 398 206 640 376
)" },
        { "08_thermal_chute.lvl", R"(
theme: CrimsonCaldera
chapter: CH 3 // CRIMSON CALDERA
title: 08: THERMAL CHUTE
objective: A water trap sits beneath the lava tank. Redirect the magma into the offset shaft.
hint: 1) Build a sloped STONE ramp above the water trap aiming left into the open vault shaft. 2) Melt the lava tank's stone plug with ACID.
default: Stone
budget: Stone 1500
budget: Acid 1600
budget: Sand 1200
budget: Water 800
bg: 496 120 616 192
bg: 262 286 422 364
rect: Armor 484 108 628 204
rect: Empty 496 120 616 192
rect: Lava 496 134 616 191
rect: Stone 484 160 495 191
rect: Armor 466 192 496 204
rect: Armor 466 182 472 192
rect: Armor 442 236 512 266
rect: Empty 450 234 504 256
rect: Water 450 240 504 255
rect: Armor 354 202 426 216
rect: Armor 248 274 436 376
rect: Empty 262 286 422 364
rect: Empty 374 272 422 290
rect: Gunpowder 263 320 421 363
core: 304 338
shield: 244 216 438 378
)" },
        { "09_magma_aqueduct.lvl", R"(
theme: CrimsonCaldera
chapter: CH 3 // CRIMSON CALDERA
title: 09: MAGMA AQUEDUCT
objective: Steer the continuous lava stream over the water pit to burn the citadel door.
hint: Build a sloped STONE bridge from the upper-left lava chute across the gap down to the right wood door (or float OIL over the pit).
default: Stone
budget: Stone 2200
budget: Oil 2600
budget: Wood 1200
budget: Water 1000
bg: 522 258 636 358
rect: Armor 156 114 196 126
rect: LavaTap 168 127 184 132
rect: Armor 142 178 272 194
rect: Armor 142 126 156 194
rect: Armor 310 316 464 374
rect: Empty 322 312 452 360
rect: Water 322 326 452 359
rect: Armor 510 246 648 372
rect: Empty 522 258 636 358
rect: Wood 510 288 522 324
rect: Armor 486 324 522 338
rect: Gunpowder 523 306 635 357
core: 584 330
shield: 478 232 652 376
)" },
        { "10_submerged_conduit.lvl", R"(
theme: BiolumeTrench
chapter: CH 4 // BIOLUME TRENCH
title: 10: SUBMERGED CONDUIT
objective: An armor wall blocks the surface. Route high voltage through the deep-sea tunnel.
hint: Draw a continuous METAL wire down from the left terminal, through the flooded bottom trench to the right conduit, then ZAP the left antenna.
default: Metal
budget: Metal 2800
budget: Lightning 10
budget: Stone 1000
budget: Oil 1200
bg: 518 258 638 358
rect: Metal 154 144 166 196
rect: Metal 154 188 266 196
rect: Armor 366 110 390 272
rect: Armor 196 280 514 372
rect: Empty 210 274 504 358
rect: Water 210 290 504 357
rect: Metal 450 304 534 312
rect: Armor 506 246 650 372
rect: Empty 518 258 638 358
rect: Metal 506 304 542 312
rect: Gunpowder 519 304 637 357
core: 586 328
shield: 442 110 654 376
)" },
        { "11_order_of_operations.lvl", R"(
theme: BiolumeTrench
chapter: CH 4 // BIOLUME TRENCH
title: 11: ORDER OF OPERATIONS
objective: Lava above, water in the middle, vault below. Choose the right sequence!
hint: 1) Melt the LEFT stone plug of the middle water tank with ACID so it drains. 2) Melt the middle floor and top lava plug so lava drops into the vault.
default: Acid
budget: Acid 2400
budget: Stone 1200
budget: Sand 1200
budget: Water 800
bg: 262 116 376 174
bg: 262 210 376 262
bg: 272 302 444 366
rect: Armor 250 104 388 186
rect: Empty 262 116 376 174
rect: Lava 262 126 376 173
rect: Stone 302 175 336 186
rect: Armor 250 198 388 274
rect: Empty 262 210 376 262
rect: Water 262 218 376 261
rect: Stone 250 232 261 261
rect: Stone 302 263 336 274
rect: Armor 228 262 260 274
rect: Armor 260 290 456 378
rect: Empty 272 302 444 366
rect: Empty 300 288 338 304
rect: Gunpowder 273 326 443 365
core: 408 342
shield: 256 284 460 380
)" },
        { "12_abyssal_swirl.lvl", R"(
theme: BiolumeTrench
chapter: CH 4 // BIOLUME TRENCH
title: 12: ABYSSAL SWIRL
objective: No fire or acid! Use gravity physics to fling molten lava up onto the high chute.
hint: Select SWIRL and hold just above-right of the lava pit to whip molten droplets UP and RIGHT onto the high chute!
default: Swirl
budget: Swirl -1
budget: Stone 1200
budget: Water 800
budget: Sand 1000
bg: 492 224 622 356
rect: Armor 160 268 294 370
rect: Empty 174 262 280 356
rect: Lava 174 292 280 355
rect: Armor 344 240 480 256
rect: Armor 344 240 358 370
rect: Armor 480 212 634 370
rect: Empty 492 224 622 356
rect: Empty 480 224 492 256
rect: Gunpowder 493 298 621 355
core: 564 328
shield: 398 180 638 374
)" },
        { "13_twin_locks.lvl", R"(
theme: GoldenCitadel
chapter: CH 5 // GOLDEN CITADEL
title: 13: TWIN LOCKS
objective: Divert the cooling waterfall, neutralize the acid circuit, and trigger the roof breach.
hint: 1) Cap the water tap funnel with STONE. 2) Neutralize the acid trough with WATER. 3) Bridge METAL and ZAP the left antenna.
default: Stone
budget: Stone 1400
budget: Water 2600
budget: Metal 1200
budget: Lightning 10
bg: 490 120 610 184
bg: 484 282 616 362
rect: Metal 142 168 154 214
rect: Metal 142 204 262 212
rect: Armor 252 232 352 246
rect: Armor 252 194 262 232
rect: Armor 342 194 352 232
rect: Armor 256 156 348 176
rect: Acid 263 198 341 231
rect: Metal 342 204 512 212
rect: Armor 478 108 622 196
rect: Empty 490 120 610 184
rect: Lava 490 134 610 183
rect: Stone 496 185 544 193
rect: Gunpowder 496 194 544 214
rect: Armor 386 108 414 118
rect: WaterTap 394 119 406 124
slope: Armor 394 218 488 246 4 8
rect: Armor 472 270 628 374
rect: Empty 484 282 616 362
rect: Empty 496 268 544 284
rect: Gunpowder 485 316 615 361
core: 566 336
shield: 458 104 632 378
)" },
        { "14_alchemists_tower.lvl", R"(
theme: GoldenCitadel
chapter: CH 5 // GOLDEN CITADEL
title: 14: ALCHEMIST'S TOWER
objective: Three stacked chambers guard the royal vault. Drain the moat to unleash the drop.
hint: 1) Melt the left stone drain plug on Floor 2 with ACID so water empties. 2) Melt Floor 1's lava plug (or light Floor 2's wood hatch) to breach Floor 3.
default: Acid
budget: Acid 2000
budget: Oil 2400
budget: Fire 450
budget: Stone 1000
bg: 318 112 482 168
bg: 318 204 482 262
bg: 318 294 482 364
rect: Armor 306 100 494 180
rect: Empty 318 112 482 168
rect: Lava 318 124 482 167
rect: Stone 382 169 418 180
rect: Armor 306 192 494 274
rect: Empty 318 204 482 262
rect: Water 318 222 482 261
rect: Stone 306 232 317 261
rect: Armor 284 262 316 274
rect: Wood 382 263 418 274
rect: Armor 306 282 494 376
rect: Empty 318 294 482 364
rect: Empty 382 275 418 296
rect: Gunpowder 319 322 481 363
core: 400 340
shield: 308 276 492 378
)" },
        { "15_the_grand_heist.lvl", R"(
theme: GoldenCitadel
chapter: CH 5 // GOLDEN CITADEL
title: 15: THE GRAND HEIST
objective: No water or fire! Chain swirl, lava, a water release, and high voltage to crack the vault.
hint: 1) SWIRL lava from the bottom-left pit onto the wood fuse. 2) Fire burns the water plug, neutralizing the acid below. 3) Bridge METAL and ZAP the antenna!
default: Swirl
budget: Swirl -1
budget: Metal 1800
budget: Lightning 10
budget: Stone 1200
bg: 352 148 434 212
bg: 528 240 646 356
rect: Armor 142 262 248 368
rect: Empty 154 256 236 354
rect: Lava 154 284 236 353
rect: Armor 292 226 368 234
rect: Wood 294 218 370 225
rect: Armor 340 136 446 224
rect: Empty 352 148 434 212
rect: Water 352 154 434 211
rect: Wood 370 213 414 224
rect: Armor 342 256 378 270
rect: Armor 406 256 444 270
rect: Armor 340 318 446 332
rect: Armor 340 282 350 318
rect: Armor 436 282 446 318
rect: Acid 351 284 435 317
rect: Metal 272 264 284 304
rect: Metal 272 294 350 302
rect: Metal 436 294 548 302
rect: Armor 516 228 658 368
rect: Empty 528 240 646 356
rect: Metal 516 294 552 302
rect: Gunpowder 529 296 645 355
core: 592 326
shield: 342 132 448 272
shield: 442 218 662 372
)" }
    };
}

void initLevels() {
    gLevels.clear();
    gUsingExternal = false;

    fs::path dir = resolveLevelsDir();
    if (fs::exists(dir) && fs::is_directory(dir)) {
        std::vector<fs::path> files;
        for (const auto& entry : fs::directory_iterator(dir)) {
            if (entry.is_regular_file() && entry.path().extension() == ".lvl") {
                files.push_back(entry.path());
            }
        }
        std::sort(files.begin(), files.end());

        for (const auto& path : files) {
            std::ifstream in(path);
            if (!in.is_open()) continue;
            std::ostringstream ss;
            ss << in.rdbuf();
            PuzzleLevelInfo parsed{};
            if (parseLevelText(ss.str(), parsed)) {
                parsed.id = static_cast<int>(gLevels.size()) + 1;
                gLevels.push_back(std::move(parsed));
            }
        }
        if (!gLevels.empty()) {
            gUsingExternal = true;
            return;
        }
    }

    for (const auto& def : kBuiltinLevels) {
        PuzzleLevelInfo parsed{};
        if (parseLevelText(def.content, parsed)) {
            parsed.id = static_cast<int>(gLevels.size()) + 1;
            gLevels.push_back(std::move(parsed));
        }
    }
}

bool exportBuiltinLevelsToFolder() {
    fs::path dir = resolveLevelsDir();
    std::error_code ec;
    fs::create_directories(dir, ec);
    if (ec) return false;

    for (const auto& def : kBuiltinLevels) {
        fs::path outPath = dir / def.filename;
        if (fs::exists(outPath)) continue; // Keep any edits you already made!
        std::ofstream out(outPath, std::ios::trunc);
        if (!out.is_open()) return false;
        out << trim(def.content) << "\n";
    }
    initLevels();
    return true;
}

bool isUsingExternalLevels() {
    return gUsingExternal;
}

int getPuzzleCount() {
    if (gLevels.empty()) initLevels();
    return static_cast<int>(gLevels.size());
}

const PuzzleLevelInfo& getPuzzleInfo(int levelIndex) {
    if (gLevels.empty()) initLevels();
    int safeIdx = std::clamp(levelIndex, 0, static_cast<int>(gLevels.size()) - 1);
    return gLevels[safeIdx];
}

void loadPuzzleLevel(World& world, int levelIndex) {
    const PuzzleLevelInfo& info = getPuzzleInfo(levelIndex);
    world.setTheme(info.theme);
    world.clear();

    for (const auto& op : info.ops) {
        switch (op.kind) {
            case LevelOp::Kind::BgRect:
                world.fillBgRect(op.a, op.b, op.c, op.d);
                break;
            case LevelOp::Kind::Rect:
                world.fillRect(op.a, op.b, op.c, op.d, op.elem);
                break;
            case LevelOp::Kind::Circle:
                world.fillCircleSolid(op.a, op.b, op.c, op.elem);
                break;
            case LevelOp::Kind::Triangle:
                world.fillTriangle(op.a, op.b, op.c, op.d, op.e, op.f, op.elem);
                break;
            case LevelOp::Kind::Slope: {
                int steps = std::max(1, std::max(std::abs(op.c - op.a), std::abs(op.d - op.b)));
                for (int i = 0; i <= steps; ++i) {
                    float t = static_cast<float>(i) / static_cast<float>(steps);
                    int x = static_cast<int>(std::lround(op.a + (op.c - op.a) * t));
                    int y = static_cast<int>(std::lround(op.b + (op.d - op.b) * t));
                    world.fillRect(x, y, x + op.e, y + op.f, op.elem);
                }
                break;
            }
            case LevelOp::Kind::Core:
                world.placeCoreEmblem(op.a, op.b);
                break;
            case LevelOp::Kind::Shield:
                world.addRestrictedZone(op.a, op.b, op.c, op.d);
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
