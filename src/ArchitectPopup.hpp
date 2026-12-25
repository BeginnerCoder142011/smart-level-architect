#pragma once
#include <Geode/Geode.hpp>
#include <Geode/ui/ScrollLayer.hpp>
#include "GameplayAnalyzer.hpp"
#include "LevelGenerator.hpp"

using namespace geode::prelude;

class SavedSongPickerPopup : public FLAlertLayer {
protected:
    std::function<void(const SavedSongEntry&)> m_onSelect;
    std::vector<SavedSongEntry> m_songs;
    geode::ScrollLayer* m_scrollLayer = nullptr;

    bool init(std::function<void(const SavedSongEntry&)> onSelect);
    void onSelectSongBtn(CCObject* sender);
    void onClose(CCObject*);
    void keyBackClicked() override;

public:
    static SavedSongPickerPopup* create(std::function<void(const SavedSongEntry&)> onSelect);
};

class ArchitectPopup : public FLAlertLayer {
protected:
    LevelEditorLayer* m_editor = nullptr;
    CCLabelBMFont* m_headerStatsLabel = nullptr;
    CCLabelBMFont* m_songBannerLabel = nullptr;
    geode::ScrollLayer* m_scrollLayer = nullptr;

    GenerationConfig m_cfg;
    SavedSongEntry m_selectedSong;

    bool init(LevelEditorLayer* editor);
    void rebuildOptionsList();
    void updateHeaderBanner();
    void applySongToCurrentLevel(int songID);

    void onOpenSongLibrary(CCObject*);
    void onOptionButtonClicked(CCObject* sender);
    void onGenerate(CCObject*);
    void onClearTrace(CCObject*);
    void onClose(CCObject*);
    void keyBackClicked() override;

public:
    static ArchitectPopup* create(LevelEditorLayer* editor);
};
