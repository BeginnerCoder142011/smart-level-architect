#pragma once
#include "GameplayAnalyzer.hpp"
#include <string>
#include <vector>

enum class DecoTheme {
    LayoutOnly = 0,
    NeonTech = 1,
    ModernGlow = 2,
    Classic19 = 3,
    CyberSynthwave = 4,
    MinimalClean = 5
};

enum class LengthMode {
    ExactSeconds = 0,
    ExactBars = 1,
    FromPlaytest = 2
};

struct GenerationConfig {
    // Source & Song
    float startX = 300.f;
    bool useRecordedGameplay = false;
    int selectedSongID = 0;
    bool applySongToLevel = true;
    int bpm = 130;
    int beatSubdivision = 1;      // 1 = 1/1, 2 = 1/2, 3 = 1/3, 4 = 1/4

    // Exact Length & Speed
    LengthMode lengthMode = LengthMode::ExactSeconds;
    int exactSeconds = 45;        // 5s .. 240s
    int exactBars = 16;           // 4 .. 128 bars
    int startSpeedIdx = 1;        // 0=0.5x, 1=1x, 2=2x, 3=3x, 4=4x
    int speedChangeMode = 1;      // 0=None, 1=Chorus Boosts, 2=Progressive Ramp, 3=Dynamic

    // Granular Difficulty & Fairness
    int difficultyIdx = 4;        // 0=Auto 1* .. 13=Extreme Demon 10*
    int difficultyCurve = 1;      // 0=Flat, 1=Build-Up, 2=Drop Climax, 3=Wave Heavy
    int fairnessMargin = 18;      // 8 .. 45 units
    int maxConsecutiveSpikes = 2; // 1 .. 4
    int portalBufferIdx = 1;      // 0=0.5 beat, 1=1.0 beat, 2=1.5 beats, 3=2.0 beats
    bool allowBlindTransitions = false;

    // Object Count Budget & Density
    int maxObjectsCap = 5000;     // 500 .. 100000
    int gameplayDensityIdx = 1;   // 0=Sparse, 1=Balanced, 2=Dense, 3=Packed
    int decoDensityIdx = 1;       // 0=Minimal, 1=Standard, 2=Rich, 3=Ultra

    // Gamemodes
    int modeRotationStyle = 0;    // 0=All Modes, 1=Classic 2.1, 2=2.2 Modern, 3=Single Mode
    bool enableCube = true;
    bool enableShip = true;
    bool enableBall = true;
    bool enableUFO = true;
    bool enableWave = true;
    bool enableRobot = true;
    bool enableSpider = true;
    bool enableSwing = true;

    // Mechanics & 2.2 Features
    int orbStyleIdx = 2;          // 0=OFF, 1=Basic, 2=Full Variety, 3=Orb Chains
    int padStyleIdx = 2;          // 0=OFF, 1=Floor Pads, 2=Pads + Gravity Pads
    int gravityPortalIdx = 1;     // 0=OFF, 1=Occasional, 2=Frequent
    int mirrorReverseIdx = 0;     // 0=OFF, 1=2.2 Reverse, 2=Classic Mirror
    int sizePortalIdx = 1;        // 0=OFF, 1=Mini Transitions, 2=Mixed
    int dualModeIdx = 0;          // 0=OFF, 1=Symmetrical, 2=Asymmetrical
    int structureStyleIdx = 2;    // 0=Flat, 1=Stepped Towers, 2=Floating Islands, 3=Caverns

    // Decoration & Triggers
    DecoTheme decoTheme = DecoTheme::NeonTech;
    bool decoBevelAnd3DL = true;
    bool decoSawCores = true;
    bool decoPulseRings = true;
    bool decoBgColorPulses = true;
    int cameraEffectIdx = 1;      // 0=OFF, 1=Beat Zoom, 2=Drop Zoom+Shake
    bool autoGuidelines = true;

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
    std::string extraProps;
};

class LevelGenerator {
public:
    static std::string generateLevelString(
        const GenerationConfig& cfg,
        const GameplayAnalyzer& analyzer,
        int& outObjectCount
    );

    static int estimateObjectCount(const GenerationConfig& cfg);
    static const char* getDifficultyName(int idx);
    static const char* getLengthCategory(int seconds);
    static const char* getDecoThemeName(DecoTheme theme);
};
