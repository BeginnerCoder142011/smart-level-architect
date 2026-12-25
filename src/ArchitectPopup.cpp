#include "ArchitectPopup.hpp"

namespace {
    static const char* kDifficultyNames[] = {
        "Auto (From Skill)", "Auto 1*", "Easy 2*", "Normal 3*", "Hard 4*", "Hard 5*",
        "Harder 6*", "Harder 7*", "Insane 8*", "Insane 9*",
        "Easy Demon 10*", "Medium Demon 10*", "Hard Demon 10*", "Insane Demon 10*", "Extreme Demon 10*"
    };

    static const char* kDecoNames[] = {
        "Layout Only", "Neon Tech", "Modern Glow", "1.9 Classic", "Cyber Grid", "Minimalist Clean"
    };

    static const int kSongPresets[] = {
        701013, // What's a Future Funk? - LemKuuja
        500476, // At the Speed of Light - Dimrain47
        467339, // Chaoz Airflow - ParagonX9
        584131, // Sonic Blaster - F-777
        637959, // Electrodynamix 2 - dj-Nate
        479263, // Thermodynamix - dj-Nate
        350290  // Stereo Madness Remix
    };

    static const int kObjectBudgets[] = {
        0, 250, 500, 1000, 2500, 5000, 10000, 25000, 40000
    };
}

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
    if (!Popup::init(450.f, 295.f)) return false;
    m_editor = editor;

    this->setTitle("Smart Level Architect (44 Options)");

    auto report = GameplayAnalyzer::get().analyze();
    if (report.hasData) {
        m_cfg.sourceMode = SourceMode::FromRecordedRun;
        m_cfg.difficultyPreset = 0;
    } else {
        m_cfg.sourceMode = SourceMode::ProceduralPhysics;
        m_cfg.difficultyPreset = 5;
    }

    if (m_editor && m_editor->m_level && m_editor->m_level->m_songID > 0) {
        m_cfg.songID = m_editor->m_level->m_songID;
    }

    // Top Gameplay Analyzer Summary Bar
    auto topBg = CCScale9Sprite::create("square02b_001.png");
    topBg->setColor({0, 0, 0});
    topBg->setOpacity(95);
    topBg->setContentSize({414.f, 34.f});
    topBg->setPosition({225.f, 244.f});
    m_mainLayer->addChild(topBg);

    m_summaryLabel = CCLabelBMFont::create("", "chatFont.fnt");
    m_summaryLabel->setScale(0.62f);
    m_summaryLabel->setPosition({225.f, 244.f});
    m_mainLayer->addChild(m_summaryLabel);

    // Scrollable Options Frame
    auto listBg = CCScale9Sprite::create("square02b_001.png");
    listBg->setColor({0, 0, 0});
    listBg->setOpacity(85);
    listBg->setContentSize({404.f, 174.f});
    listBg->setPosition({220.f, 136.f});
    m_mainLayer->addChild(listBg);

    m_scrollLayer = geode::ScrollLayer::create({398.f, 168.f});
    m_scrollLayer->setPosition({21.f, 52.f});
    m_scrollLayer->setCancelTouchLimit(8.f);
    m_mainLayer->addChild(m_scrollLayer);

    auto scrollbar = geode::Scrollbar::create(m_scrollLayer);
    scrollbar->setPosition({428.f, 136.f});
    m_mainLayer->addChild(scrollbar);

    buildScrollOptions();

    // Bottom Action Buttons
    auto genSpr = ButtonSprite::create("Generate Level", 155, true, "goldFont.fnt", "GJ_button_01.png", 32.f, 0.58f);
    auto genBtn = CCMenuItemSpriteExtra::create(genSpr, this, menu_selector(ArchitectPopup::onGenerate));
    genBtn->setPosition({145.f, 26.f});
    m_buttonMenu->addChild(genBtn);

    auto songSpr = ButtonSprite::create("Custom Song ID", 115, true, "bigFont.fnt", "GJ_button_04.png", 30.f, 0.42f);
    auto songBtn = CCMenuItemSpriteExtra::create(songSpr, this, menu_selector(ArchitectPopup::onNextOption));
    songBtn->setTag(999);
    songBtn->setPosition({282.f, 26.f});
    m_buttonMenu->addChild(songBtn);

    auto rstSpr = ButtonSprite::create("Reset Run", 85, true, "bigFont.fnt", "GJ_button_06.png", 30.f, 0.42f);
    auto rstBtn = CCMenuItemSpriteExtra::create(rstSpr, this, menu_selector(ArchitectPopup::onResetTrace));
    rstBtn->setPosition({384.f, 26.f});
    m_buttonMenu->addChild(rstBtn);

    refreshAllLabels();
    return true;
}

void ArchitectPopup::buildScrollOptions() {
    m_valueLabels.clear();
    m_valueGetters.clear();

    struct RowSpec {
        std::string title;
        std::function<std::string()> getter;
    };

    std::vector<RowSpec> rows = {
        // 1 - 7: Gameplay Source & Song
        {"1. Generation Source", [this]() -> std::string {
            if (m_cfg.sourceMode == SourceMode::FromRecordedRun) return "From My Playtest";
            if (m_cfg.sourceMode == SourceMode::ProceduralPhysics) return "Procedural Physics";
            return "Hybrid Blend";
        }},
        {"2. Auto-Apply Song ID", [this]() -> std::string { return m_cfg.applySong ? "ON" : "OFF"; }},
        {"3. Song ID Preset", [this]() -> std::string { return fmt::format("ID: {}", m_cfg.songID); }},
        {"4. Song Tempo (BPM)", [this]() -> std::string { return fmt::format("{} BPM", m_cfg.bpm); }},
        {"5. Music Offset", [this]() -> std::string { return fmt::format("{} ms", m_cfg.beatOffsetMs); }},
        {"6. Beat Subdivision", [this]() -> std::string { return fmt::format("1/{} Beat", m_cfg.beatSubdivision); }},
        {"7. Beat Sync Strength", [this]() -> std::string { return fmt::format("{}%", m_cfg.syncIntensity); }},

        // 8 - 14: Exact Length & Object Budget
        {"8. Length Unit Mode", [this]() -> std::string {
            if (m_cfg.lengthUnit == LengthUnit::MusicalBars) return "Musical Bars";
            if (m_cfg.lengthUnit == LengthUnit::ExactSeconds) return "Exact Seconds";
            if (m_cfg.lengthUnit == LengthUnit::ExactBlocks) return "Exact Blocks";
            return "Match My Run";
        }},
        {"9. Exact Musical Bars", [this]() -> std::string { return fmt::format("{} Bars", m_cfg.exactBars); }},
        {"10. Exact Seconds", [this]() -> std::string { return fmt::format("{} sec", m_cfg.exactSeconds); }},
        {"11. Exact Block Span", [this]() -> std::string { return fmt::format("{} Blocks", m_cfg.exactBlocks); }},
        {"12. Object Count Budget", [this]() -> std::string {
            return (m_cfg.maxObjects <= 0) ? "Unlimited" : fmt::format("Max {} Obj", m_cfg.maxObjects);
        }},
        {"13. Placement Origin", [this]() -> std::string {
            if (m_cfg.originMode == OriginMode::CameraCenter) return "Camera View";
            if (m_cfg.originMode == OriginMode::EndOfLevel) return "End of Level";
            if (m_cfg.originMode == OriginMode::RecordedStart) return "Playtest Start";
            return "Start (X:300)";
        }},
        {"14. Build End Wall", [this]() -> std::string { return m_cfg.placeEndWall ? "ON" : "OFF"; }},

        // 15 - 22: Granular Difficulty & Fairness
        {"15. Difficulty Preset", [this]() -> std::string { return kDifficultyNames[m_cfg.difficultyPreset]; }},
        {"16. Fine Difficulty Tuner", [this]() -> std::string { return fmt::format("{:+.1f}*", m_cfg.fineDifficulty); }},
        {"17. Fairness Margin", [this]() -> std::string { return fmt::format("{} units", m_cfg.fairnessMargin); }},
        {"18. Max CPS Cap", [this]() -> std::string { return fmt::format("{:.1f} CPS", m_cfg.maxCPS); }},
        {"19. Min Reaction Buffer", [this]() -> std::string { return fmt::format("{} ms", m_cfg.minReactionMs); }},
        {"20. Portal Safe Runway", [this]() -> std::string { return fmt::format("{} Blocks", m_cfg.portalBufferBlocks); }},
        {"21. Anti-Blind-Jump Guard", [this]() -> std::string { return m_cfg.antiBlindJump ? "ON" : "OFF"; }},
        {"22. Max Consecutive Spikes", [this]() -> std::string {
            return (m_cfg.maxSpikes == 0) ? "Auto by Stars" : fmt::format("{} Spikes", m_cfg.maxSpikes);
        }},

        // 23 - 32: Gamemode Weights
        {"23. Allow Mode Portals", [this]() -> std::string { return m_cfg.allowModeSwitches ? "ON" : "OFF"; }},
        {"24. Section Switch Rate", [this]() -> std::string { return fmt::format("Every {} Bars", m_cfg.sectionBars); }},
        {"25. Cube Weight", [this]() -> std::string { return fmt::format("{}%", m_cfg.weightCube); }},
        {"26. Ship Weight", [this]() -> std::string { return fmt::format("{}%", m_cfg.weightShip); }},
        {"27. Ball Weight", [this]() -> std::string { return fmt::format("{}%", m_cfg.weightBall); }},
        {"28. UFO Weight", [this]() -> std::string { return fmt::format("{}%", m_cfg.weightUFO); }},
        {"29. Wave Weight", [this]() -> std::string { return fmt::format("{}%", m_cfg.weightWave); }},
        {"30. Robot Weight", [this]() -> std::string { return fmt::format("{}%", m_cfg.weightRobot); }},
        {"31. Spider Weight", [this]() -> std::string { return fmt::format("{}%", m_cfg.weightSpider); }},
        {"32. Swing Weight", [this]() -> std::string { return fmt::format("{}%", m_cfg.weightSwing); }},

        // 33 - 38: Speeds, Orbs & Pads
        {"33. Base Speed Portal", [this]() -> std::string {
            static const char* s[] = {"0.5x Slow", "1x Normal", "2x Fast", "3x Very Fast", "4x Max", "Dynamic"};
            return s[m_cfg.baseSpeedIdx];
        }},
        {"34. Mid-Level Speed Shifts", [this]() -> std::string { return m_cfg.allowSpeedChanges ? "ON" : "OFF"; }},
        {"35. Jump Orbs", [this]() -> std::string {
            return (m_cfg.orbMode == 0) ? "None" : ((m_cfg.orbMode == 1) ? "Yellow/Pink" : "All Orbs");
        }},
        {"36. Jump Pads", [this]() -> std::string {
            return (m_cfg.padMode == 0) ? "None" : ((m_cfg.padMode == 1) ? "Yellow/Pink" : "All Pads");
        }},
        {"37. Gravity Portals", [this]() -> std::string { return m_cfg.allowGravityPortals ? "ON" : "OFF"; }},
        {"38. Mini Size Sections", [this]() -> std::string { return m_cfg.allowMiniPortals ? "ON" : "OFF"; }},

        // 39 - 44: Decoration & Triggers
        {"39. Decoration Theme", [this]() -> std::string { return kDecoNames[static_cast<int>(m_cfg.decoTheme)]; }},
        {"40. Block Structure Fill", [this]() -> std::string {
            static const char* f[] = {"Pillars to Ground", "Grid Core", "Solid Bevel", "Hollow Outline"};
            return f[static_cast<int>(m_cfg.structureFill)];
        }},
        {"41. Top Surface Glow Trim", [this]() -> std::string { return m_cfg.topGlowTrim ? "ON" : "OFF"; }},
        {"42. 3D Line (3DL) Edges", [this]() -> std::string { return m_cfg.edge3DL ? "ON" : "OFF"; }},
        {"43. Rotating Saw Cores", [this]() -> std::string { return m_cfg.sawPillarCores ? "ON" : "OFF"; }},
        {"44. BPM Color Pulses", [this]() -> std::string {
            return (m_cfg.colorPulseMode == 0) ? "OFF" : ((m_cfg.colorPulseMode == 1) ? "Subtle Fade" : "Drop Pulse");
        }}
    };

    const float rowH = 26.f;
    const float totalH = std::max(168.f, static_cast<float>(rows.size()) * rowH + 8.f);
    m_scrollLayer->m_contentLayer->setContentSize({398.f, totalH});

    auto rowMenu = CCMenu::create();
    rowMenu->setPosition({0.f, 0.f});
    m_scrollLayer->m_contentLayer->addChild(rowMenu);

    for (size_t i = 0; i < rows.size(); ++i) {
        float y = totalH - (static_cast<float>(i) + 0.5f) * rowH - 4.f;

        if (i % 2 == 0) {
            auto stripe = CCLayerColor::create({255, 255, 255, 16}, 394.f, rowH - 2.f);
            stripe->setPosition({2.f, y - (rowH * 0.5f) + 1.f});
            m_scrollLayer->m_contentLayer->addChild(stripe);
        }

        auto nameLbl = CCLabelBMFont::create(rows[i].title.c_str(), "bigFont.fnt");
        nameLbl->setAnchorPoint({0.f, 0.5f});
        nameLbl->setScale(0.36f);
        nameLbl->setPosition({10.f, y});
        m_scrollLayer->m_contentLayer->addChild(nameLbl);

        auto leftSpr = CCSprite::createWithSpriteFrameName("GJ_arrow_01_001.png");
        leftSpr->setScale(0.48f);
        auto leftBtn = CCMenuItemSpriteExtra::create(leftSpr, this, menu_selector(ArchitectPopup::onPrevOption));
        leftBtn->setTag(static_cast<int>(i));
        leftBtn->setPosition({238.f, y});
        rowMenu->addChild(leftBtn);

        auto valLbl = CCLabelBMFont::create("", "goldFont.fnt");
        valLbl->setScale(0.44f);
        valLbl->setPosition({310.f, y});
        m_scrollLayer->m_contentLayer->addChild(valLbl);

        auto rightSpr = CCSprite::createWithSpriteFrameName("GJ_arrow_01_001.png");
        rightSpr->setScale(0.48f);
        rightSpr->setFlipX(true);
        auto rightBtn = CCMenuItemSpriteExtra::create(rightSpr, this, menu_selector(ArchitectPopup::onNextOption));
        rightBtn->setTag(static_cast<int>(i));
        rightBtn->setPosition({382.f, y});
        rowMenu->addChild(rightBtn);

        m_valueLabels.push_back(valLbl);
        m_valueGetters.push_back(rows[i].getter);
    }

    m_scrollLayer->scrollToTop();
}

void ArchitectPopup::refreshAllLabels() {
    auto report = GameplayAnalyzer::get().analyze();
    if (m_summaryLabel) {
        if (report.hasData) {
            std::string s = fmt::format(
                "Run: {:.1f}s | {} clicks ({:.1f} CPS) | Sync {:.0f}% | Est: {} ({})",
                report.durationSec, report.totalClicks, report.averageCPS,
                report.rhythmConsistency * 100.f, report.difficultyLabel, report.styleSummary
            );
            m_summaryLabel->setString(s.c_str());
        } else {
            m_summaryLabel->setString("No playtest trace recorded yet — Playtest to record or generate procedurally!");
        }
    }

    for (size_t i = 0; i < m_valueLabels.size() && i < m_valueGetters.size(); ++i) {
        m_valueLabels[i]->setString(m_valueGetters[i]().c_str());
    }
}

void ArchitectPopup::openSongIDDialog() {
    geode::createQuickPopup(
        "Custom Song ID",
        fmt::format("Current Song ID: {}\nCycle +1000 or reset to 701013 (Future Funk)?", m_cfg.songID),
        "Reset 701013", "+1000 ID",
        [this](auto*, bool btn2) {
            if (btn2) m_cfg.songID += 1000;
            else m_cfg.songID = 701013;
            m_cfg.applySong = true;
            if (m_editor && m_editor->m_level) {
                m_editor->m_level->m_songID = m_cfg.songID;
                m_editor->m_level->m_audioTrack = 0;
            }
            refreshAllLabels();
        }
    );
}

void ArchitectPopup::onPrevOption(CCObject* sender) {
    int idx = sender->getTag();
    switch (idx) {
        case 0: m_cfg.sourceMode = static_cast<SourceMode>((static_cast<int>(m_cfg.sourceMode) + 2) % 3); break;
        case 1: m_cfg.applySong = !m_cfg.applySong; break;
        case 2: m_cfg.songID = std::max(1, m_cfg.songID - 1); break;
        case 3: m_cfg.bpm = (m_cfg.bpm <= 60) ? 300 : m_cfg.bpm - 5; break;
        case 4: m_cfg.beatOffsetMs = (m_cfg.beatOffsetMs <= 0) ? 500 : m_cfg.beatOffsetMs - 25; break;
        case 5: m_cfg.beatSubdivision = (m_cfg.beatSubdivision <= 1) ? 4 : m_cfg.beatSubdivision - 1; break;
        case 6: m_cfg.syncIntensity = (m_cfg.syncIntensity <= 25) ? 100 : m_cfg.syncIntensity - 5; break;
        case 7: m_cfg.lengthUnit = static_cast<LengthUnit>((static_cast<int>(m_cfg.lengthUnit) + 3) % 4); break;
        case 8: m_cfg.exactBars = (m_cfg.exactBars <= 4) ? 128 : m_cfg.exactBars - 4; break;
        case 9: m_cfg.exactSeconds = (m_cfg.exactSeconds <= 10) ? 240 : m_cfg.exactSeconds - 5; break;
        case 10: m_cfg.exactBlocks = (m_cfg.exactBlocks <= 100) ? 12000 : m_cfg.exactBlocks - 100; break;
        case 11: {
            int pos = 0;
            for (int k = 0; k < 9; ++k) if (kObjectBudgets[k] == m_cfg.maxObjects) pos = k;
            m_cfg.maxObjects = kObjectBudgets[(pos + 8) % 9];
            break;
        }
        case 12: m_cfg.originMode = static_cast<OriginMode>((static_cast<int>(m_cfg.originMode) + 3) % 4); break;
        case 13: m_cfg.placeEndWall = !m_cfg.placeEndWall; break;
        case 14: m_cfg.difficultyPreset = (m_cfg.difficultyPreset + 14) % 15; break;
        case 15: m_cfg.fineDifficulty = (m_cfg.fineDifficulty <= -1.0f) ? 1.0f : m_cfg.fineDifficulty - 0.2f; break;
        case 16: m_cfg.fairnessMargin = (m_cfg.fairnessMargin <= 10) ? 45 : m_cfg.fairnessMargin - 2; break;
        case 17: m_cfg.maxCPS = (m_cfg.maxCPS <= 2.0f) ? 12.0f : m_cfg.maxCPS - 0.5f; break;
        case 18: m_cfg.minReactionMs = (m_cfg.minReactionMs <= 120) ? 450 : m_cfg.minReactionMs - 20; break;
        case 19: m_cfg.portalBufferBlocks = (m_cfg.portalBufferBlocks <= 1) ? 6 : m_cfg.portalBufferBlocks - 1; break;
        case 20: m_cfg.antiBlindJump = !m_cfg.antiBlindJump; break;
        case 21: m_cfg.maxSpikes = (m_cfg.maxSpikes + 3) % 4; break;
        case 22: m_cfg.allowModeSwitches = !m_cfg.allowModeSwitches; break;
        case 23: m_cfg.sectionBars = (m_cfg.sectionBars <= 1) ? 8 : m_cfg.sectionBars / 2; break;
        case 24: m_cfg.weightCube = (m_cfg.weightCube + 90) % 110; break;
        case 25: m_cfg.weightShip = (m_cfg.weightShip + 90) % 110; break;
        case 26: m_cfg.weightBall = (m_cfg.weightBall + 90) % 110; break;
        case 27: m_cfg.weightUFO = (m_cfg.weightUFO + 90) % 110; break;
        case 28: m_cfg.weightWave = (m_cfg.weightWave + 90) % 110; break;
        case 29: m_cfg.weightRobot = (m_cfg.weightRobot + 90) % 110; break;
        case 30: m_cfg.weightSpider = (m_cfg.weightSpider + 90) % 110; break;
        case 31: m_cfg.weightSwing = (m_cfg.weightSwing + 90) % 110; break;
        case 32: m_cfg.baseSpeedIdx = (m_cfg.baseSpeedIdx + 5) % 6; break;
        case 33: m_cfg.allowSpeedChanges = !m_cfg.allowSpeedChanges; break;
        case 34: m_cfg.orbMode = (m_cfg.orbMode + 2) % 3; break;
        case 35: m_cfg.padMode = (m_cfg.padMode + 2) % 3; break;
        case 36: m_cfg.allowGravityPortals = !m_cfg.allowGravityPortals; break;
        case 37: m_cfg.allowMiniPortals = !m_cfg.allowMiniPortals; break;
        case 38: m_cfg.decoTheme = static_cast<DecoTheme>((static_cast<int>(m_cfg.decoTheme) + 5) % 6); break;
        case 39: m_cfg.structureFill = static_cast<StructureFill>((static_cast<int>(m_cfg.structureFill) + 3) % 4); break;
        case 40: m_cfg.topGlowTrim = !m_cfg.topGlowTrim; break;
        case 41: m_cfg.edge3DL = !m_cfg.edge3DL; break;
        case 42: m_cfg.sawPillarCores = !m_cfg.sawPillarCores; break;
        case 43: m_cfg.colorPulseMode = (m_cfg.colorPulseMode + 2) % 3; break;
        default: break;
    }
    refreshAllLabels();
}

void ArchitectPopup::onNextOption(CCObject* sender) {
    int idx = sender->getTag();
    if (idx == 999) {
        openSongIDDialog();
        return;
    }
    switch (idx) {
        case 0: m_cfg.sourceMode = static_cast<SourceMode>((static_cast<int>(m_cfg.sourceMode) + 1) % 3); break;
        case 1: m_cfg.applySong = !m_cfg.applySong; break;
        case 2: {
            int pos = -1;
            for (int k = 0; k < 7; ++k) if (kSongPresets[k] == m_cfg.songID) pos = k;
            m_cfg.songID = kSongPresets[(pos + 1) % 7];
            break;
        }
        case 3: m_cfg.bpm = (m_cfg.bpm >= 300) ? 60 : m_cfg.bpm + 5; break;
        case 4: m_cfg.beatOffsetMs = (m_cfg.beatOffsetMs >= 500) ? 0 : m_cfg.beatOffsetMs + 25; break;
        case 5: m_cfg.beatSubdivision = (m_cfg.beatSubdivision >= 4) ? 1 : m_cfg.beatSubdivision + 1; break;
        case 6: m_cfg.syncIntensity = (m_cfg.syncIntensity >= 100) ? 25 : m_cfg.syncIntensity + 5; break;
        case 7: m_cfg.lengthUnit = static_cast<LengthUnit>((static_cast<int>(m_cfg.lengthUnit) + 1) % 4); break;
        case 8: m_cfg.exactBars = (m_cfg.exactBars >= 128) ? 4 : m_cfg.exactBars + 4; break;
        case 9: m_cfg.exactSeconds = (m_cfg.exactSeconds >= 240) ? 10 : m_cfg.exactSeconds + 5; break;
        case 10: m_cfg.exactBlocks = (m_cfg.exactBlocks >= 12000) ? 100 : m_cfg.exactBlocks + 100; break;
        case 11: {
            int pos = 0;
            for (int k = 0; k < 9; ++k) if (kObjectBudgets[k] == m_cfg.maxObjects) pos = k;
            m_cfg.maxObjects = kObjectBudgets[(pos + 1) % 9];
            break;
        }
        case 12: m_cfg.originMode = static_cast<OriginMode>((static_cast<int>(m_cfg.originMode) + 1) % 4); break;
        case 13: m_cfg.placeEndWall = !m_cfg.placeEndWall; break;
        case 14: m_cfg.difficultyPreset = (m_cfg.difficultyPreset + 1) % 15; break;
        case 15: m_cfg.fineDifficulty = (m_cfg.fineDifficulty >= 1.0f) ? -1.0f : m_cfg.fineDifficulty + 0.2f; break;
        case 16: m_cfg.fairnessMargin = (m_cfg.fairnessMargin >= 45) ? 10 : m_cfg.fairnessMargin + 2; break;
        case 17: m_cfg.maxCPS = (m_cfg.maxCPS >= 12.0f) ? 2.0f : m_cfg.maxCPS + 0.5f; break;
        case 18: m_cfg.minReactionMs = (m_cfg.minReactionMs >= 450) ? 120 : m_cfg.minReactionMs + 20; break;
        case 19: m_cfg.portalBufferBlocks = (m_cfg.portalBufferBlocks >= 6) ? 1 : m_cfg.portalBufferBlocks + 1; break;
        case 20: m_cfg.antiBlindJump = !m_cfg.antiBlindJump; break;
        case 21: m_cfg.maxSpikes = (m_cfg.maxSpikes + 1) % 4; break;
        case 22: m_cfg.allowModeSwitches = !m_cfg.allowModeSwitches; break;
        case 23: m_cfg.sectionBars = (m_cfg.sectionBars >= 8) ? 1 : m_cfg.sectionBars * 2; break;
        case 24: m_cfg.weightCube = (m_cfg.weightCube + 10) % 110; break;
        case 25: m_cfg.weightShip = (m_cfg.weightShip + 10) % 110; break;
        case 26: m_cfg.weightBall = (m_cfg.weightBall + 10) % 110; break;
        case 27: m_cfg.weightUFO = (m_cfg.weightUFO + 10) % 110; break;
        case 28: m_cfg.weightWave = (m_cfg.weightWave + 10) % 110; break;
        case 29: m_cfg.weightRobot = (m_cfg.weightRobot + 10) % 110; break;
        case 30: m_cfg.weightSpider = (m_cfg.weightSpider + 10) % 110; break;
        case 31: m_cfg.weightSwing = (m_cfg.weightSwing + 10) % 110; break;
        case 32: m_cfg.baseSpeedIdx = (m_cfg.baseSpeedIdx + 1) % 6; break;
        case 33: m_cfg.allowSpeedChanges = !m_cfg.allowSpeedChanges; break;
        case 34: m_cfg.orbMode = (m_cfg.orbMode + 1) % 3; break;
        case 35: m_cfg.padMode = (m_cfg.padMode + 1) % 3; break;
        case 36: m_cfg.allowGravityPortals = !m_cfg.allowGravityPortals; break;
        case 37: m_cfg.allowMiniPortals = !m_cfg.allowMiniPortals; break;
        case 38: m_cfg.decoTheme = static_cast<DecoTheme>((static_cast<int>(m_cfg.decoTheme) + 1) % 6); break;
        case 39: m_cfg.structureFill = static_cast<StructureFill>((static_cast<int>(m_cfg.structureFill) + 1) % 4); break;
        case 40: m_cfg.topGlowTrim = !m_cfg.topGlowTrim; break;
        case 41: m_cfg.edge3DL = !m_cfg.edge3DL; break;
        case 42: m_cfg.sawPillarCores = !m_cfg.sawPillarCores; break;
        case 43: m_cfg.colorPulseMode = (m_cfg.colorPulseMode + 1) % 3; break;
        default: break;
    }
    refreshAllLabels();
}

void ArchitectPopup::onResetTrace(CCObject*) {
    GameplayAnalyzer::get().clear();
    m_cfg.sourceMode = SourceMode::ProceduralPhysics;
    refreshAllLabels();
}

void ArchitectPopup::onGenerate(CCObject*) {
    if (!m_editor) return;

    if (m_cfg.applySong && m_editor->m_level) {
        m_editor->m_level->m_songID = m_cfg.songID;
        m_editor->m_level->m_audioTrack = 0;
    }

    if (m_cfg.originMode == OriginMode::CameraCenter && m_editor->m_objectLayer) {
        float camX = -m_editor->m_objectLayer->getPositionX() + 180.f;
        m_cfg.resolvedStartX = std::max(300.f, camX);
    } else if (m_cfg.originMode == OriginMode::EndOfLevel) {
        m_cfg.resolvedStartX = std::max(300.f, m_editor->m_lastObjectX + 90.f);
    } else {
        m_cfg.resolvedStartX = 300.f;
    }

    int count = 0;
    std::string levelStr = LevelGenerator::generateLevelString(m_cfg, GameplayAnalyzer::get(), count);

    if (!levelStr.empty() && count > 0) {
        m_editor->createObjectsFromString(levelStr, false, false);
        Notification::create(
            fmt::format("Generated {} objects! (Ctrl+Z to Undo)", count),
            NotificationIcon::Success
        )->show();
    }

    this->onClose(nullptr);
}
