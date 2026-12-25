#pragma once
#include <vector>
#include <string>
#include <cmath>
#include <algorithm>

enum class ActiveGamemode {
    Cube = 0,
    Ship = 1,
    Ball = 2,
    UFO = 3,
    Wave = 4,
    Robot = 5,
    Spider = 6,
    Swing = 7
};

enum class DecoTheme {
    LayoutOnly = 0,
    NeonTech = 1,
    ModernGlow = 2
};

struct TrajectorySample {
    float x = 0.f;
    float y = 0.f;
    float vy = 0.f;
    ActiveGamemode mode = ActiveGamemode::Cube;
    bool upsideDown = false;
    bool onGround = false;
    float speedMult = 1.0f;
    float timestamp = 0.f;
};

struct InputEventSample {
    float x = 0.f;
    float y = 0.f;
    bool pressed = true; // true = push, false = release
    ActiveGamemode mode = ActiveGamemode::Cube;
    bool onGround = false;
    float timestamp = 0.f;
};

struct GameplayAnalysisReport {
    bool hasData = false;
    float startX = 0.f;
    float endX = 0.f;
    float durationSec = 0.f;
    int totalClicks = 0;
    float averageCPS = 0.f;
    float peakCPS = 0.f;
    float rhythmConsistency = 0.f; // 0.0 to 1.0
    float avgHeight = 105.f;
    float verticalSpan = 0.f;
    ActiveGamemode dominantMode = ActiveGamemode::Cube;
    int estimatedStars = 4;
    std::string difficultyLabel = "Hard 4*";
    std::string styleSummary = "Balanced Flow";
};

class GameplayAnalyzer {
public:
    static GameplayAnalyzer& get();

    void beginSession(float startX);
    void recordSample(const TrajectorySample& sample);
    void recordInput(const InputEventSample& input);
    void endSession();
    void clear();

    bool isRecording() const { return m_recording; }
    const std::vector<TrajectorySample>& samples() const { return m_samples; }
    const std::vector<InputEventSample>& inputs() const { return m_inputs; }

    GameplayAnalysisReport analyze() const;

    // Query helper: interpolates recorded player Y at any world X
    bool sampleAtX(float targetX, TrajectorySample& outSample) const;

private:
    GameplayAnalyzer() = default;
    bool m_recording = false;
    float m_elapsed = 0.f;
    std::vector<TrajectorySample> m_samples;
    std::vector<InputEventSample> m_inputs;
};
