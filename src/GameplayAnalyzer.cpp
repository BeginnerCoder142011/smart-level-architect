#include "GameplayAnalyzer.hpp"
#include <numeric>
#include <array>

GameplayAnalyzer& GameplayAnalyzer::get() {
    static GameplayAnalyzer instance;
    return instance;
}

void GameplayAnalyzer::beginSession(float) {
    m_samples.clear();
    m_inputs.clear();
    m_recording = true;
}

void GameplayAnalyzer::recordSample(const TrajectorySample& sample) {
    if (!m_recording) return;
    if (!m_samples.empty()) {
        float dx = sample.x - m_samples.back().x;
        if (dx < 4.5f && dx >= -1.0f) return;
        if (dx < -30.f) {
            m_samples.clear();
            m_inputs.clear();
        }
    }
    m_samples.push_back(sample);
}

void GameplayAnalyzer::recordInput(const InputEventSample& input) {
    if (!m_recording) return;
    m_inputs.push_back(input);
}

void GameplayAnalyzer::endSession() {
    m_recording = false;
}

void GameplayAnalyzer::clear() {
    m_recording = false;
    m_samples.clear();
    m_inputs.clear();
}

bool GameplayAnalyzer::sampleAtX(float targetX, TrajectorySample& outSample) const {
    if (m_samples.empty()) return false;
    if (targetX <= m_samples.front().x) {
        outSample = m_samples.front();
        return true;
    }
    if (targetX >= m_samples.back().x) {
        outSample = m_samples.back();
        return true;
    }

    auto it = std::lower_bound(
        m_samples.begin(), m_samples.end(), targetX,
        [](const TrajectorySample& s, float x) { return s.x < x; }
    );
    if (it == m_samples.begin()) {
        outSample = *it;
        return true;
    }
    const auto& b = *it;
    const auto& a = *(it - 1);
    float span = std::max(0.001f, b.x - a.x);
    float t = std::clamp((targetX - a.x) / span, 0.f, 1.f);

    outSample = a;
    outSample.x = targetX;
    outSample.y = a.y + (b.y - a.y) * t;
    outSample.vy = a.vy + (b.vy - a.vy) * t;
    outSample.onGround = (t < 0.5f) ? a.onGround : b.onGround;
    return true;
}

GameplayAnalysisReport GameplayAnalyzer::analyze() const {
    GameplayAnalysisReport rep;
    if (m_samples.size() < 8) {
        rep.hasData = false;
        return rep;
    }

    rep.hasData = true;
    rep.startX = m_samples.front().x;
    rep.endX = m_samples.back().x;
    rep.durationSec = std::max(0.25f, m_samples.back().timestamp - m_samples.front().timestamp);

    std::vector<float> pressTimes;
    for (const auto& ev : m_inputs) {
        if (ev.pressed) pressTimes.push_back(ev.timestamp);
    }
    rep.totalClicks = static_cast<int>(pressTimes.size());
    rep.averageCPS = static_cast<float>(rep.totalClicks) / rep.durationSec;

    float peak = 0.f;
    for (size_t i = 0; i < pressTimes.size(); ++i) {
        size_t j = i;
        while (j < pressTimes.size() && pressTimes[j] - pressTimes[i] <= 1.0f) {
            ++j;
        }
        peak = std::max(peak, static_cast<float>(j - i));
    }
    rep.peakCPS = peak;

    if (pressTimes.size() >= 3) {
        std::vector<float> intervals;
        for (size_t i = 1; i < pressTimes.size(); ++i) {
            float dt = pressTimes[i] - pressTimes[i - 1];
            if (dt > 0.04f && dt < 2.5f) intervals.push_back(dt);
        }
        if (intervals.size() >= 2) {
            float mean = std::accumulate(intervals.begin(), intervals.end(), 0.f) / intervals.size();
            float var = 0.f;
            for (float v : intervals) var += (v - mean) * (v - mean);
            var /= intervals.size();
            float cv = std::sqrt(var) / std::max(0.05f, mean);
            rep.rhythmConsistency = std::clamp(1.0f - cv * 0.85f, 0.05f, 0.99f);
        }
    } else {
        rep.rhythmConsistency = 0.65f;
    }

    float minY = 1e9f, maxY = -1e9f, sumY = 0.f;
    std::array<int, 8> modeCounts{};
    int modeSwitches = 0;
    ActiveGamemode prevMode = m_samples.front().mode;

    for (const auto& s : m_samples) {
        minY = std::min(minY, s.y);
        maxY = std::max(maxY, s.y);
        sumY += s.y;
        int idx = std::clamp(static_cast<int>(s.mode), 0, 7);
        modeCounts[idx]++;
        if (s.mode != prevMode) {
            modeSwitches++;
            prevMode = s.mode;
        }
    }

    rep.avgHeight = sumY / static_cast<float>(m_samples.size());
    rep.verticalSpan = std::max(0.f, maxY - minY);

    int bestIdx = 0;
    for (int i = 1; i < 8; ++i) {
        if (modeCounts[i] > modeCounts[bestIdx]) bestIdx = i;
    }
    rep.dominantMode = static_cast<ActiveGamemode>(bestIdx);

    // Map into 1..15 preset scale (Auto 1* through Extreme Demon 10*)
    float score = rep.averageCPS * 1.35f
                + rep.peakCPS * 0.55f
                + (rep.verticalSpan / 160.f) * 1.3f
                + static_cast<float>(modeSwitches) * 0.75f;

    int preset = std::clamp(static_cast<int>(std::round(score + 1.5f)), 1, 15);
    rep.estimatedPresetIdx = preset;

    static const char* kLabels[] = {
        "Auto (Skill)", "Auto 1*", "Easy 2*", "Normal 3*", "Hard 4*", "Hard 5*",
        "Harder 6*", "Harder 7*", "Insane 8*", "Insane 9*",
        "Easy Demon", "Medium Demon", "Hard Demon", "Insane Demon", "Extreme Demon"
    };
    rep.difficultyLabel = kLabels[std::clamp(preset, 1, 14)];

    if (rep.rhythmConsistency > 0.72f) rep.styleSummary = "Beat-Sync Flow";
    else if (rep.verticalSpan > 210.f) rep.styleSummary = "High-Verticality";
    else if (rep.averageCPS > 4.5f) rep.styleSummary = "Technical CPS";
    else rep.styleSummary = "Sightreadable";

    return rep;
}
