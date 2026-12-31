#include "core/PixelBuffer.hpp"
#include "sim/Elements.hpp"
#include "sim/World.hpp"
#include "sim/Levels.hpp"
#include "audio/SoundEngine.hpp"
#include "sim/SaveSystem.hpp"
#include "platform_win/Dx11Window.hpp"
#include "ui/HudOverlay.hpp"
#include <mmsystem.h>
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <deque>
#include <string>

namespace {
    struct HistoryEntry {
        WorldSnapshot world;
        std::array<int, kBrushToolCount + 1> budgets;
    };

    void drawBrushRing(PixelBuffer& buffer, int cx, int cy, int radius, uint32_t color, bool isSwirl, bool blocked) {
        int drawR = isSwirl ? std::max(30, radius * 2 + 22) : radius;
        uint32_t ringColor = blocked ? PixelBuffer::packColor(235, 55, 65) : color;

        constexpr int kSegments = 48;
        for (int i = 0; i < kSegments; ++i) {
            if (blocked && (i % 3 == 0)) continue;
            double angle = (6.28318530718 * i) / kSegments;
            int x = cx + static_cast<int>(std::lround(std::cos(angle) * drawR));
            int y = cy + static_cast<int>(std::lround(std::sin(angle) * drawR));
            buffer.setPixel(x, y, ringColor);
        }

        if (blocked) {
            int arm = std::clamp(drawR / 2, 4, 9);
            for (int d = -arm; d <= arm; ++d) {
                buffer.setPixel(cx + d, cy + d, ringColor);
                buffer.setPixel(cx + d, cy - d, ringColor);
            }
        }
    }
}

int WINAPI wWinMain(HINSTANCE, HINSTANCE, PWSTR, int) {
    constexpr int kSimWidth = 800;
    constexpr int kSimHeight = 450;
    constexpr double kSimStep = 1.0 / 120.0;
    constexpr size_t kMaxUndoHistory = 14;

#ifdef NDEBUG
    constexpr const wchar_t* kBuildMode = L"Release";
#else
    constexpr const wchar_t* kBuildMode = L"Debug";
#endif

    timeBeginPeriod(1);
    initLevels();

    PixelBuffer buffer(kSimWidth, kSimHeight);
    World world(kSimWidth, kSimHeight);
    SoundEngine sound;
    Dx11Window window(1440, 810, kSimWidth, kSimHeight, L"Sand-Lab");
    if (!window.isValid()) {
        timeEndPeriod(1);
        return 1;
    }

    HudOverlay hud(window.hwnd(), window.device(), window.context());
    HudState hudState{};
    TelemetryData telemetry{};
    telemetry.gridWidth = kSimWidth;
    telemetry.gridHeight = kSimHeight;
    telemetry.maxParticles = kSimWidth * kSimHeight;

    // Load saved progress & settings
    SaveData loaded = SaveSystem::load();
    hudState.dock = static_cast<DockPosition>(std::clamp(loaded.dockPos, 0, 3));
    hudState.brushRadius = std::clamp(loaded.brushRadius, 1, 45);
    hudState.soundEnabled = loaded.soundEnabled;
    hudState.clearedTitles = loaded.clearedTitles;
    hudState.usingExternalLevels = isUsingExternalLevels();

    auto persistSave = [&]() {
        SaveData d{};
        d.lastLevel = hudState.currentLevel;
        d.dockPos = static_cast<int>(hudState.dock);
        d.brushRadius = hudState.brushRadius;
        d.soundEnabled = hudState.soundEnabled;
        d.clearedTitles = hudState.clearedTitles;
        SaveSystem::save(d);
    };

    std::deque<HistoryEntry> undoStack;
    std::deque<HistoryEntry> redoStack;

    auto commitUndo = [&](HistoryEntry&& snap) {
        undoStack.push_back(std::move(snap));
        if (undoStack.size() > kMaxUndoHistory) undoStack.pop_front();
        redoStack.clear();
    };

    auto startPuzzle = [&](int idx) {
        int total = getPuzzleCount();
        hudState.mode = GameMode::Puzzle;
        hudState.currentLevel = std::clamp(idx, 0, std::max(0, total - 1));
        const PuzzleLevelInfo& info = getPuzzleInfo(hudState.currentLevel);
        hudState.budgets = info.budgets;
        hudState.selectedTool = info.defaultTool;
        hudState.currentTheme = info.theme;
        hudState.paused = false;
        hudState.coreTriggered = false;
        loadPuzzleLevel(world, hudState.currentLevel);
        undoStack.clear();
        redoStack.clear();
        persistSave();
    };

    auto startPreset = [&](SandboxPreset preset) {
        hudState.mode = GameMode::Sandbox;
        hudState.currentPreset = preset;
        hudState.budgets.fill(-1);
        hudState.paused = false;
        hudState.coreTriggered = false;
        loadSandboxPreset(world, preset);
        hudState.currentTheme = world.theme();
        undoStack.clear();
        redoStack.clear();
    };

    startPuzzle(loaded.lastLevel);

    DockPosition lastSavedDock = hudState.dock;
    int lastSavedBrush = hudState.brushRadius;
    bool lastSavedSound = hudState.soundEnabled;

    int prevMouseX = -1;
    int prevMouseY = -1;
    bool wasPainting = false;
    bool strokeCommitted = false;
    HistoryEntry pendingSnap{};
    double lightningCooldown = 0.0;

    LARGE_INTEGER freq{}, lastTime{}, statsTimer{}, graphTimer{};
    QueryPerformanceFrequency(&freq);
    QueryPerformanceCounter(&lastTime);
    statsTimer = lastTime;
    graphTimer = lastTime;

    double accumulator = 0.0;
    int simSteps = 0;
    int renderFrames = 0;

    while (window.processMessages()) {
        LARGE_INTEGER now{};
        QueryPerformanceCounter(&now);
        double frameDt = static_cast<double>(now.QuadPart - lastTime.QuadPart) / freq.QuadPart;
        lastTime = now;

        if (frameDt > 0.035) frameDt = 0.035;
        if (lightningCooldown > 0.0) lightningCooldown = std::max(0.0, lightningCooldown - frameDt);

        InputState in = window.consumeInput();

        if (in.selectedSlot >= 1 && in.selectedSlot <= kBrushToolCount) {
            BrushTool req = static_cast<BrushTool>(in.selectedSlot);
            if (hudState.mode == GameMode::Sandbox || getPuzzleInfo(hudState.currentLevel).budgets[in.selectedSlot] != 0) {
                hudState.selectedTool = req;
            }
        }
        if (in.wheelDelta != 0) {
            hudState.brushRadius = std::clamp(hudState.brushRadius + (in.wheelDelta > 0 ? 2 : -2), 1, 45);
        }
        if (in.clearPressed) {
            if (hudState.mode == GameMode::Puzzle) hudState.resetLevelRequested = true;
            else hudState.clearRequested = true;
        }
        if (in.resetPressed && hudState.mode == GameMode::Puzzle) hudState.resetLevelRequested = true;
        if (in.pausePressed) hudState.paused = !hudState.paused;
        if (in.toggleHudPressed) hudState.visible = !hudState.visible;
        if (in.undoPressed) hudState.undoRequested = true;
        if (in.redoPressed) hudState.redoRequested = true;
        if (in.reloadPressed) hudState.reloadLevelsRequested = true;

        if (hudState.exportLevelsRequested) {
            if (exportBuiltinLevelsToFolder()) {
                hudState.usingExternalLevels = isUsingExternalLevels();
                hudState.devStatusMsg = "Exported to levels/ folder!";
                if (hudState.mode == GameMode::Puzzle) startPuzzle(hudState.currentLevel);
            } else {
                hudState.devStatusMsg = "Export failed!";
            }
            hudState.exportLevelsRequested = false;
        }

        if (hudState.reloadLevelsRequested) {
            initLevels();
            hudState.usingExternalLevels = isUsingExternalLevels();
            hudState.devStatusMsg = "Reloaded " + std::to_string(getPuzzleCount()) + " levels!";
            if (hudState.mode == GameMode::Puzzle) {
                startPuzzle(hudState.currentLevel);
            }
            hudState.reloadLevelsRequested = false;
        }

        if (hudState.loadPuzzleIndex >= 0) {
            startPuzzle(hudState.loadPuzzleIndex);
            hudState.loadPuzzleIndex = -1;
        }
        if (hudState.loadPresetIndex >= 0) {
            startPreset(static_cast<SandboxPreset>(hudState.loadPresetIndex));
            hudState.loadPresetIndex = -1;
        }
        if (hudState.requestedTheme >= 0) {
            hudState.currentTheme = static_cast<ThemeId>(hudState.requestedTheme);
            world.setTheme(hudState.currentTheme);
            hudState.requestedTheme = -1;
        }
        if (hudState.resetLevelRequested) {
            startPuzzle(hudState.currentLevel);
            hudState.resetLevelRequested = false;
        }
        if (hudState.clearRequested) {
            commitUndo({ world.captureSnapshot(), hudState.budgets });
            world.clear();
            hudState.clearRequested = false;
        }

        if (hudState.undoRequested) {
            if (!undoStack.empty()) {
                redoStack.push_back({ world.captureSnapshot(), hudState.budgets });
                HistoryEntry prev = std::move(undoStack.back());
                undoStack.pop_back();
                world.restoreSnapshot(prev.world);
                hudState.budgets = prev.budgets;
                hudState.coreTriggered = world.isCoreTriggered();
            }
            hudState.undoRequested = false;
        }
        if (hudState.redoRequested) {
            if (!redoStack.empty()) {
                undoStack.push_back({ world.captureSnapshot(), hudState.budgets });
                HistoryEntry next = std::move(redoStack.back());
                redoStack.pop_back();
                world.restoreSnapshot(next.world);
                hudState.budgets = next.budgets;
                hudState.coreTriggered = world.isCoreTriggered();
            }
            hudState.redoRequested = false;
        }

        hudState.canUndo = !undoStack.empty();
        hudState.canRedo = !redoStack.empty();

        const bool isPuzzle = (hudState.mode == GameMode::Puzzle);
        const bool wantsToAct = !hud.wantsMouse() && (in.leftDown || (in.rightDown && !isPuzzle));

        if (wantsToAct) {
            BrushTool activeTool = in.rightDown ? BrushTool::Eraser : hudState.selectedTool;
            int toolIdx = static_cast<int>(activeTool);
            int remaining = isPuzzle ? hudState.budgets[toolIdx] : -1;
            bool toolAllowed = !isPuzzle || (remaining != 0);

            if (!wasPainting && toolAllowed) {
                pendingSnap = { world.captureSnapshot(), hudState.budgets };
                strokeCommitted = false;
                wasPainting = true;
            }

            bool didWork = false;
            if (activeTool == BrushTool::Swirl) {
                if (toolAllowed && !world.isRestricted(in.mouseX, in.mouseY)) {
                    world.applyVortex(in.mouseX, in.mouseY, hudState.brushRadius);
                    didWork = true;
                }
            } else if (activeTool == BrushTool::Lightning) {
                if (!isPuzzle) {
                    didWork = world.castLightning(in.mouseX, in.mouseY);
                } else if (toolAllowed && lightningCooldown <= 0.0) {
                    if (world.castLightning(in.mouseX, in.mouseY)) {
                        if (remaining > 0) --hudState.budgets[toolIdx];
                        lightningCooldown = 0.22;
                        didWork = true;
                    }
                }
            } else if (toolAllowed) {
                Element elem = toolToElement(activeTool);
                int spent = 0;
                if (prevMouseX >= 0) {
                    spent = world.paintLine(prevMouseX, prevMouseY, in.mouseX, in.mouseY, hudState.brushRadius, elem, remaining);
                } else {
                    spent = world.paintCircle(in.mouseX, in.mouseY, hudState.brushRadius, elem, remaining);
                }
                if (spent > 0) {
                    if (isPuzzle && remaining > 0) {
                        hudState.budgets[toolIdx] = std::max(0, hudState.budgets[toolIdx] - spent);
                    }
                    didWork = true;
                }
            }

            if (didWork && !strokeCommitted) {
                commitUndo(std::move(pendingSnap));
                strokeCommitted = true;
            }

            prevMouseX = in.mouseX;
            prevMouseY = in.mouseY;
        } else {
            prevMouseX = -1;
            prevMouseY = -1;
            wasPainting = false;
            strokeCommitted = false;
        }

        if (hudState.paused) {
            accumulator = 0.0;
            if (hudState.stepOnce) {
                world.step();
                ++simSteps;
                hudState.stepOnce = false;
            }
        } else {
            accumulator += frameDt * static_cast<double>(hudState.timeScale);
            int safetyCap = 0;
            while (accumulator >= kSimStep && safetyCap < 4) {
                world.step();
                accumulator -= kSimStep;
                ++simSteps;
                ++safetyCap;
            }
        }

        world.decayShake(static_cast<float>(frameDt));
        int shakeX = 0, shakeY = 0;
        world.getShakeOffset(shakeX, shakeY);

        hudState.coreTriggered = world.isCoreTriggered();
        sound.setEnabled(hudState.soundEnabled);
        uint8_t sfx = world.consumeSoundEvents();
        if (sfx & SoundWin)    sound.play(Sfx::Win);
        if (sfx & SoundBoom)   sound.play(Sfx::Boom);
        if (sfx & SoundZap)    sound.play(Sfx::Zap);
        if (sfx & SoundSizzle) sound.play(Sfx::Sizzle);
        if (sfx & SoundFire)   sound.play(Sfx::Fire);

        if (isPuzzle && hudState.coreTriggered) {
            const std::string& title = getPuzzleInfo(hudState.currentLevel).title;
            if (hudState.clearedTitles.insert(title).second) {
                persistSave();
            }
        }

        if (hudState.dock != lastSavedDock || hudState.brushRadius != lastSavedBrush || hudState.soundEnabled != lastSavedSound) {
            lastSavedDock = hudState.dock;
            lastSavedBrush = hudState.brushRadius;
            lastSavedSound = hudState.soundEnabled;
            persistSave();
        }

        world.render(buffer);
        if (!hud.wantsMouse()) {
            BrushTool cursorTool = (in.rightDown && !isPuzzle) ? BrushTool::Eraser : hudState.selectedTool;
            bool blocked = isPuzzle && world.isRestricted(in.mouseX, in.mouseY);
            drawBrushRing(buffer, in.mouseX, in.mouseY, hudState.brushRadius, toolPreviewColor(cursorTool), cursorTool == BrushTool::Swirl, blocked);
        }

        window.drawBuffer(buffer, shakeX, shakeY);
        hud.render(hudState, telemetry);
        window.present();
        ++renderFrames;

        double statsElapsed = static_cast<double>(now.QuadPart - statsTimer.QuadPart) / freq.QuadPart;
        if (statsElapsed >= 0.25) {
            telemetry.physicsHz = static_cast<float>(simSteps / statsElapsed);
            telemetry.displayFps = static_cast<float>(renderFrames / statsElapsed);
            telemetry.frameTimeMs = (telemetry.displayFps > 0.0f) ? (1000.0f / telemetry.displayFps) : 0.0f;
            telemetry.particleCount = world.particleCount();

            wchar_t title[220];
            std::swprintf(
                title, 220,
                L"Sand-Lab (%ls) // %.1f Hz | %.1f FPS | Particles: %d%ls",
                kBuildMode,
                telemetry.physicsHz,
                telemetry.displayFps,
                telemetry.particleCount,
                hudState.paused ? L" (PAUSED)" : L""
            );
            window.setTitle(title);

            simSteps = 0;
            renderFrames = 0;
            statsTimer = now;
        }

        double graphElapsed = static_cast<double>(now.QuadPart - graphTimer.QuadPart) / freq.QuadPart;
        if (graphElapsed >= 0.10) {
            hud.pushSample(telemetry.physicsHz, world.particleCount());
            graphTimer = now;
        }
    }

    persistSave();
    timeEndPeriod(1);
    return 0;
}
