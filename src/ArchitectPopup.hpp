#pragma once
#include <Geode/Geode.hpp>
#include "GameplayAnalyzer.hpp"
#include "LevelGenerator.hpp"

using namespace geode::prelude;

class ArchitectPopup : public FLAlertLayer {
protected:
    LevelEditorLayer* m_editor = nullptr;
    CCLabelBMFont* m_analysisLabel = nullptr;
    CCLabelBMFont* m_decoLabel = nullptr;
    CCLabelBMFont* m_sourceLabel = nullptr;
    CCLabelBMFont* m_starsLabel = nullptr;
    CCLabelBMFont* m_bpmLabel = nullptr;

    DecoTheme m_decoTheme = DecoTheme::NeonTech;
    bool m_useRecorded = true;
    int m_targetStars = 5;
    int m_bpm = 130;
    int m_bars = 16;

    bool init(LevelEditorLayer* editor);
    void refreshLabels();

    void onToggleDeco(CCObject*);
    void onToggleSource(CCObject*);
    void onCycleStars(CCObject*);
    void onCycleBPM(CCObject*);
    void onGenerate(CCObject*);
    void onClearTrace(CCObject*);
    void onClose(CCObject*);

    void keyBackClicked() override;

public:
    static ArchitectPopup* create(LevelEditorLayer* editor);
};
