#pragma once
#include "GameplayAnalyzer.hpp"
#include <string>
#include <vector>

struct GenerationConfig {
    float startX = 300.f;
    int bars = 16;              // Length in musical bars (4 beats per bar)
    int bpm = 130;              // Song BPM for beat-aligned portals, orbs, and pulses
    int targetStars = 5;        // 2..10 (auto-filled from gameplay analyzer if desired)
    int fairnessMargin = 18;    // Safe clearance in editor units (>= 10 prevents impossible gaps)
    DecoTheme decoTheme = DecoTheme::NeonTech;
    bool useRecordedGameplay = true;
    bool allowModeSwitches = true;
    bool allowOrbsAndPads = true;
    unsigned int seed = 0;
};

struct GeneratedObject {
    int id = 1;
    float x = 0.f;
    float y = 0.f;
    float rotation = 0.f;
    float scale = 1.0f;
    int editorLayer = 0;
    int color1 = 0;
    int color2 = 0;
    std::string extraProps; // Raw GD object key-value pairs (e.g. ",7,255,8,120,9,255,10,0.25,23,1001")
};

class LevelGenerator {
public:
    // Generates a complete GD object string ready for LevelEditorLayer::createObjectsFromString
    static std::string generateLevelString(
        const GenerationConfig& cfg,
        const GameplayAnalyzer& analyzer,
        int& outObjectCount
    );

private:
    static std::string serializeObjects(const std::vector<GeneratedObject>& objects);
    static void decorateBlockColumn(
        std::vector<GeneratedObject>& out,
        float x,
        float topY,
        float bottomY,
        DecoTheme theme,
        bool addSawCore
    );
    static void addBeatColorPulses(
        std::vector<GeneratedObject>& out,
        float startX,
        float endX,
        float beatSpacingX,
        DecoTheme theme
    );
};
