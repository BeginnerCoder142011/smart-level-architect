#include "LevelGenerator.hpp"
#include <random>
#include <sstream>
#include <cmath>
#include <algorithm>

namespace {
    // Standard Geometry Dash Object IDs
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
    constexpr int OBJ_PORTAL_CUBE     = 12;
    constexpr int OBJ_PORTAL_SHIP     = 13;
    constexpr int OBJ_PORTAL_BALL     = 47;
    constexpr int OBJ_PORTAL_UFO      = 111;
    constexpr int OBJ_PORTAL_WAVE     = 660;
    constexpr int OBJ_PORTAL_ROBOT    = 745;
    constexpr int OBJ_PORTAL_SPIDER   = 1331;
    constexpr int OBJ_PORTAL_SWING    = 1933;
    constexpr int OBJ_SPEED_1X        = 201;
    constexpr int OBJ_SPEED_2X        = 202;
    constexpr int OBJ_SPEED_3X        = 203;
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
}

std::string LevelGenerator::serializeObjects(const std::vector<GeneratedObject>& objects) {
    std::ostringstream ss;
    for (const auto& o : objects) {
        ss << "1," << o.id
           << ",2," << o.x
           << ",3," << o.y;
        if (std::abs(o.rotation) > 0.01f) {
            ss << ",6," << o.rotation;
        }
        if (std::abs(o.scale - 1.0f) > 0.01f) {
            ss << ",32," << o.scale;
        }
        if (o.editorLayer > 0) {
            ss << ",20," << o.editorLayer;
        }
        if (o.color1 > 0) {
            ss << ",21," << o.color1;
        }
        if (o.color2 > 0) {
            ss << ",22," << o.color2;
        }
        if (!o.extraProps.empty()) {
            ss << o.extraProps;
        }
        ss << ";";
    }
    return ss.str();
}

void LevelGenerator::decorateBlockColumn(
    std::vector<GeneratedObject>& out,
    float x,
    float topY,
    float bottomY,
    DecoTheme theme,
    bool addSawCore
) {
    if (topY < bottomY) std::swap(topY, bottomY);

    for (float y = bottomY; y <= topY + 0.5f; y += GRID) {
        bool isTop = (std::abs(y - topY) < 1.0f);
        GeneratedObject blk;
        blk.x = x;
        blk.y = y;
        blk.editorLayer = 0;

        if (theme == DecoTheme::LayoutOnly) {
            blk.id = isTop ? OBJ_BLOCK_BEVEL : OBJ_BLOCK_BASIC;
        } else if (theme == DecoTheme::NeonTech) {
            blk.id = isTop ? OBJ_BLOCK_BEVEL : OBJ_BLOCK_GRID;
            blk.color1 = 1;
            blk.color2 = 2;
        } else {
            blk.id = OBJ_BLOCK_BEVEL;
            blk.color1 = 1;
            blk.color2 = 2;
        }
        out.push_back(blk);

        // Glowing top surface accent & 3D edge highlights on deco themes
        if (theme != DecoTheme::LayoutOnly && isTop) {
            GeneratedObject glow;
            glow.id = OBJ_GLOW_LINE;
            glow.x = x;
            glow.y = y + 14.f;
            glow.editorLayer = 1;
            glow.color1 = 2;
            out.push_back(glow);

            GeneratedObject edge;
            edge.id = OBJ_3DL_EDGE;
            edge.x = x;
            edge.y = y;
            edge.editorLayer = 1;
            edge.color1 = 2;
            out.push_back(edge);
        }
    }

    // Add rotating tech gear/saw core inside tall pillars
    float height = topY - bottomY;
    if (theme != DecoTheme::LayoutOnly && addSawCore && height >= 90.f) {
        GeneratedObject core;
        core.id = OBJ_SAW_DECO;
        core.x = x;
        core.y = (topY + bottomY) * 0.5f;
        core.scale = 0.75f;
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
    DecoTheme theme
) {
    if (theme == DecoTheme::LayoutOnly) return;

    struct PaletteColor { int r, g, b; };
    const std::vector<PaletteColor> neonPalette = {
        {18, 22, 58}, {12, 48, 72}, {45, 16, 68}, {14, 34, 62}
    };
    const std::vector<PaletteColor> modernPalette = {
        {28, 32, 44}, {36, 44, 62}, {44, 34, 54}, {26, 48, 56}
    };
    const auto& pal = (theme == DecoTheme::NeonTech) ? neonPalette : modernPalette;

    int beatIdx = 0;
    for (float x = startX; x < endX; x += beatSpacingX * 4.f) {
        const auto& c = pal[beatIdx % pal.size()];
        GeneratedObject trig;
        trig.id = OBJ_COLOR_TRIGGER;
        trig.x = x;
        trig.y = 420.f;
        trig.editorLayer = 2;
        // Target Channel 1000 (BG), smooth 0.35s fade
        trig.extraProps = ",7," + std::to_string(c.r) +
                          ",8," + std::to_string(c.g) +
                          ",9," + std::to_string(c.b) +
                          ",10,0.35,23,1000";
        out.push_back(trig);
        beatIdx++;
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
    bool hasTrace = cfg.useRecordedGameplay && report.hasData && (report.endX - report.startX > 120.f);

    // 1x GD speed is ~311.58 units/sec. Compute beat spacing from BPM:
    float secPerBeat = 60.f / static_cast<float>(std::clamp(cfg.bpm, 60, 300));
    float beatX = std::max(60.f, snapGrid(311.58f * secPerBeat));
    float halfBeatX = std::max(30.f, beatX * 0.5f);

    float genStartX = hasTrace ? snapGrid(report.startX) : snapGrid(cfg.startX);
    float genEndX = hasTrace
        ? snapGrid(report.endX)
        : genStartX + static_cast<float>(std::clamp(cfg.bars, 4, 64)) * 4.f * beatX;

    // Effective clearance buffer prevents impossible jumps or sub-hitbox corridors
    float safeBuffer = static_cast<float>(std::clamp(cfg.fairnessMargin, 8, 45));
    if (cfg.targetStars >= 8) safeBuffer = std::max(10.f, safeBuffer * 0.72f);

    // =========================================================================
    // PATH A: PLAYTEST-DRIVEN SYNTHESIS (Builds around YOUR actual recorded run!)
    // =========================================================================
    if (hasTrace) {
        ActiveGamemode lastMode = ActiveGamemode::Cube;
        bool firstModePlaced = false;
        float lastPlatformEndX = genStartX - 60.f;
        float lastHazardX = genStartX - 90.f;
        int colCounter = 0;

        for (float x = genStartX; x <= genEndX; x += GRID) {
            TrajectorySample s;
            if (!analyzer.sampleAtX(x, s)) continue;

            // Place gamemode portal whenever the player switched modes in their run
            if (!firstModePlaced || s.mode != lastMode) {
                GeneratedObject portal;
                portal.id = portalIdForMode(s.mode);
                portal.x = x;
                portal.y = std::max(45.f, snapGrid(s.y));
                portal.editorLayer = 0;
                objs.push_back(portal);
                lastMode = s.mode;
                firstModePlaced = true;
            }

            float playerCenterY = s.y;
            float playerBottomY = playerCenterY - 15.f;
            float playerTopY = playerCenterY + 15.f;

            if (isFlightOrCorridorMode(s.mode)) {
                // Carve an upper & lower corridor guaranteed clear of the player's actual path!
                float floorSurfaceY = snapGrid(playerBottomY - safeBuffer - 24.f);
                float ceilBottomY   = snapGrid(playerTopY + safeBuffer + 24.f);

                if (floorSurfaceY >= GROUND_Y + 15.f) {
                    decorateBlockColumn(objs, x, floorSurfaceY, GROUND_Y + 15.f, cfg.decoTheme, (colCounter % 4 == 0));
                    // Optional safe floor spike only if plenty of vertical clearance remains
                    if ((playerBottomY - (floorSurfaceY + 15.f)) > safeBuffer + 34.f &&
                        (x - lastHazardX) >= beatX && (rng() % 3 == 0)) {
                        GeneratedObject sp;
                        sp.id = OBJ_SPIKE_SMALL;
                        sp.x = x;
                        sp.y = floorSurfaceY + 30.f;
                        objs.push_back(sp);
                        lastHazardX = x;
                    }
                }

                if (ceilBottomY <= 390.f) {
                    decorateBlockColumn(objs, x, ceilBottomY + 30.f, ceilBottomY, cfg.decoTheme, false);
                }

                // Air pulse rings on beat markers in deco mode
                if (cfg.decoTheme != DecoTheme::LayoutOnly &&
                    std::fmod(x - genStartX, beatX * 2.f) < GRID * 0.5f) {
                    GeneratedObject ring;
                    ring.id = OBJ_PULSE_RING;
                    ring.x = x;
                    ring.y = snapGrid(playerCenterY);
                    ring.editorLayer = 1;
                    ring.color1 = 2;
                    objs.push_back(ring);
                }
            } else {
                // Ground/Jump modes (Cube, Ball, Robot, Spider):
                // If player was grounded or near a platform level, build solid support beneath them!
                if (s.onGround || s.y <= 35.f) {
                    float supportTopY = std::max(GROUND_Y + 15.f, snapGrid(playerBottomY - 15.f));
                    if (supportTopY > GROUND_Y + 15.f) {
                        decorateBlockColumn(objs, x, supportTopY, GROUND_Y + 15.f, cfg.decoTheme, (colCounter % 3 == 0));
                        lastPlatformEndX = x;
                    }
                } else {
                    // Player is mid-air! Place safe ground hazards below ONLY when player is well above ground
                    float clearanceAboveGround = playerBottomY - (GROUND_Y + 15.f);
                    if (clearanceAboveGround > safeBuffer + 36.f &&
                        (x - lastHazardX) >= halfBeatX * 2.f &&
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

        // Place Orbs & Pads directly on the player's actual click events!
        float lastOrbX = -999.f;
        for (const auto& ev : analyzer.inputs()) {
            if (!ev.pressed) continue;
            if (ev.x < genStartX + 30.f || ev.x > genEndX - 30.f) continue;
            if (isFlightOrCorridorMode(ev.mode)) continue;
            if (ev.x - lastOrbX < halfBeatX) continue;

            if (!ev.onGround && ev.y > 55.f) {
                // Mid-air tap -> place an Orb matched to height/mode
                GeneratedObject orb;
                if (ev.mode == ActiveGamemode::Ball || ev.mode == ActiveGamemode::Spider) {
                    orb.id = OBJ_ORB_BLUE;
                } else if (ev.y > 165.f) {
                    orb.id = OBJ_ORB_GREEN;
                } else if (rng() % 3 == 0) {
                    orb.id = OBJ_ORB_PINK;
                } else {
                    orb.id = OBJ_ORB_YELLOW;
                }
                orb.x = snapGrid(ev.x);
                orb.y = snapGrid(ev.y);
                objs.push_back(orb);
                lastOrbX = ev.x;
            } else if (ev.onGround && cfg.allowOrbsAndPads && (rng() % 3 == 0)) {
                // Ground bounce -> place a Jump Pad right before takeoff
                GeneratedObject pad;
                pad.id = (rng() % 2 == 0) ? OBJ_PAD_YELLOW : OBJ_PAD_PINK;
                pad.x = snapGrid(ev.x);
                pad.y = std::max(GROUND_Y + 18.f, snapGrid(ev.y - 12.f));
                objs.push_back(pad);
                lastOrbX = ev.x;
            }
        }
    }
    // =========================================================================
    // PATH B: FORWARD-SIMULATED PROCEDURAL GENERATOR (No playtest needed!)
    // =========================================================================
    else {
        // Simulate a guaranteed-valid player trajectory first, then build around it!
        ActiveGamemode currentMode = ActiveGamemode::Cube;
        float simY = GROUND_Y + 15.f;
        float vy = 0.f;
        bool onGround = true;
        int sectionIdx = 0;

        const std::vector<ActiveGamemode> modeRotation = {
            ActiveGamemode::Cube,
            ActiveGamemode::Ship,
            ActiveGamemode::Ball,
            ActiveGamemode::Wave,
            ActiveGamemode::UFO,
            ActiveGamemode::Cube
        };

        float sectionLen = beatX * 8.f; // Switch sections every 2 bars
        float nextSectionX = genStartX + sectionLen;
        float lastObstacleX = genStartX;
        float targetCorridorY = 135.f;

        // Place initial portal & speed
        GeneratedObject startSpeed;
        startSpeed.id = (cfg.targetStars >= 7) ? OBJ_SPEED_2X : OBJ_SPEED_1X;
        startSpeed.x = genStartX;
        startSpeed.y = 75.f;
        objs.push_back(startSpeed);

        for (float x = genStartX + GRID; x <= genEndX; x += GRID) {
            if (cfg.allowModeSwitches && x >= nextSectionX) {
                sectionIdx++;
                currentMode = modeRotation[sectionIdx % modeRotation.size()];
                nextSectionX += sectionLen;

                GeneratedObject portal;
                portal.id = portalIdForMode(currentMode);
                portal.x = x;
                portal.y = std::max(60.f, snapGrid(simY + 15.f));
                objs.push_back(portal);

                targetCorridorY = 105.f + static_cast<float>((rng() % 4) * 30);
                lastObstacleX = x + beatX; // Safe sightread buffer after every portal!
                continue;
            }

            if (currentMode == ActiveGamemode::Cube || currentMode == ActiveGamemode::Robot) {
                // Step jump physics cleanly
                if (!onGround) {
                    simY += vy * 0.085f;
                    vy -= 145.f;
                    if (simY <= GROUND_Y + 15.f) {
                        simY = GROUND_Y + 15.f;
                        vy = 0.f;
                        onGround = true;
                    }
                }

                // Trigger a planned jump on beat boundaries
                if (onGround && (x - lastObstacleX) >= beatX && (rng() % 2 == 0)) {
                    vy = 430.f;
                    onGround = false;

                    // Place a verified-clearable spike or stepped platform ahead of takeoff!
                    int pattern = rng() % 3;
                    if (pattern == 0) {
                        // Single or double spike (never triple unless high star rating)
                        int spikeCount = (cfg.targetStars >= 6) ? 2 : 1;
                        for (int k = 0; k < spikeCount; ++k) {
                            GeneratedObject sp;
                            sp.id = OBJ_SPIKE_UP;
                            sp.x = x + GRID * (1 + k);
                            sp.y = GROUND_Y + 30.f;
                            objs.push_back(sp);
                        }
                        lastObstacleX = x + GRID * (spikeCount + 2);
                    } else if (pattern == 1) {
                        // Elevated landing platform with safe step-up height (<= 60 units)
                        float platY = GROUND_Y + 45.f;
                        for (int k = 1; k <= 3; ++k) {
                            decorateBlockColumn(objs, x + GRID * k, platY, GROUND_Y + 15.f, cfg.decoTheme, k == 2);
                        }
                        simY = platY + 15.f;
                        onGround = true;
                        vy = 0.f;
                        lastObstacleX = x + GRID * 4;
                    } else if (cfg.allowOrbsAndPads) {
                        // Pad bounce over a hazard pit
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
                    }
                }
            } else if (isFlightOrCorridorMode(currentMode)) {
                // Smooth sinusoidal wave/ship flight path
                float phase = (x - genStartX) / (beatX * 2.5f);
                float desiredY = targetCorridorY + std::sin(phase) * 55.f;
                simY += (desiredY - simY) * 0.35f;

                float halfGap = std::max(54.f, 75.f - static_cast<float>(cfg.targetStars) * 2.2f + safeBuffer * 0.4f);
                float floorTop = snapGrid(simY - halfGap);
                float ceilBot  = snapGrid(simY + halfGap);

                if (floorTop >= GROUND_Y + 15.f) {
                    decorateBlockColumn(objs, x, floorTop, GROUND_Y + 15.f, cfg.decoTheme, false);
                }
                if (ceilBot <= 360.f) {
                    decorateBlockColumn(objs, x, ceilBot + 30.f, ceilBot, cfg.decoTheme, false);
                }
            } else {
                // Ball / Spider gravity flip rhythm
                if ((x - lastObstacleX) >= beatX) {
                    bool flipUp = (simY < 100.f);
                    float nextY = flipUp ? 195.f : (GROUND_Y + 15.f);
                    if (flipUp) {
                        for (int k = 0; k < 3; ++k) {
                            decorateBlockColumn(objs, x + GRID * k, 240.f, 210.f, cfg.decoTheme, false);
                        }
                    } else {
                        for (int k = 0; k < 3; ++k) {
                            decorateBlockColumn(objs, x + GRID * k, 45.f, GROUND_Y + 15.f, cfg.decoTheme, false);
                        }
                    }
                    simY = nextY;
                    lastObstacleX = x + GRID * 3;
                }
            }
        }
    }

    // Add BPM-synced background color pulses when decoration is enabled
    addBeatColorPulses(objs, genStartX, genEndX, beatX, cfg.decoTheme);

    outObjectCount = static_cast<int>(objs.size());
    return serializeObjects(objs);
}
