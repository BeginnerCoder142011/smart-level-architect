#include "LevelGenerator.hpp"
#include <random>
#include <sstream>
#include <cmath>
#include <algorithm>

namespace {
    constexpr int OBJ_BLOCK_BASIC     = 1;
    constexpr int OBJ_BLOCK_GRID      = 2;
    constexpr int OBJ_BLOCK_BEVEL     = 5;
    constexpr int OBJ_BLOCK_19        = 211;
    constexpr int OBJ_SPIKE_UP        = 8;
    constexpr int OBJ_SPIKE_SMALL     = 39;
    constexpr int OBJ_PAD_YELLOW      = 35;
    constexpr int OBJ_PAD_PINK        = 140;
    constexpr int OBJ_PAD_BLUE        = 67;
    constexpr int OBJ_ORB_YELLOW      = 36;
    constexpr int OBJ_ORB_PINK        = 141;
    constexpr int OBJ_ORB_BLUE        = 84;
    constexpr int OBJ_ORB_GREEN       = 1022;
    constexpr int OBJ_PORTAL_CUBE     = 12;
    constexpr int OBJ_PORTAL_SHIP     = 13;
    constexpr int OBJ_PORTAL_BALL     = 47;
    constexpr int OBJ_PORTAL_UFO      = 111;
    constexpr int OBJ_PORTAL_WAVE     = 660;
    constexpr int OBJ_PORTAL_ROBOT    = 745;
    constexpr int OBJ_PORTAL_SPIDER   = 1331;
    constexpr int OBJ_PORTAL_SWING    = 1933;
    constexpr int OBJ_PORTAL_GRAV_UP  = 11;
    constexpr int OBJ_PORTAL_GRAV_DN  = 10;
    constexpr int OBJ_PORTAL_MINI     = 101;
    constexpr int OBJ_PORTAL_NORM     = 99;
    constexpr int OBJ_SPEED_05X       = 200;
    constexpr int OBJ_SPEED_1X        = 201;
    constexpr int OBJ_SPEED_2X        = 202;
    constexpr int OBJ_SPEED_3X        = 203;
    constexpr int OBJ_SPEED_4X        = 1334;
    constexpr int OBJ_SAW_DECO        = 1705;
    constexpr int OBJ_GLOW_LINE       = 503;
    constexpr int OBJ_3DL_EDGE        = 506;
    constexpr int OBJ_PULSE_RING      = 1753;
    constexpr int OBJ_COLOR_TRIGGER   = 899;

    constexpr float GRID = 30.f;
    constexpr float GROUND_Y = 0.f;

    float snapGrid(float v) {
        return std::round(v / GRID) * GRID;
    }

    float speedUnitsPerSec(int speedIdx) {
        switch (speedIdx) {
            case 0: return 251.16f; // 0.5x
            case 1: return 311.58f; // 1x
            case 2: return 387.42f; // 2x
            case 3: return 468.00f; // 3x
            case 4: return 576.00f; // 4x
            default: return 387.42f;
        }
    }

    int speedPortalId(int speedIdx) {
        switch (speedIdx) {
            case 0: return OBJ_SPEED_05X;
            case 1: return OBJ_SPEED_1X;
            case 2: return OBJ_SPEED_2X;
            case 3: return OBJ_SPEED_3X;
            case 4: return OBJ_SPEED_4X;
            default: return OBJ_SPEED_2X;
        }
    }

    int portalIdForMode(ActiveGamemode m) {
        switch (m) {
            case ActiveGamemode::Cube:   return OBJ_PORTAL_CUBE;
            case ActiveGamemode::Ship:   return OBJ_PORTAL_SHIP;
            case ActiveGamemode::Ball:   return OBJ_PORTAL_BALL;
            case ActiveGamemode::UFO:    return OBJ_PORTAL_UFO;
            case ActiveGamemode::Wave:   return OBJ_PORTAL_WAVE;
            case ActiveGamemode::Robot:  return OBJ_PORTAL_ROBOT;
            case ActiveGamemode::Spider: return OBJ_PORTAL_SPIDER;
            case ActiveGamemode::Swing:  return OBJ_PORTAL_SWING;
        }
        return OBJ_PORTAL_CUBE;
    }

    bool isFlightOrCorridorMode(ActiveGamemode m) {
        return m == ActiveGamemode::Ship || m == ActiveGamemode::Wave ||
               m == ActiveGamemode::UFO  || m == ActiveGamemode::Swing;
    }

    ActiveGamemode pickWeightedMode(const GenerationConfig& cfg, ActiveGamemode current, std::mt19937& rng) {
        std::vector<std::pair<ActiveGamemode, int>> pool = {
            {ActiveGamemode::Cube,   cfg.weightCube},
            {ActiveGamemode::Ship,   cfg.weightShip},
            {ActiveGamemode::Ball,   cfg.weightBall},
            {ActiveGamemode::UFO,    cfg.weightUFO},
            {ActiveGamemode::Wave,   cfg.weightWave},
            {ActiveGamemode::Robot,  cfg.weightRobot},
            {ActiveGamemode::Spider, cfg.weightSpider},
            {ActiveGamemode::Swing,  cfg.weightSwing}
        };
        int total = 0;
        for (const auto& p : pool) {
            if (p.first != current && p.second > 0) total += p.second;
        }
        if (total <= 0) return current;
        std::uniform_int_distribution<int> dist(0, total - 1);
        int r = dist(rng);
        for (const auto& p : pool) {
            if (p.first == current || p.second <= 0) continue;
            if (r < p.second) return p.first;
            r -= p.second;
        }
        return ActiveGamemode::Cube;
    }
}

std::string LevelGenerator::serializeObjects(const std::vector<GeneratedObject>& objects) {
    std::ostringstream ss;
    for (const auto& o : objects) {
        ss << "1," << o.id << ",2," << o.x << ",3," << o.y;
        if (std::abs(o.rotation) > 0.01f) ss << ",6," << o.rotation;
        if (std::abs(o.scale - 1.0f) > 0.01f) ss << ",32," << o.scale;
        if (o.editorLayer > 0) ss << ",20," << o.editorLayer;
        if (o.color1 > 0) ss << ",21," << o.color1;
        if (o.color2 > 0) ss << ",22," << o.color2;
        if (!o.extraProps.empty()) ss << o.extraProps;
        ss << ";";
    }
    return ss.str();
}

void LevelGenerator::decorateBlockColumn(
    std::vector<GeneratedObject>& out,
    float x,
    float topY,
    float bottomY,
    const GenerationConfig& cfg,
    bool addSawCore,
    int remainingObjBudget
) {
    if (remainingObjBudget <= 0) return;
    if (topY < bottomY) std::swap(topY, bottomY);

    float step = (cfg.structureFill == StructureFill::HollowOutline) ? std::max(GRID, topY - bottomY) : GRID;
    if (step < GRID) step = GRID;

    for (float y = bottomY; y <= topY + 0.5f; y += step) {
        if (remainingObjBudget <= 0) break;
        bool isTop = (std::abs(y - topY) < 1.0f);

        GeneratedObject blk;
        blk.x = x;
        blk.y = y;
        blk.editorLayer = 0;

        if (cfg.decoTheme == DecoTheme::LayoutOnly) {
            blk.id = isTop ? OBJ_BLOCK_BEVEL : OBJ_BLOCK_BASIC;
        } else if (cfg.decoTheme == DecoTheme::Classic19) {
            blk.id = OBJ_BLOCK_19;
            blk.color1 = 1;
            blk.color2 = 2;
        } else if (cfg.structureFill == StructureFill::GridCore) {
            blk.id = isTop ? OBJ_BLOCK_BEVEL : OBJ_BLOCK_GRID;
            blk.color1 = 1;
            blk.color2 = 2;
        } else {
            blk.id = OBJ_BLOCK_BEVEL;
            blk.color1 = 1;
            blk.color2 = 2;
        }
        out.push_back(blk);
        remainingObjBudget--;

        if (cfg.decoTheme != DecoTheme::LayoutOnly && isTop && remainingObjBudget > 2) {
            if (cfg.topGlowTrim) {
                GeneratedObject glow;
                glow.id = OBJ_GLOW_LINE;
                glow.x = x;
                glow.y = y + 14.f;
                glow.editorLayer = 1;
                glow.color1 = 2;
                out.push_back(glow);
                remainingObjBudget--;
            }
            if (cfg.edge3DL) {
                GeneratedObject edge;
                edge.id = OBJ_3DL_EDGE;
                edge.x = x;
                edge.y = y;
                edge.editorLayer = 1;
                edge.color1 = 2;
                out.push_back(edge);
                remainingObjBudget--;
            }
        }
    }

    float height = topY - bottomY;
    if (cfg.decoTheme != DecoTheme::LayoutOnly && cfg.sawPillarCores && addSawCore && height >= 90.f && remainingObjBudget > 1) {
        GeneratedObject core;
        core.id = OBJ_SAW_DECO;
        core.x = x;
        core.y = (topY + bottomY) * 0.5f;
        core.scale = 0.72f;
        core.editorLayer = 1;
        core.color1 = 2;
        out.push_back(core);
    }
}

void LevelGenerator::addBeatColorPulses(
    std::vector<GeneratedObject>& out,
    float startX,
    float endX,
    float beatSpacingX,
    const GenerationConfig& cfg,
    int remainingObjBudget
) {
    if (cfg.decoTheme == DecoTheme::LayoutOnly || cfg.colorPulseMode == 0 || remainingObjBudget <= 0) return;

    struct RGB { int r, g, b; };
    const std::vector<RGB> energetic = {{22, 24, 72}, {12, 58, 86}, {58, 16, 82}, {16, 44, 76}};
    const std::vector<RGB> subtle    = {{22, 26, 42}, {28, 34, 52}, {34, 28, 48}, {24, 38, 48}};
    const auto& pal = (cfg.colorPulseMode == 2) ? energetic : subtle;

    float step = (cfg.colorPulseMode == 2) ? (beatSpacingX * 2.f) : (beatSpacingX * 4.f);
    int idx = 0;
    for (float x = startX; x < endX && remainingObjBudget > 0; x += std::max(60.f, step)) {
        const auto& c = pal[idx % pal.size()];
        GeneratedObject trig;
        trig.id = OBJ_COLOR_TRIGGER;
        trig.x = x;
        trig.y = 435.f;
        trig.editorLayer = 2;
        trig.extraProps = ",7," + std::to_string(c.r) + ",8," + std::to_string(c.g) +
                          ",9," + std::to_string(c.b) + ",10,0.30,23,1000";
        out.push_back(trig);
        remainingObjBudget--;
        idx++;
    }
}

std::string LevelGenerator::generateLevelString(
    const GenerationConfig& cfg,
    const GameplayAnalyzer& analyzer,
    int& outObjectCount
) {
    std::vector<GeneratedObject> objs;
    unsigned int seed = cfg.seed ? cfg.seed : std::random_device{}();
    std::mt19937 rng(seed);

    auto report = analyzer.analyze();
    bool hasTrace = (cfg.sourceMode != SourceMode::ProceduralPhysics) &&
                    report.hasData && (report.endX - report.startX > 120.f);

    // Resolve difficulty rating (1.0 .. 15.0)
    int preset = (cfg.difficultyPreset == 0 && report.hasData) ? report.estimatedPresetIdx : std::max(1, cfg.difficultyPreset);
    float diffRating = std::clamp(static_cast<float>(preset) + cfg.fineDifficulty, 1.0f, 15.0f);

    // Speed & BPM timing
    int effectiveSpeedIdx = (cfg.baseSpeedIdx == 5) ? ((diffRating >= 9.f) ? 2 : 1) : cfg.baseSpeedIdx;
    float unitsPerSec = speedUnitsPerSec(effectiveSpeedIdx);
    float secPerBeat = 60.f / static_cast<float>(std::clamp(cfg.bpm, 60, 300));
    float offsetX = (static_cast<float>(cfg.beatOffsetMs) / 1000.f) * unitsPerSec;
    float beatX = std::max(60.f, snapGrid(unitsPerSec * secPerBeat));
    float subBeatX = std::max(30.f, snapGrid(beatX / static_cast<float>(std::max(1, cfg.beatSubdivision))));

    // Compute exact start and end X from user's chosen Length Unit
    float genStartX = hasTrace ? snapGrid(report.startX) : snapGrid(cfg.resolvedStartX + offsetX);
    float spanX = 0.f;
    if (cfg.lengthUnit == LengthUnit::MatchRecordedRun && hasTrace) {
        spanX = snapGrid(report.endX - report.startX);
    } else if (cfg.lengthUnit == LengthUnit::ExactSeconds) {
        spanX = snapGrid(static_cast<float>(std::clamp(cfg.exactSeconds, 10, 240)) * unitsPerSec);
    } else if (cfg.lengthUnit == LengthUnit::ExactBlocks) {
        spanX = static_cast<float>(std::clamp(cfg.exactBlocks, 100, 12000)) * GRID;
    } else {
        spanX = static_cast<float>(std::clamp(cfg.exactBars, 4, 128)) * 4.f * beatX;
    }
    float genEndX = genStartX + std::max(300.f, spanX);

    int budget = (cfg.maxObjects <= 0) ? 100000 : cfg.maxObjects;
    auto remainingBudget = [&]() -> int {
        return std::max(0, budget - static_cast<int>(objs.size()));
    };

    // Enforce human-beatable reaction & CPS spacing
    float minClickSpacingX = std::max(
        (unitsPerSec / std::max(2.0f, cfg.maxCPS)),
        (static_cast<float>(cfg.minReactionMs) / 1000.f) * unitsPerSec
    );
    float safeBuffer = static_cast<float>(std::clamp(cfg.fairnessMargin, 10, 45));
    if (diffRating >= 10.f) safeBuffer = std::max(10.f, safeBuffer * 0.72f);

    // =========================================================================
    // PATH A: PLAYTEST-DRIVEN SYNTHESIS (Builds around recorded run)
    // =========================================================================
    if (hasTrace) {
        float traceLen = std::max(120.f, report.endX - report.startX);
        ActiveGamemode lastMode = ActiveGamemode::Cube;
        bool firstModePlaced = false;
        float lastPlatformEndX = genStartX - 60.f;
        float lastHazardX = genStartX - 90.f;
        int colCounter = 0;

        for (float x = genStartX; x <= genEndX && remainingBudget() > 10; x += GRID) {
            float relX = std::fmod(x - genStartX, traceLen);
            TrajectorySample s;
            if (!analyzer.sampleAtX(report.startX + relX, s)) continue;

            if (!firstModePlaced || s.mode != lastMode) {
                GeneratedObject portal;
                portal.id = portalIdForMode(s.mode);
                portal.x = x;
                portal.y = std::max(45.f, snapGrid(s.y));
                objs.push_back(portal);
                lastMode = s.mode;
                firstModePlaced = true;
            }

            float playerBottomY = s.y - 15.f;
            float playerTopY = s.y + 15.f;

            if (isFlightOrCorridorMode(s.mode)) {
                float floorSurfaceY = snapGrid(playerBottomY - safeBuffer - 24.f);
                float ceilBottomY   = snapGrid(playerTopY + safeBuffer + 24.f);

                if (floorSurfaceY >= GROUND_Y + 15.f) {
                    decorateBlockColumn(objs, x, floorSurfaceY, GROUND_Y + 15.f, cfg, (colCounter % 4 == 0), remainingBudget());
                }
                if (ceilBottomY <= (cfg.antiBlindJump ? 315.f : 390.f)) {
                    decorateBlockColumn(objs, x, ceilBottomY + 30.f, ceilBottomY, cfg, false, remainingBudget());
                }
            } else {
                if (s.onGround || s.y <= 35.f) {
                    float supportTopY = std::max(GROUND_Y + 15.f, snapGrid(playerBottomY - 15.f));
                    if (supportTopY > GROUND_Y + 15.f) {
                        decorateBlockColumn(objs, x, supportTopY, GROUND_Y + 15.f, cfg, (colCounter % 3 == 0), remainingBudget());
                        lastPlatformEndX = x;
                    }
                } else {
                    float clearance = playerBottomY - (GROUND_Y + 15.f);
                    if (clearance > safeBuffer + 36.f &&
                        (x - lastHazardX) >= std::max(subBeatX * 2.f, minClickSpacingX) &&
                        (x - lastPlatformEndX) >= GRID * 2.f) {
                        GeneratedObject spike;
                        spike.id = OBJ_SPIKE_UP;
                        spike.x = x;
                        spike.y = GROUND_Y + 30.f;
                        objs.push_back(spike);
                        lastHazardX = x;
                    }
                }
            }
            colCounter++;
        }

        // Orbs & Pads synced to recorded clicks
        float lastOrbX = -999.f;
        for (const auto& ev : analyzer.inputs()) {
            if (remainingBudget() <= 5) break;
            if (!ev.pressed) continue;
            float mappedX = genStartX + (ev.x - report.startX);
            if (mappedX < genStartX + 30.f || mappedX > genEndX - 30.f) continue;
            if (isFlightOrCorridorMode(ev.mode)) continue;
            if (mappedX - lastOrbX < minClickSpacingX) continue;

            if (!ev.onGround && ev.y > 55.f && cfg.orbMode > 0) {
                GeneratedObject orb;
                if (cfg.orbMode == 2 && (ev.mode == ActiveGamemode::Ball || ev.mode == ActiveGamemode::Spider)) orb.id = OBJ_ORB_BLUE;
                else if (cfg.orbMode == 2 && ev.y > 165.f) orb.id = OBJ_ORB_GREEN;
                else if (rng() % 3 == 0) orb.id = OBJ_ORB_PINK;
                else orb.id = OBJ_ORB_YELLOW;

                orb.x = snapGrid(mappedX);
                orb.y = snapGrid(std::min(ev.y, cfg.antiBlindJump ? 270.f : 360.f));
                objs.push_back(orb);
                lastOrbX = mappedX;
            } else if (ev.onGround && cfg.padMode > 0 && (rng() % 3 == 0)) {
                GeneratedObject pad;
                pad.id = (cfg.padMode == 2 && rng() % 4 == 0) ? OBJ_PAD_BLUE : ((rng() % 2 == 0) ? OBJ_PAD_YELLOW : OBJ_PAD_PINK);
                pad.x = snapGrid(mappedX);
                pad.y = std::max(GROUND_Y + 18.f, snapGrid(ev.y - 12.f));
                objs.push_back(pad);
                lastOrbX = mappedX;
            }
        }
    }
    // =========================================================================
    // PATH B: FORWARD-SIMULATED PROCEDURAL GENERATOR
    // =========================================================================
    else {
        ActiveGamemode currentMode = ActiveGamemode::Cube;
        float simY = GROUND_Y + 15.f;
        float vy = 0.f;
        bool onGround = true;
        bool isMini = false;

        GeneratedObject startSpeed;
        startSpeed.id = speedPortalId(effectiveSpeedIdx);
        startSpeed.x = genStartX;
        startSpeed.y = 75.f;
        objs.push_back(startSpeed);

        float sectionLen = beatX * 4.f * static_cast<float>(std::max(1, cfg.sectionBars));
        float nextSectionX = genStartX + sectionLen;
        float lastObstacleX = genStartX + GRID * cfg.portalBufferBlocks;
        float targetCorridorY = 135.f;
        int colCounter = 0;

        for (float x = genStartX + GRID; x <= genEndX && remainingBudget() > 10; x += GRID) {
            if (cfg.allowModeSwitches && x >= nextSectionX) {
                currentMode = pickWeightedMode(cfg, currentMode, rng);
                nextSectionX += sectionLen;

                GeneratedObject portal;
                portal.id = portalIdForMode(currentMode);
                portal.x = x;
                portal.y = std::max(60.f, snapGrid(simY + 15.f));
                objs.push_back(portal);

                if (cfg.allowSpeedChanges && (rng() % 3 == 0)) {
                    int spd = std::clamp(effectiveSpeedIdx + ((rng() % 2 == 0) ? 1 : -1), 0, 4);
                    GeneratedObject spPortal;
                    spPortal.id = speedPortalId(spd);
                    spPortal.x = x + GRID;
                    spPortal.y = portal.y;
                    objs.push_back(spPortal);
                }

                if (cfg.allowMiniPortals && (rng() % 4 == 0)) {
                    isMini = !isMini;
                    GeneratedObject szPortal;
                    szPortal.id = isMini ? OBJ_PORTAL_MINI : OBJ_PORTAL_NORM;
                    szPortal.x = x + GRID * 2;
                    szPortal.y = portal.y;
                    objs.push_back(szPortal);
                }

                targetCorridorY = 105.f + static_cast<float>((rng() % 4) * 30);
                lastObstacleX = x + GRID * (cfg.portalBufferBlocks + 2);
                continue;
            }

            if (currentMode == ActiveGamemode::Cube || currentMode == ActiveGamemode::Robot) {
                if (!onGround) {
                    simY += vy * 0.085f;
                    vy -= 145.f;
                    if (simY <= GROUND_Y + 15.f) {
                        simY = GROUND_Y + 15.f;
                        vy = 0.f;
                        onGround = true;
                    }
                }

                float actionStep = std::max(subBeatX, minClickSpacingX);
                if (onGround && (x - lastObstacleX) >= actionStep && (rng() % 2 == 0)) {
                    vy = 435.f;
                    onGround = false;

                    int pattern = rng() % 4;
                    if (pattern == 0) {
                        int autoSpikes = (diffRating >= 10.f) ? 3 : ((diffRating >= 6.f) ? 2 : 1);
                        int spikeCount = (cfg.maxSpikes > 0) ? std::min(cfg.maxSpikes, autoSpikes) : autoSpikes;
                        for (int k = 0; k < spikeCount; ++k) {
                            GeneratedObject sp;
                            sp.id = OBJ_SPIKE_UP;
                            sp.x = x + GRID * (1 + k);
                            sp.y = GROUND_Y + 30.f;
                            objs.push_back(sp);
                        }
                        lastObstacleX = x + GRID * (spikeCount + 2);
                    } else if (pattern == 1) {
                        float platY = GROUND_Y + 45.f;
                        for (int k = 1; k <= 3; ++k) {
                            decorateBlockColumn(objs, x + GRID * k, platY, GROUND_Y + 15.f, cfg, k == 2, remainingBudget());
                        }
                        simY = platY + 15.f;
                        onGround = true;
                        vy = 0.f;
                        lastObstacleX = x + GRID * 4;
                    } else if (pattern == 2 && cfg.padMode > 0) {
                        GeneratedObject pad;
                        pad.id = OBJ_PAD_YELLOW;
                        pad.x = x;
                        pad.y = GROUND_Y + 18.f;
                        objs.push_back(pad);

                        GeneratedObject sp;
                        sp.id = OBJ_SPIKE_UP;
                        sp.x = x + GRID * 2;
                        sp.y = GROUND_Y + 30.f;
                        objs.push_back(sp);

                        vy = 540.f;
                        onGround = false;
                        lastObstacleX = x + GRID * 4;
                    } else if (cfg.orbMode > 0) {
                        GeneratedObject orb;
                        orb.id = (cfg.orbMode == 2 && rng() % 3 == 0) ? OBJ_ORB_GREEN : OBJ_ORB_YELLOW;
                        orb.x = x + GRID * 2;
                        orb.y = GROUND_Y + 75.f;
                        objs.push_back(orb);

                        GeneratedObject sp;
                        sp.id = OBJ_SPIKE_UP;
                        sp.x = x + GRID * 2;
                        sp.y = GROUND_Y + 30.f;
                        objs.push_back(sp);

                        lastObstacleX = x + GRID * 4;
                    }
                }
            } else if (isFlightOrCorridorMode(currentMode)) {
                float phase = (x - genStartX) / (beatX * 2.4f);
                float maxAmp = cfg.antiBlindJump ? 45.f : 65.f;
                float desiredY = targetCorridorY + std::sin(phase) * maxAmp;
                simY += (desiredY - simY) * 0.35f;

                float halfGap = std::max(54.f, 82.f - diffRating * 2.0f + safeBuffer * 0.35f);
                float floorTop = snapGrid(simY - halfGap);
                float ceilBot  = snapGrid(simY + halfGap);

                if (floorTop >= GROUND_Y + 15.f) {
                    decorateBlockColumn(objs, x, floorTop, GROUND_Y + 15.f, cfg, (colCounter % 4 == 0), remainingBudget());
                }
                if (ceilBot <= 360.f) {
                    decorateBlockColumn(objs, x, ceilBot + 30.f, ceilBot, cfg, false, remainingBudget());
                }
            } else {
                // Ball / Spider gravity flip rhythm
                float actionStep = std::max(subBeatX, minClickSpacingX);
                if ((x - lastObstacleX) >= actionStep) {
                    bool flipUp = cfg.allowGravityPortals && (simY < 100.f);
                    float nextY = flipUp ? 195.f : (GROUND_Y + 15.f);
                    if (flipUp) {
                        for (int k = 0; k < 3; ++k) {
                            decorateBlockColumn(objs, x + GRID * k, 240.f, 210.f, cfg, false, remainingBudget());
                        }
                    } else {
                        for (int k = 0; k < 3; ++k) {
                            decorateBlockColumn(objs, x + GRID * k, 45.f, GROUND_Y + 15.f, cfg, false, remainingBudget());
                        }
                    }
                    simY = nextY;
                    lastObstacleX = x + GRID * 3;
                }
            }
            colCounter++;
        }
    }

    if (cfg.placeEndWall && remainingBudget() > 6) {
        for (float y = 15.f; y <= 330.f; y += GRID) {
            GeneratedObject wall;
            wall.id = OBJ_BLOCK_BEVEL;
            wall.x = genEndX + GRID * 2;
            wall.y = y;
            objs.push_back(wall);
        }
    }

    addBeatColorPulses(objs, genStartX, genEndX, beatX, cfg, remainingBudget());

    outObjectCount = static_cast<int>(objs.size());
    return serializeObjects(objs);
}
