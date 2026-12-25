#pragma once
#include "GameplayAnalyzer.hpp"
#include <string>
#include <vector>

enum class SourceMode {
    FromRecordedRun = 0,
    ProceduralPhysics = 1,
    HybridBlend = 2
};

enum class LengthUnit {
    MusicalBars = 0,
    ExactSeconds = 1,
    ExactBlocks = 2,
    MatchRecordedRun = 3
};

enum class OriginMode {
    CameraCenter = 0,
    EndOfLevel = 1,
    RecordedStart = 2,
    FixedStart300 = 3
};

enum class StructureFill {
    PillarsToGround = 0,
    GridCore = 1,
    SolidBevel = 2,
    HollowOutline = 3
};

struct GenerationConfig {
    // 1-7: Source & Song
    SourceMode sourceMode = SourceMode::FromRecordedRun;
    bool applySong = true;
    int songID = 701013;          // Default: What's a Future Funk? by LemKuuja
    int bpm = 130;                // 60 - 300
    int beatOffsetMs = 0;         // 0 - 500 ms
    int beatSubdivision = 1;      // 1 = 1/1 beat, 2 = 1/2, 4 = 1/4, 3 = triplet
    int syncIntensity = 85;       // 25 - 100 %

    // 8-14: Exact Length & Object Budget
    LengthUnit lengthUnit = LengthUnit::MusicalBars;
    int exactBars = 16;           // 4 - 128
    int exactSeconds = 45;        // 10 - 240
    int exactBlocks = 600;        // 100 - 12000
    int maxObjects = 2500;        // 0 = Unlimited, else 250..40000
    OriginMode originMode = OriginMode::CameraCenter;
    bool placeEndWall = false;

    // 15-22: Granular Difficulty & Fairness
    int difficultyPreset = 0;     // 0 = Auto from Playtest, 1..14 = Auto 1* .. Extreme Demon
    float fineDifficulty = 0.0f;  // -1.0 to +1.0
    int fairnessMargin = 18;      // 10 - 45 units
    float maxCPS = 6.5f;          // 2.0 - 12.0 CPS
    int minReactionMs = 200;      // 120 - 450 ms
    int portalBufferBlocks = 3;   // 1 - 6 blocks
    bool antiBlindJump = true;
    int maxSpikes = 0;            // 0 = Auto, 1, 2, 3

    // 23-32: Gamemode Weights (0 - 100)
    bool allowModeSwitches = true;
    int sectionBars = 2;          // 1, 2, 4, 8 bars per section
    int weightCube = 80;
    int weightShip = 65;
    int weightBall = 55;
    int weightUFO = 50;
    int weightWave = 60;
    int weightRobot = 40;
    int weightSpider = 45;
    int weightSwing = 35;

    // 33-38: Speeds, Orbs, Pads & Portals
    int baseSpeedIdx = 1;         // 0=0.5x, 1=1x, 2=2x, 3=3x, 4=4x, 5=Dynamic
    bool allowSpeedChanges = true;
    int orbMode = 2;              // 0=None, 1=Basic, 2=All Orbs
    int padMode = 2;              // 0=None, 1=Basic, 2=All Pads
    bool allowGravityPortals = true;
    bool allowMiniPortals = false;

    // 39-44: Decoration & Triggers
    DecoTheme decoTheme = DecoTheme::NeonTech;
    StructureFill structureFill = StructureFill::PillarsToGround;
    bool topGlowTrim = true;
    bool edge3DL = true;
    bool sawPillarCores = true;
    int colorPulseMode = 2;       // 0=OFF, 1=Subtle, 2=Energetic Drop Pulse

    // Runtime computed start X
    float resolvedStartX = 300.f;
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

private:
    static std::string serializeObjects(const std::vector<GeneratedObject>& objects);
    static void decorateBlockColumn(
        std::vector<GeneratedObject>& out,
        float x,
        float topY,
        float bottomY,
        const GenerationConfig& cfg,
        bool addSawCore,
        int remainingObjBudget
    );
    static void addBeatColorPulses(
        std::vector<GeneratedObject>& out,
        float startX,
        float endX,
        float beatSpacingX,
        const GenerationConfig& cfg,
        int remainingObjBudget
    );
};
