#include "ArchitectPopup.hpp"

ArchitectPopup* ArchitectPopup::create(LevelEditorLayer* editor) {
    auto ret = new ArchitectPopup();
    if (ret && ret->init(editor)) {
        ret->autorelease();
        return ret;
    }
    CC_SAFE_DELETE(ret);
    return nullptr;
}

bool ArchitectPopup::init(LevelEditorLayer* editor) {
    if (!FLAlertLayer::init(150)) return false;
    m_editor = editor;

    m_bpm = static_cast<int>(Mod::get()->getSettingValue<int64_t>("default-bpm"));
    bool decoDefault = Mod::get()->getSettingValue<bool>("include-deco");
    m_decoTheme = decoDefault ? DecoTheme::NeonTech : DecoTheme::LayoutOnly;

    auto report = GameplayAnalyzer::get().analyze();
    if (report.hasData) {
        m_useRecorded = true;
        m_targetStars = report.estimatedStars;
    } else {
        m_useRecorded = false;
        m_targetStars = 5;
    }

    auto winSize = CCDirector::sharedDirector()->getWinSize();

    m_mainLayer = CCLayer::create();
    this->addChild(m_mainLayer);

    auto bg = CCScale9Sprite::create("GJ_square01.png");
    bg->setContentSize({410.f, 265.f});
    bg->setPosition(winSize * 0.5f);
    m_mainLayer->addChild(bg);

    auto title = CCLabelBMFont::create("Smart Level Architect", "goldFont.fnt");
    title->setScale(0.75f);
    title->setPosition({winSize.width * 0.5f, winSize.height * 0.5f + 112.f});
    m_mainLayer->addChild(title);

    // Gameplay Analyzer status card
    auto cardBg = CCScale9Sprite::create("square02b_001.png");
    cardBg->setColor({0, 0, 0});
    cardBg->setOpacity(95);
    cardBg->setContentSize({375.f, 62.f});
    cardBg->setPosition({winSize.width * 0.5f, winSize.height * 0.5f + 62.f});
    m_mainLayer->addChild(cardBg);

    m_analysisLabel = CCLabelBMFont::create("", "chatFont.fnt");
    m_analysisLabel->setScale(0.68f);
    m_analysisLabel->setPosition({winSize.width * 0.5f, winSize.height * 0.5f + 62.f});
    m_mainLayer->addChild(m_analysisLabel);

    m_buttonMenu = CCMenu::create();
    m_buttonMenu->setPosition({0.f, 0.f});
    m_mainLayer->addChild(m_buttonMenu);

    // Close button
    auto closeSpr = CCSprite::createWithSpriteFrameName("GJ_closeBtn_001.png");
    closeSpr->setScale(0.8f);
    auto closeBtn = CCMenuItemSpriteExtra::create(closeSpr, this, menu_selector(ArchitectPopup::onClose));
    closeBtn->setPosition({winSize.width * 0.5f - 195.f, winSize.height * 0.5f + 122.f});
    m_buttonMenu->addChild(closeBtn);

    // Option Buttons (2x2 grid)
    auto makeOptionBtn = [&](const char* text, CCPoint pos, SEL_MenuHandler cb, CCLabelBMFont*& outLbl) {
        auto spr = ButtonSprite::create(text, 165, true, "bigFont.fnt", "GJ_button_04.png", 28.f, 0.45f);
        outLbl = spr->m_label;
        auto btn = CCMenuItemSpriteExtra::create(spr, this, cb);
        btn->setPosition(pos);
        m_buttonMenu->addChild(btn);
    };

    float cx = winSize.width * 0.5f;
    float cy = winSize.height * 0.5f;

    makeOptionBtn("Source: Auto", {cx - 95.f, cy + 8.f}, menu_selector(ArchitectPopup::onToggleSource), m_sourceLabel);
    makeOptionBtn("Deco: Neon Tech", {cx + 95.f, cy + 8.f}, menu_selector(ArchitectPopup::onToggleDeco), m_decoLabel);
    makeOptionBtn("Difficulty: 5*", {cx - 95.f, cy - 32.f}, menu_selector(ArchitectPopup::onCycleStars), m_starsLabel);
    makeOptionBtn("BPM: 130", {cx + 95.f, cy - 32.f}, menu_selector(ArchitectPopup::onCycleBPM), m_bpmLabel);

    // Generate & Clear buttons at bottom
    auto genSpr = ButtonSprite::create("Generate Level", 170, true, "goldFont.fnt", "GJ_button_01.png", 34.f, 0.62f);
    auto genBtn = CCMenuItemSpriteExtra::create(genSpr, this, menu_selector(ArchitectPopup::onGenerate));
    genBtn->setPosition({cx - 55.f, cy - 92.f});
    m_buttonMenu->addChild(genBtn);

    auto clrSpr = ButtonSprite::create("Reset Trace", 105, true, "bigFont.fnt", "GJ_button_06.png", 34.f, 0.45f);
    auto clrBtn = CCMenuItemSpriteExtra::create(clrSpr, this, menu_selector(ArchitectPopup::onClearTrace));
    clrBtn->setPosition({cx + 115.f, cy - 92.f});
    m_buttonMenu->addChild(clrBtn);

    refreshLabels();
    this->setKeypadEnabled(true);
    this->setTouchEnabled(true);
    return true;
}

void ArchitectPopup::refreshLabels() {
    auto report = GameplayAnalyzer::get().analyze();
    if (report.hasData) {
        std::string info = fmt::format(
            "Recorded Run: {:.1f}s | {} clicks ({:.1f} CPS) | Sync {:.0f}%\nDetected Style: {} ({})",
            report.durationSec,
            report.totalClicks,
            report.averageCPS,
            report.rhythmConsistency * 100.f,
            report.styleSummary,
            report.difficultyLabel
        );
        m_analysisLabel->setString(info.c_str());
    } else {
        m_analysisLabel->setString(
            "No playtest trace recorded yet.\nTip: Hit Playtest & tap to your song first, or generate procedurally!"
        );
    }

    m_sourceLabel->setString(
        (m_useRecorded && report.hasData) ? "Mode: From My Run" : "Mode: Procedural"
    );

    if (m_decoTheme == DecoTheme::LayoutOnly) m_decoLabel->setString("Style: Layout Only");
    else if (m_decoTheme == DecoTheme::NeonTech) m_decoLabel->setString("Style: Neon Tech");
    else m_decoLabel->setString("Style: Modern Glow");

    std::string starStr = fmt::format("Target: {}*", m_targetStars);
    m_starsLabel->setString(starStr.c_str());

    std::string bpmStr = fmt::format("Song BPM: {}", m_bpm);
    m_bpmLabel->setString(bpmStr.c_str());
}

void ArchitectPopup::onToggleSource(CCObject*) {
    auto report = GameplayAnalyzer::get().analyze();
    if (!report.hasData) {
        FLAlertLayer::create(
            "No Playtest Data",
            "Playtest your level in the editor first so the mod can record your trajectory and clicks!",
            "OK"
        )->show();
        m_useRecorded = false;
    } else {
        m_useRecorded = !m_useRecorded;
    }
    refreshLabels();
}

void ArchitectPopup::onToggleDeco(CCObject*) {
    int next = (static_cast<int>(m_decoTheme) + 1) % 3;
    m_decoTheme = static_cast<DecoTheme>(next);
    refreshLabels();
}

void ArchitectPopup::onCycleStars(CCObject*) {
    m_targetStars++;
    if (m_targetStars > 10) m_targetStars = 2;
    refreshLabels();
}

void ArchitectPopup::onCycleBPM(CCObject*) {
    m_bpm += 10;
    if (m_bpm > 220) m_bpm = 80;
    refreshLabels();
}

void ArchitectPopup::onClearTrace(CCObject*) {
    GameplayAnalyzer::get().clear();
    m_useRecorded = false;
    refreshLabels();
}

void ArchitectPopup::onGenerate(CCObject*) {
    if (!m_editor) return;

    GenerationConfig cfg;
    cfg.bpm = m_bpm;
    cfg.bars = m_bars;
    cfg.targetStars = m_targetStars;
    cfg.decoTheme = m_decoTheme;
    cfg.useRecordedGameplay = m_useRecorded;
    cfg.fairnessMargin = static_cast<int>(Mod::get()->getSettingValue<int64_t>("fairness-margin"));

    // Place at camera center if generating procedurally
    if (m_editor->m_objectLayer) {
        float camX = -m_editor->m_objectLayer->getPositionX() + 180.f;
        cfg.startX = std::max(300.f, camX);
    }

    int count = 0;
    std::string levelStr = LevelGenerator::generateLevelString(cfg, GameplayAnalyzer::get(), count);

    if (!levelStr.empty() && count > 0) {
        // Place objects with Undo support enabled (noUndo = false)
        m_editor->createObjectsFromString(levelStr, false, false);
        m_editor->updateObjectColors(nullptr);
    }

    this->onClose(nullptr);
}

void ArchitectPopup::onClose(CCObject*) {
    this->removeFromParentAndCleanup(true);
}

void ArchitectPopup::keyBackClicked() {
    this->onClose(nullptr);
}
