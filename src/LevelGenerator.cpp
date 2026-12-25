#include "LevelGenerator.hpp"
#include <random>
#include <sstream>
#include <cmath>
#include <algorithm>

namespace {
    constexpr int OBJ_BLOCK_BASIC     = 1;
    constexpr int OBJ_BLOCK_GRID      = 2;
    constexpr int OBJ_BLOCK_BEVEL     = 5;
    constexpr int OBJ_SPIKE_UP        = 8;
    constexpr int OBJ_SPIKE_SMALL     = 39;
    constexpr int OBJ_PAD_YELLOW      = 35;
    constexpr int OBJ_PAD_PINK        = 140;
    constexpr int OBJ_PAD_BLUE        = 67;
    constexpr int OBJ_ORB_YELLOW      = 36;
    constexpr int OBJ_ORB_PINK        = 141;
    constexpr int OBJ_ORB_BLUE        = 84;
    constexpr int OBJ_ORB_GREEN       = 1022;
    constexpr int OBJ_PORTAL_GRAV_UP  = 11;
    constexpr int OBJ_PORTAL_GRAV_DN  = 10;
    constexpr int OBJ_PORTAL_CUBE     = 12;
    constexpr int OBJ_PORTAL_SHIP     = 13;
    constexpr int OBJ_PORTAL_MIRROR_N = 45;
    constexpr int OBJ_PORTAL_MIRROR_F = 46;
    constexpr int OBJ_PORTAL_BALL     = 47;
    constexpr int OBJ_PORTAL_MINI     = 101;
    constexpr int OBJ_PORTAL_NORMAL   = 99;
    constexpr int OBJ_PORTAL_UFO      = 111;
    constexpr int OBJ_PORTAL_DUAL_ON  = 286;
    constexpr int OBJ_PORTAL_DUAL_OFF = 287;
    constexpr int OBJ_PORTAL_WAVE     = 660;
    constexpr int OBJ_PORTAL_ROBOT    = 745;
    constexpr int OBJ_PORTAL_SPIDER   = 1331;
    constexpr int OBJ_PORTAL_SWING    = 1933;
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
    constexpr int OBJ_ZOOM_TRIGGER    = 1913;
    constexpr int OBJ_SHAKE_TRIGGER   = 1520;
    constexpr int OBJ_REVERSE_TRIGGER = 1917;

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
            default: return 311.58f;
        }
    }

    int speedPortalID(int speedIdx) {
        switch (speedIdx) {
            case 0: return OBJ_SPEED_05X;
            case 1: return OBJ_SPEED_1X;
            case 2: return OBJ_SPEED_2X;
            case 3: return OBJ_SPEED_3X;
            case 4: return OBJ_SPEED_4X;
            default: return OBJ_SPEED_1X;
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

    std::string serializeObjects(const std::vector<GeneratedObject>& objects) {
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

    void decorateColumn(
        std::vector<GeneratedObject>& out,
        float x,
        float topY,
        float bottomY,
        const GenerationConfig& cfg,
        bool allowCore
    ) {
        if (static_cast<int>(out.size()) >= cfg.maxObjectsCap) return;
        if (topY < bottomY) std::swap(topY, bottomY);

        for (float y = bottomY; y <= topY + 0.5f; y += GRID) {
            if (static_cast<int>(out.size()) >= cfg.maxObjectsCap) break;
            bool isTop = (std::abs(y - topY) < 1.0f);
            GeneratedObject blk;
            blk.x = x;
            blk.y = y;
            blk.editorLayer = 0;

            switch (cfg.decoTheme) {
                case DecoTheme::LayoutOnly:
                    blk.id = isTop ? OBJ_BLOCK_BEVEL : OBJ_BLOCK_BASIC;
                    break;
                case DecoTheme::Classic19:
                    blk.id = isTop ? OBJ_BLOCK_BASIC : OBJ_BLOCK_GRID;
                    blk.color1 = 1;
                    break;
                case DecoTheme::MinimalClean:
                    blk.id = OBJ_BLOCK_BEVEL;
                    blk.color1 = 1;
                    break;
                default:
                    blk.id = isTop ? OBJ_BLOCK_BEVEL : OBJ_BLOCK_GRID;
                    blk.color1 = 1;
                    blk.color2 = 2;
                    break;
            }
            out.push_back(blk);

            if (cfg.decoTheme != DecoTheme::LayoutOnly && isTop && cfg.decoBevelAnd3DL) {
                if (static_cast<int>(out.size()) + 2 <= cfg.maxObjectsCap) {
                    GeneratedObject glow;
                    glow.id = OBJ_GLOW_LINE;
                    glow.x = x;
                    glow.y = y + 14.f;
                    glow.editorLayer = 1;
                    glow.color1 = 2;
                    out.push_back(glow);

                    if (cfg.decoDensityIdx >= 1) {
                        GeneratedObject edge;
                        edge.id = OBJ_3DL_EDGE;
                        edge.x = x;
                        edge.y = y;
                        edge.editorLayer = 1;
                        edge.color1 = 2;
                        out.push_back(edge);
                    }
                }
            }
        }

        float height = topY - bottomY;
        if (cfg.decoTheme != DecoTheme::LayoutOnly &&
            cfg.decoSawCores && allowCore && height >= 90.f &&
            static_cast<int>(out.size()) < cfg.maxObjectsCap) {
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
}

const char* LevelGenerator::getDifficultyName(int idx) {
    static const char* kNames[14] = {
        "Auto 1*", "Easy 2*", "Normal 3*", "Hard 4*", "Hard 5*",
        "Harder 6*", "Harder 7*", "Insane 8*", "Insane 9*",
        "Easy Demon 10*", "Medium Demon 10*", "Hard Demon 10*",
        "Insane Demon 10*", "Extreme Demon 10*"
    };
    return kNames[std::clamp(idx, 0, 13)];
}

const char* LevelGenerator::getLengthCategory(int seconds) {
    if (seconds < 10) return "Tiny (<10s)";
    if (seconds < 30) return "Short (10-29s)";
    if (seconds < 60) return "Medium (30-59s)";
    if (seconds < 120) return "Long (1m-1m59s)";
    return "XL (2m+)";
}

const char* LevelGenerator::getDecoThemeName(DecoTheme theme) {
    switch (theme) {
        case DecoTheme::LayoutOnly:     return "Layout Only (No Deco)";
        case DecoTheme::NeonTech:       return "Neon Tech";
        case DecoTheme::ModernGlow:     return "Modern Glow";
        case DecoTheme::Classic19:      return "1.9 Classic";
        case DecoTheme::CyberSynthwave: return "Cyber Synthwave";
        case DecoTheme::MinimalClean:   return "Minimalist Clean";
    }
    return "Neon Tech";
}

int LevelGenerator::estimateObjectCount(const GenerationConfig& cfg) {
    float speed = speedUnitsPerSec(cfg.startSpeedIdx);
    float secPerBeat = 60.f / static_cast<float>(std::clamp(cfg.bpm, 60, 300));
    float totalSec = (cfg.lengthMode == LengthMode::ExactBars)
        ? (cfg.exactBars * 4.f * secPerBeat)
        : static_cast<float>(cfg.exactSeconds);

    float cols = (totalSec * speed) / GRID;
    float perCol = (cfg.decoTheme == DecoTheme::LayoutOnly) ? 1.8f : (2.6f + cfg.decoDensityIdx * 0.9f);
    int est = static_cast<int>(cols * perCol);
    return std::min(est, cfg.maxObjectsCap);
}

std::string LevelGenerator::generateLevelString(
    const GenerationConfig& cfg,
    const GameplayAnalyzer& analyzer,
    int& outObjectCount
) {
    std::vector<GeneratedObject> objs;
    objs.reserve(std::min(cfg.maxObjectsCap, 8000));

    unsigned int seed = cfg.seed ? cfg.seed : std::random_device{}();
    std::mt19937 rng(seed);

    auto report = analyzer.analyze();
    bool hasTrace = (cfg.lengthMode == LengthMode::FromPlaytest || cfg.useRecordedGameplay) &&
                    report.hasData && (report.endX - report.startX > 120.f);

    float speed = speedUnitsPerSec(cfg.startSpeedIdx);
    float secPerBeat = 60.f / static_cast<float>(std::clamp(cfg.bpm, 60, 300));
    float beatX = std::max(60.f, snapGrid(speed * secPerBeat));
    float stepX = std::max(30.f, beatX / static_cast<float>(std::clamp(cfg.beatSubdivision, 1, 4)));

    float genStartX = hasTrace ? snapGrid(report.startX) : snapGrid(cfg.startX);
    float genEndX = genStartX + 2400.f;

    if (hasTrace) {
        genEndX = snapGrid(report.endX);
    } else if (cfg.lengthMode == LengthMode::ExactBars) {
        genEndX = genStartX + static_cast<float>(std::clamp(cfg.exactBars, 4, 128)) * 4.f * beatX;
    } else {
        genEndX = genStartX + static_cast<float>(std::clamp(cfg.exactSeconds, 5, 240)) * speed;
    }

    float safeBuffer = static_cast<float>(std::clamp(cfg.fairnessMargin, 8, 45));
    if (cfg.difficultyIdx >= 9) safeBuffer = std::max(9.f, safeBuffer * 0.72f);

    // Build enabled gamemode pool
    std::vector<ActiveGamemode> modePool;
    if (cfg.enableCube)   modePool.push_back(ActiveGamemode::Cube);
    if (cfg.enableShip)   modePool.push_back(ActiveGamemode::Ship);
    if (cfg.enableBall)   modePool.push_back(ActiveGamemode::Ball);
    if (cfg.enableUFO)    modePool.push_back(ActiveGamemode::UFO);
    if (cfg.enableWave)   modePool.push_back(ActiveGamemode::Wave);
    if (cfg.enableRobot)  modePool.push_back(ActiveGamemode::Robot);
    if (cfg.enableSpider) modePool.push_back(ActiveGamemode::Spider);
    if (cfg.enableSwing)  modePool.push_back(ActiveGamemode::Swing);
    if (modePool.empty()) modePool.push_back(ActiveGamemode::Cube);

    if (cfg.modeRotationStyle == 1) {
        // Classic 2.1 filter
        modePool.erase(std::remove_if(modePool.begin(), modePool.end(),
            [](ActiveGamemode m) { return m == ActiveGamemode::Swing; }), modePool.end());
        if (modePool.empty()) modePool.push_back(ActiveGamemode::Cube);
    } else if (cfg.modeRotationStyle == 3 && modePool.size() > 1) {
        modePool.resize(1);
    }

    // Starting speed portal
    GeneratedObject startSpd;
    startSpd.id = speedPortalID(cfg.startSpeedIdx);
    startSpd.x = genStartX;
    startSpd.y = 75.f;
    objs.push_back(startSpd);

    // =========================================================================
    // PATH A: PLAYTEST-DRIVEN GENERATION (Builds around YOUR recorded gameplay)
    // =========================================================================
    if (hasTrace) {
        ActiveGamemode lastMode = ActiveGamemode::Cube;
        bool firstMode = false;
        float lastPlatX = genStartX - 60.f;
        float lastHazX = genStartX - 90.f;
        int col = 0;

        for (float x = genStartX; x <= genEndX; x += GRID) {
            if (static_cast<int>(objs.size()) >= cfg.maxObjectsCap) break;
            TrajectorySample s;
            if (!analyzer.sampleAtX(x, s)) continue;

            if (!firstMode || s.mode != lastMode) {
                GeneratedObject portal;
                portal.id = portalIdForMode(s.mode);
                portal.x = x;
                portal.y = std::max(45.f, snapGrid(s.y));
                objs.push_back(portal);
                lastMode = s.mode;
                firstMode = true;
            }

            float pBot = s.y - 15.f;
            float pTop = s.y + 15.f;

            if (isFlightOrCorridorMode(s.mode)) {
                float floorY = snapGrid(pBot - safeBuffer - 24.f);
                float ceilY  = snapGrid(pTop + safeBuffer + 24.f);

                if (floorY >= GROUND_Y + 15.f) {
                    decorateColumn(objs, x, floorY, GROUND_Y + 15.f, cfg, (col % 4 == 0));
                    if ((pBot - (floorY + 15.f)) > safeBuffer + 34.f &&
                        (x - lastHazX) >= beatX && cfg.difficultyIdx > 0 && (rng() % 3 == 0)) {
                        GeneratedObject sp;
                        sp.id = OBJ_SPIKE_SMALL;
                        sp.x = x;
                        sp.y = floorY + 30.f;
                        objs.push_back(sp);
                        lastHazX = x;
                    }
                }
                if (ceilY <= 390.f) {
                    decorateColumn(objs, x, ceilY + 30.f, ceilY, cfg, false);
                }
                if (cfg.decoTheme != DecoTheme::LayoutOnly && cfg.decoPulseRings &&
                    std::fmod(x - genStartX, beatX * 2.f) < GRID * 0.5f) {
                    GeneratedObject ring;
                    ring.id = OBJ_PULSE_RING;
                    ring.x = x;
                    ring.y = snapGrid(s.y);
                    ring.editorLayer = 1;
                    ring.color1 = 2;
                    objs.push_back(ring);
                }
            } else {
                if (s.onGround || s.y <= 35.f) {
                    float topY = std::max(GROUND_Y + 15.f, snapGrid(pBot - 15.f));
                    if (topY > GROUND_Y + 15.f) {
                        decorateColumn(objs, x, topY, GROUND_Y + 15.f, cfg, (col % 3 == 0));
                        lastPlatX = x;
                    }
                } else if (cfg.difficultyIdx > 0) {
                    float clearance = pBot - (GROUND_Y + 15.f);
                    if (clearance > safeBuffer + 36.f &&
                        (x - lastHazX) >= stepX * 2.f &&
                        (x - lastPlatX) >= GRID * 2.f) {
                        GeneratedObject sp;
                        sp.id = OBJ_SPIKE_UP;
                        sp.x = x;
                        sp.y = GROUND_Y + 30.f;
                        objs.push_back(sp);
                        lastHazX = x;
                    }
                }
            }
            col++;
        }

        float lastOrbX = -999.f;
        for (const auto& ev : analyzer.inputs()) {
            if (static_cast<int>(objs.size()) >= cfg.maxObjectsCap) break;
            if (!ev.pressed || ev.x < genStartX + 30.f || ev.x > genEndX - 30.f) continue;
            if (isFlightOrCorridorMode(ev.mode) || ev.x - lastOrbX < stepX) continue;

            if (!ev.onGround && ev.y > 55.f && cfg.orbStyleIdx > 0) {
                GeneratedObject orb;
                if (ev.mode == ActiveGamemode::Ball || ev.mode == ActiveGamemode::Spider) orb.id = OBJ_ORB_BLUE;
                else if (ev.y > 165.f && cfg.orbStyleIdx >= 2) orb.id = OBJ_ORB_GREEN;
                else if (cfg.orbStyleIdx >= 2 && (rng() % 3 == 0)) orb.id = OBJ_ORB_PINK;
                else orb.id = OBJ_ORB_YELLOW;
                orb.x = snapGrid(ev.x);
                orb.y = snapGrid(ev.y);
                objs.push_back(orb);
                lastOrbX = ev.x;
            } else if (ev.onGround && cfg.padStyleIdx > 0 && (rng() % 3 == 0)) {
                GeneratedObject pad;
                pad.id = (cfg.padStyleIdx >= 2 && rng() % 3 == 0) ? OBJ_PAD_PINK : OBJ_PAD_YELLOW;
                pad.x = snapGrid(ev.x);
                pad.y = std::max(GROUND_Y + 18.f, snapGrid(ev.y - 12.f));
                objs.push_back(pad);
                lastOrbX = ev.x;
            }
        }
    }
    // =========================================================================
    // PATH B: FORWARD-SIMULATED PROCEDURAL GENERATOR
    // =========================================================================
    else {
        ActiveGamemode currentMode = modePool[0];
        float simY = GROUND_Y + 15.f;
        float vy = 0.f;
        bool onGround = true;
        bool dualActive = false;
        int sectionIdx = 0;

        float sectionLen = beatX * 8.f;
        float nextSectionX = genStartX + sectionLen;
        float portalSightreadBuffer = beatX * (0.5f + 0.5f * cfg.portalBufferIdx);
        float lastObstacleX = genStartX + portalSightreadBuffer;
        float targetCorridorY = 135.f;

        // Place initial gamemode portal if not Cube
        if (currentMode != ActiveGamemode::Cube) {
            GeneratedObject p0;
            p0.id = portalIdForMode(currentMode);
            p0.x = genStartX + GRID;
            p0.y = 75.f;
            objs.push_back(p0);
        }

        // Density probability multiplier
        float densityChance = 0.45f + cfg.gameplayDensityIdx * 0.16f;

        for (float x = genStartX + GRID * 2.f; x <= genEndX; x += GRID) {
            if (static_cast<int>(objs.size()) >= cfg.maxObjectsCap) break;

            // Section transition
            if (x >= nextSectionX) {
                sectionIdx++;
                nextSectionX += sectionLen;

                if (modePool.size() > 1) {
                    currentMode = modePool[sectionIdx % modePool.size()];
                    GeneratedObject portal;
                    portal.id = portalIdForMode(currentMode);
                    portal.x = x;
                    portal.y = std::max(60.f, snapGrid(simY + 15.f));
                    objs.push_back(portal);
                }

                // Speed changes
                if (cfg.speedChangeMode > 0 && (sectionIdx % 2 == 0)) {
                    int nextSpd = cfg.startSpeedIdx;
                    if (cfg.speedChangeMode == 1) nextSpd = (sectionIdx % 4 == 2) ? std::min(4, cfg.startSpeedIdx + 1) : cfg.startSpeedIdx;
                    else if (cfg.speedChangeMode == 2) nextSpd = std::min(4, cfg.startSpeedIdx + sectionIdx / 3);
                    else nextSpd = rng() % 5;

                    GeneratedObject spPortal;
                    spPortal.id = speedPortalID(nextSpd);
                    spPortal.x = x + GRID;
                    spPortal.y = 105.f;
                    objs.push_back(spPortal);
                }

                // Dual mode toggle
                if (cfg.dualModeIdx > 0 && (sectionIdx % 3 == 2)) {
                    dualActive = !dualActive;
                    GeneratedObject dp;
                    dp.id = dualActive ? OBJ_PORTAL_DUAL_ON : OBJ_PORTAL_DUAL_OFF;
                    dp.x = x + GRID * 2.f;
                    dp.y = 90.f;
                    objs.push_back(dp);
                }

                // Size portal toggle
                if (cfg.sizePortalIdx > 0 && (sectionIdx % 2 == 1)) {
                    GeneratedObject sz;
                    sz.id = (sectionIdx % 4 == 1) ? OBJ_PORTAL_MINI : OBJ_PORTAL_NORMAL;
                    sz.x = x + GRID * 2.f;
                    sz.y = 135.f;
                    objs.push_back(sz);
                }

                // Mirror / Reverse trigger
                if (cfg.mirrorReverseIdx == 1 && (sectionIdx % 4 == 3)) {
                    GeneratedObject rev;
                    rev.id = OBJ_REVERSE_TRIGGER;
                    rev.x = x;
                    rev.y = 330.f;
                    rev.editorLayer = 2;
                    objs.push_back(rev);
                } else if (cfg.mirrorReverseIdx == 2 && (sectionIdx % 3 == 1)) {
                    GeneratedObject mir;
                    mir.id = (sectionIdx % 6 == 1) ? OBJ_PORTAL_MIRROR_F : OBJ_PORTAL_MIRROR_N;
                    mir.x = x;
                    mir.y = 120.f;
                    objs.push_back(mir);
                }

                targetCorridorY = 105.f + static_cast<float>((rng() % 4) * 30);
                lastObstacleX = x + portalSightreadBuffer;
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

                std::uniform_real_distribution<float> dist(0.f, 1.f);
                if (onGround && (x - lastObstacleX) >= stepX && dist(rng) < densityChance) {
                    vy = 430.f;
                    onGround = false;

                    int pattern = rng() % 4;
                    if (pattern == 0 && cfg.difficultyIdx > 0) {
                        int maxSpk = std::clamp(cfg.maxConsecutiveSpikes, 1, 4);
                        int spikeCount = std::min(maxSpk, 1 + cfg.difficultyIdx / 4);
                        for (int k = 0; k < spikeCount; ++k) {
                            GeneratedObject sp;
                            sp.id = OBJ_SPIKE_UP;
                            sp.x = x + GRID * (1 + k);
                            sp.y = GROUND_Y + 30.f;
                            objs.push_back(sp);
                        }
                        lastObstacleX = x + GRID * (spikeCount + 2);
                    } else if (pattern == 1 && cfg.structureStyleIdx >= 1) {
                        float platY = (cfg.structureStyleIdx == 2) ? (GROUND_Y + 75.f) : (GROUND_Y + 45.f);
                        float botY = (cfg.structureStyleIdx == 2) ? platY : (GROUND_Y + 15.f);
                        for (int k = 1; k <= 3; ++k) {
                            decorateColumn(objs, x + GRID * k, platY, botY, cfg, k == 2);
                        }
                        simY = platY + 15.f;
                        onGround = true;
                        vy = 0.f;
                        lastObstacleX = x + GRID * 4;
                    } else if (pattern == 2 && cfg.padStyleIdx > 0) {
                        GeneratedObject pad;
                        pad.id = OBJ_PAD_YELLOW;
                        pad.x = x;
                        pad.y = GROUND_Y + 18.f;
                        objs.push_back(pad);

                        if (cfg.difficultyIdx > 0) {
                            GeneratedObject sp;
                            sp.id = OBJ_SPIKE_UP;
                            sp.x = x + GRID * 2;
                            sp.y = GROUND_Y + 30.f;
                            objs.push_back(sp);
                        }
                        vy = 540.f;
                        onGround = false;
                        lastObstacleX = x + GRID * 4;
                    } else if (cfg.orbStyleIdx > 0) {
                        GeneratedObject orb;
                        orb.id = (cfg.orbStyleIdx >= 2 && rng() % 2 == 0) ? OBJ_ORB_PINK : OBJ_ORB_YELLOW;
                        orb.x = x + GRID * 2;
                        orb.y = GROUND_Y + 75.f;
                        objs.push_back(orb);
                        lastObstacleX = x + GRID * 4;
                    }
                }
            } else if (isFlightOrCorridorMode(currentMode)) {
                float phase = (x - genStartX) / (beatX * 2.5f);
                float desiredY = targetCorridorY + std::sin(phase) * 55.f;
                simY += (desiredY - simY) * 0.35f;

                float diffTighten = static_cast<float>(cfg.difficultyIdx) * 1.8f;
                float halfGap = std::max(52.f, 78.f - diffTighten + safeBuffer * 0.35f);
                float floorTop = snapGrid(simY - halfGap);
                float ceilBot  = snapGrid(simY + halfGap);

                if (floorTop >= GROUND_Y + 15.f) {
                    decorateColumn(objs, x, floorTop, GROUND_Y + 15.f, cfg, false);
                }
                if (ceilBot <= 360.f && (cfg.structureStyleIdx == 3 || currentMode == ActiveGamemode::Wave || currentMode == ActiveGamemode::Ship)) {
                    decorateColumn(objs, x, ceilBot + 30.f, ceilBot, cfg, false);
                }
            } else {
                // Ball / Spider gravity flip segments
                if ((x - lastObstacleX) >= stepX) {
                    bool flipUp = (simY < 100.f);
                    float nextY = flipUp ? 195.f : (GROUND_Y + 15.f);
                    for (int k = 0; k < 3; ++k) {
                        if (flipUp) decorateColumn(objs, x + GRID * k, 240.f, 210.f, cfg, false);
                        else decorateColumn(objs, x + GRID * k, 45.f, GROUND_Y + 15.f, cfg, false);
                    }
                    if (cfg.gravityPortalIdx >= 2 && (rng() % 3 == 0)) {
                        GeneratedObject gp;
                        gp.id = flipUp ? OBJ_PORTAL_GRAV_UP : OBJ_PORTAL_GRAV_DN;
                        gp.x = x;
                        gp.y = 120.f;
                        objs.push_back(gp);
                    }
                    simY = nextY;
                    lastObstacleX = x + GRID * 3;
                }
            }
        }
    }

    // =========================================================================
    // DECORATION TRIGGERS (BG Color Pulses + 2.2 Camera Effects)
    // =========================================================================
    if (cfg.decoTheme != DecoTheme::LayoutOnly && cfg.decoBgColorPulses) {
        struct RGB { int r, g, b; };
        std::vector<RGB> palette = { {18, 22, 58}, {12, 48, 72}, {45, 16, 68}, {14, 34, 62} };
        if (cfg.decoTheme == DecoTheme::CyberSynthwave) {
            palette = { {48, 12, 62}, {78, 16, 58}, {22, 18, 72}, {16, 56, 78} };
        } else if (cfg.decoTheme == DecoTheme::Classic19) {
            palette = { {20, 40, 110}, {25, 65, 130}, {35, 30, 105}, {20, 50, 120} };
        }

        int idx = 0;
        for (float x = genStartX; x < genEndX; x += beatX * 4.f) {
            if (static_cast<int>(objs.size()) >= cfg.maxObjectsCap) break;
            const auto& c = palette[idx % palette.size()];
            GeneratedObject trig;
            trig.id = OBJ_COLOR_TRIGGER;
            trig.x = x;
            trig.y = 420.f;
            trig.editorLayer = 2;
            trig.extraProps = ",7," + std::to_string(c.r) +
                              ",8," + std::to_string(c.g) +
                              ",9," + std::to_string(c.b) +
                              ",10,0.35,23,1000";
            objs.push_back(trig);
            idx++;
        }
    }

    if (cfg.cameraEffectIdx > 0) {
        int barCount = 0;
        for (float x = genStartX; x < genEndX; x += beatX * 8.f) {
            if (static_cast<int>(objs.size()) >= cfg.maxObjectsCap) break;
            GeneratedObject zm;
            zm.id = OBJ_ZOOM_TRIGGER;
            zm.x = x;
            zm.y = 450.f;
            zm.editorLayer = 2;
            float zoomVal = (barCount % 2 == 0) ? 1.08f : 0.96f;
            zm.extraProps = ",371," + std::to_string(zoomVal) + ",10,0.35";
            objs.push_back(zm);

            if (cfg.cameraEffectIdx >= 2 && (barCount % 2 == 0) &&
                static_cast<int>(objs.size()) < cfg.maxObjectsCap) {
                GeneratedObject shk;
                shk.id = OBJ_SHAKE_TRIGGER;
                shk.x = x;
                shk.y = 480.f;
                shk.editorLayer = 2;
                shk.extraProps = ",75,1.5,84,0.2,10,0.25";
                objs.push_back(shk);
            }
            barCount++;
        }
    }

    outObjectCount = static_cast<int>(objs.size());
    return serializeObjects(objs);
}
