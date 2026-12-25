#pragma once
#include <Geode/Geode.hpp>
#include "GameplayAnalyzer.hpp"
#include "LevelGenerator.hpp"
#include <vector>
#include <functional>

using namespace geode::prelude;

class ArchitectPopup : public geode::Popup {
protected:
    LevelEditorLayer* m_editor = nullptr;
    GenerationConfig m_cfg;

    CCLabelBMFont* m_summaryLabel = nullptr;
    geode::ScrollLayer* m_scrollLayer = nullptr;
    std::vector<CCLabelBMFont*> m_valueLabels;
    std::vector<std::function<std::string()>> m_valueGetters;

    bool init(LevelEditorLayer* editor);
    void buildScrollOptions();
    void refreshAllLabels();
    void openSongIDDialog();

    void onPrevOption(CCObject* sender);
    void onNextOption(CCObject* sender);
    void onGenerate(CCObject* sender);
    void onResetTrace(CCObject* sender);

public:
    static ArchitectPopup* create(LevelEditorLayer* editor);
};
