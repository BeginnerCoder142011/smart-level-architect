#include "ArchitectPopup.hpp"

// ============================================================================
// IN-GAME SAVED SONG LIBRARY PICKER SUB-POPUP
// ============================================================================
SavedSongPickerPopup* SavedSongPickerPopup::create(std::function<void(const SavedSongEntry&)> onSelect) {
    auto ret = new SavedSongPickerPopup();
    if (ret && ret->init(std::move(onSelect))) {
        ret->autorelease();
        return ret;
    }
    CC_SAFE_DELETE(ret);
    return nullptr;
}

bool SavedSongPickerPopup::init(std::function<void(const SavedSongEntry&)> onSelect) {
    if (!FLAlertLayer::init(180)) return false;
    m_onSelect = std::move(onSelect);
    m_songs = GameplayAnalyzer::getSavedLibrarySongs();

    auto winSize = CCDirector::sharedDirector()->getWinSize();
    float cx = winSize.width * 0.5f;
    float cy = winSize.height * 0.5f;

    // Attach safely to FLAlertLayer's existing m_mainLayer & m_buttonMenu!
    auto bg = CCScale9Sprite::create("GJ_square02.png");
    bg->setContentSize({380.f, 245.f});
    bg->setPosition({cx, cy});
    m_mainLayer->addChild(bg);

    auto title = CCLabelBMFont::create("Saved Custom Song Library", "goldFont.fnt");
    title->setScale(0.68f);
    title->setPosition({cx, cy + 104.f});
    m_mainLayer->addChild(title);

    auto closeSpr = CCSprite::createWithSpriteFrameName("GJ_closeBtn_001.png");
    closeSpr->setScale(0.75f);
    auto closeBtn = CCMenuItemSpriteExtra::create(closeSpr, this, menu_selector(SavedSongPickerPopup::onClose));
    closeBtn->setPosition({cx - 178.f, cy + 110.f});
    m_buttonMenu->addChild(closeBtn);

    auto listBg = CCScale9Sprite::create("square02b_001.png");
    listBg->setColor({0, 0, 0});
    listBg->setOpacity(110);
    listBg->setContentSize({346.f, 178.f});
    listBg->setPosition({cx, cy - 10.f});
    m_mainLayer->addChild(listBg);

    if (m_songs.empty()) {
        auto emptyLbl = CCLabelBMFont::create(
            "No downloaded custom songs found in your GD library yet!\nDownload songs in GD's Custom Song menu first.",
            "chatFont.fnt"
        );
        emptyLbl->setScale(0.7f);
        emptyLbl->setAlignment(kCCTextAlignmentCenter);
        emptyLbl->setPosition({cx, cy - 10.f});
        m_mainLayer->addChild(emptyLbl);
    } else {
        float viewW = 340.f;
        float viewH = 172.f;
        float rowH = 38.f;
        float totalH = std::max(viewH, static_cast<float>(m_songs.size()) * rowH);

        m_scrollLayer = geode::ScrollLayer::create({viewW, viewH}, true);
        m_scrollLayer->setPosition({cx - viewW * 0.5f, cy - 10.f - viewH * 0.5f});
        m_mainLayer->addChild(m_scrollLayer);

        m_scrollLayer->m_contentLayer->setContentSize({viewW, totalH});

        auto rowMenu = CCMenu::create();
        rowMenu->setPosition({0.f, 0.f});
        rowMenu->setContentSize({viewW, totalH});
        m_scrollLayer->m_contentLayer->addChild(rowMenu);

        for (size_t i = 0; i < m_songs.size(); ++i) {
            const auto& s = m_songs[i];
            float y = totalH - (static_cast<float>(i) + 0.5f) * rowH;

            auto card = CCScale9Sprite::create("GJ_square05.png");
            card->setContentSize({332.f, 34.f});
            card->setPosition({viewW * 0.5f, y});
            m_scrollLayer->m_contentLayer->addChild(card);

            std::string titleLine = fmt::format("{} - {}", s.title, s.artist);
            if (titleLine.size() > 36) titleLine = titleLine.substr(0, 33) + "...";

            auto nameLbl = CCLabelBMFont::create(titleLine.c_str(), "goldFont.fnt");
            nameLbl->setAnchorPoint({0.f, 0.5f});
            nameLbl->setScale(0.44f);
            nameLbl->setPosition({14.f, y + 6.f});
            m_scrollLayer->m_contentLayer->addChild(nameLbl);

            std::string subLine = fmt::format("SongID: {}   Size: {}", s.songID, s.sizeText);
            auto subLbl = CCLabelBMFont::create(subLine.c_str(), "chatFont.fnt");
            subLbl->setAnchorPoint({0.f, 0.5f});
            subLbl->setScale(0.58f);
            subLbl->setPosition({14.f, y - 8.f});
            m_scrollLayer->m_contentLayer->addChild(subLbl);

            auto useSpr = ButtonSprite::create("Use", 46, true, "bigFont.fnt", "GJ_button_01.png", 22.f, 0.42f);
            auto useBtn = CCMenuItemSpriteExtra::create(useSpr, this, menu_selector(SavedSongPickerPopup::onSelectSongBtn));
            useBtn->setTag(static_cast<int>(i));
            useBtn->setPosition({viewW - 34.f, y});
            rowMenu->addChild(useBtn);
        }

        // Start scrolled cleanly to the top
        m_scrollLayer->m_contentLayer->setPositionY(viewH - totalH);
    }

    this->setKeypadEnabled(true);
    return true;
}

void SavedSongPickerPopup::onSelectSongBtn(CCObject* sender) {
    int idx = sender->getTag();
    if (idx >= 0 && idx < static_cast<int>(m_songs.size())) {
        if (m_onSelect) m_onSelect(m_songs[idx]);
    }
    this->onClose(nullptr);
}

void SavedSongPickerPopup::onClose(CCObject*) {
    this->removeFromParentAndCleanup(true);
}

void SavedSongPickerPopup::keyBackClicked() {
    this->onClose(nullptr);
}

// ============================================================================
// MAIN SMART LEVEL ARCHITECT POPUP (42 SCROLLABLE OPTIONS + SAVED SONG BAR)
// ============================================================================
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
    if (!FLAlertLayer::init(160)) return false;
    m_editor = editor;

    auto report = GameplayAnalyzer::get().analyze();
    if (report.hasData) {
        m_cfg.useRecordedGameplay = true;
        m_cfg.difficultyIdx = report.suggestedDifficultyIdx;
    }

    // Read current level custom song if already set
    if (m_editor && m_editor->m_levelSettings) {
        int curID = m_editor->m_levelSettings->m_customSongID;
        if (curID > 0) {
            m_cfg.selectedSongID = curID;
            m_selectedSong.songID = curID;
            m_selectedSong.title = fmt::format("Level Song #{}", curID);
            m_selectedSong.artist = "Current Level Audio";
            for (const auto& s : GameplayAnalyzer::getSavedLibrarySongs()) {
                if (s.songID == curID) {
                    m_selectedSong = s;
                    break;
                }
            }
        }
    }

    auto winSize = CCDirector::sharedDirector()->getWinSize();
    float cx = winSize.width * 0.5f;
    float cy = winSize.height * 0.5f;

    // Safely add children to FLAlertLayer's existing m_mainLayer & m_buttonMenu
    auto bg = CCScale9Sprite::create("GJ_square01.png");
    bg->setContentSize({440.f, 290.f});
    bg->setPosition({cx, cy});
    m_mainLayer->addChild(bg);

    auto title = CCLabelBMFont::create("Smart Level Architect", "goldFont.fnt");
    title->setScale(0.72f);
    title->setPosition({cx, cy + 129.f});
    m_mainLayer->addChild(title);

    auto closeSpr = CCSprite::createWithSpriteFrameName("GJ_closeBtn_001.png");
    closeSpr->setScale(0.78f);
    auto closeBtn = CCMenuItemSpriteExtra::create(closeSpr, this, menu_selector(ArchitectPopup::onClose));
    closeBtn->setPosition({cx - 208.f, cy + 133.f});
    m_buttonMenu->addChild(closeBtn);

    // Top Saved Song Selection Bar (inspired by GD Custom Song Selection)
    auto songBox = CCScale9Sprite::create("GJ_square05.png");
    songBox->setContentSize({404.f, 34.f});
    songBox->setPosition({cx, cy + 98.f});
    m_mainLayer->addChild(songBox);

    m_songBannerLabel = CCLabelBMFont::create("", "goldFont.fnt");
    m_songBannerLabel->setAnchorPoint({0.f, 0.5f});
    m_songBannerLabel->setScale(0.42f);
    m_songBannerLabel->setPosition({cx - 194.f, cy + 98.f});
    m_mainLayer->addChild(m_songBannerLabel);

    auto savedSpr = ButtonSprite::create("Saved Songs", 84, true, "bigFont.fnt", "GJ_button_04.png", 22.f, 0.36f);
    auto savedBtn = CCMenuItemSpriteExtra::create(savedSpr, this, menu_selector(ArchitectPopup::onOpenSongLibrary));
    savedBtn->setPosition({cx + 150.f, cy + 98.f});
    m_buttonMenu->addChild(savedBtn);

    // Gameplay Analysis & Live Object Counter Strip
    m_headerStatsLabel = CCLabelBMFont::create("", "chatFont.fnt");
    m_headerStatsLabel->setScale(0.62f);
    m_headerStatsLabel->setPosition({cx, cy + 72.f});
    m_mainLayer->addChild(m_headerStatsLabel);

    // Scrollable Container for 42 Options
    auto scrollBg = CCScale9Sprite::create("square02b_001.png");
    scrollBg->setColor({0, 0, 0});
    scrollBg->setOpacity(105);
    scrollBg->setContentSize({406.f, 152.f});
    scrollBg->setPosition({cx, cy - 14.f});
    m_mainLayer->addChild(scrollBg);

    m_scrollLayer = geode::ScrollLayer::create({400.f, 146.f}, true);
    m_scrollLayer->setPosition({cx - 200.f, cy - 87.f});
    m_mainLayer->addChild(m_scrollLayer);

    // Bottom Action Buttons
    auto genSpr = ButtonSprite::create("Generate Level", 165, true, "goldFont.fnt", "GJ_button_01.png", 30.f, 0.58f);
    auto genBtn = CCMenuItemSpriteExtra::create(genSpr, this, menu_selector(ArchitectPopup::onGenerate));
    genBtn->setPosition({cx - 65.f, cy - 116.f});
    m_buttonMenu->addChild(genBtn);

    auto rstSpr = ButtonSprite::create("Reset Trace", 105, true, "bigFont.fnt", "GJ_button_06.png", 30.f, 0.42f);
    auto rstBtn = CCMenuItemSpriteExtra::create(rstSpr, this, menu_selector(ArchitectPopup::onClearTrace));
    rstBtn->setPosition({cx + 105.f, cy - 116.f});
    m_buttonMenu->addChild(rstBtn);

    updateHeaderBanner();
    rebuildOptionsList();

    this->setKeypadEnabled(true);
    return true;
}

void ArchitectPopup::updateHeaderBanner() {
    if (m_selectedSong.songID > 0) {
        std::string songText = fmt::format(
            "Song: {} - {} (ID: {})",
            m_selectedSong.title, m_selectedSong.artist, m_selectedSong.songID
        );
        if (songText.size() > 48) songText = songText.substr(0, 45) + "...";
        m_songBannerLabel->setString(songText.c_str());
    } else {
        m_songBannerLabel->setString("Song: Level Default (Click 'Saved Songs' to pick)");
    }

    auto rep = GameplayAnalyzer::get().analyze();
    int estObjs = LevelGenerator::estimateObjectCount(m_cfg);
    int secs = (m_cfg.lengthMode == LengthMode::ExactBars)
        ? static_cast<int>(m_cfg.exactBars * 4.f * (60.f / std::max(60, m_cfg.bpm)))
        : m_cfg.exactSeconds;

    std::string stats;
    if (rep.hasData) {
        stats = fmt::format(
            "Trace: {:.1f}s ({:.1f} CPS, {}) | Est. Objects: ~{} / Cap {} | {}",
            rep.durationSec, rep.averageCPS, rep.difficultyLabel,
            estObjs, m_cfg.maxObjectsCap, LevelGenerator::getLengthCategory(secs)
        );
    } else {
        stats = fmt::format(
            "Mode: Procedural | Est. Objects: ~{} / Cap {} | Length: {} ({}s)",
            estObjs, m_cfg.maxObjectsCap, LevelGenerator::getLengthCategory(secs), secs
        );
    }
    m_headerStatsLabel->setString(stats.c_str());
}

void ArchitectPopup::rebuildOptionsList() {
    if (!m_scrollLayer) return;

    float prevOffsetY = m_scrollLayer->m_contentLayer->getPositionY();
    bool hadContent = (m_scrollLayer->m_contentLayer->getChildrenCount() > 0);

    m_scrollLayer->m_contentLayer->removeAllChildrenWithCleanup(true);

    struct OptionItem {
        int id;
        std::string label;
        std::string value;
    };

    const char* speedNames[] = { "0.5x Slow", "1x Normal", "2x Fast", "3x Very Fast", "4x Extreme" };
    const char* speedChgNames[] = { "None", "Chorus Boosts", "Progressive Ramp", "Chaotic" };
    const char* curveNames[] = { "Flat Steady", "Gradual Build-Up", "Drop Climax", "Wave-Focused" };
    const char* bufNames[] = { "0.5 Beats", "1.0 Beat", "1.5 Beats", "2.0 Beats" };
    const char* densityNames[] = { "Sparse (40%)", "Balanced (70%)", "Dense (100%)", "Packed (130%)" };
    const char* decoDensNames[] = { "Minimal", "Standard", "Rich", "Ultra-Detailed" };
    const char* rotNames[] = { "All Modes Mix", "Classic 2.1 Mix", "2.2 Modern Mix", "Single Mode" };
    const char* orbNames[] = { "OFF", "Basic Yellow/Pink", "Full Orb Variety", "Orb Chains" };
    const char* padNames[] = { "OFF", "Floor Pads", "Pads + Gravity Pads" };
    const char* gravNames[] = { "OFF", "Occasional", "Frequent Sync" };
    const char* mirNames[] = { "OFF", "2.2 Reverse", "Classic Mirror" };
    const char* sizeNames[] = { "OFF", "Mini Transitions", "Mixed Mini/Normal" };
    const char* dualNames[] = { "OFF", "Symmetrical Duals", "Asymmetrical Duals" };
    const char* structNames[] = { "Flat Runways", "Stepped Towers", "Floating Islands", "Caverns & Tunnels" };
    const char* camNames[] = { "OFF", "Subtle Beat Zoom", "Drop Zoom + Shake" };
    const char* lenModeNames[] = { "Exact Seconds", "Exact Musical Bars", "From Playtest Run" };

    std::string capStr = (m_cfg.maxObjectsCap >= 100000)
        ? "Unlimited"
        : fmt::format("{} objs", m_cfg.maxObjectsCap);

    // 42 Distinct Scrollable Options
    std::vector<OptionItem> items = {
        { 1,  "01. Generation Source",        m_cfg.useRecordedGameplay ? "From Playtest Run" : "Procedural Physics" },
        { 2,  "02. Auto-Apply Saved Song",    m_cfg.applySongToLevel ? "ON" : "OFF" },
        { 3,  "03. Song BPM (+10)",           fmt::format("{} BPM", m_cfg.bpm) },
        { 4,  "04. Fine Tune BPM (+1)",       fmt::format("{} BPM", m_cfg.bpm) },
        { 5,  "05. Beat Snap Subdivision",    fmt::format("1/{} Beat", m_cfg.beatSubdivision) },
        { 6,  "06. Length Measurement Mode",  lenModeNames[static_cast<int>(m_cfg.lengthMode)] },
        { 7,  "07. Exact Length (Seconds)",   fmt::format("{}s ({})", m_cfg.exactSeconds, LevelGenerator::getLengthCategory(m_cfg.exactSeconds)) },
        { 8,  "08. Exact Length (Bars)",      fmt::format("{} Bars", m_cfg.exactBars) },
        { 9,  "09. Starting Speed Portal",    speedNames[m_cfg.startSpeedIdx] },
        { 10, "10. Dynamic Speed Changes",    speedChgNames[m_cfg.speedChangeMode] },
        { 11, "11. Target Difficulty Rating", LevelGenerator::getDifficultyName(m_cfg.difficultyIdx) },
        { 12, "12. Difficulty Progression",   curveNames[m_cfg.difficultyCurve] },
        { 13, "13. Fairness Clearance",       fmt::format("{} px Safe Margin", m_cfg.fairnessMargin) },
        { 14, "14. Max Consecutive Spikes",   fmt::format("{} Spike(s)", m_cfg.maxConsecutiveSpikes) },
        { 15, "15. Portal Sightread Buffer",  bufNames[m_cfg.portalBufferIdx] },
        { 16, "16. Allow Blind Transitions",  m_cfg.allowBlindTransitions ? "ON" : "OFF (Safe)" },
        { 17, "17. Max Object Count Cap",     capStr },
        { 18, "18. Gameplay Obstacle Density",densityNames[m_cfg.gameplayDensityIdx] },
        { 19, "19. Decoration Detail Density",decoDensNames[m_cfg.decoDensityIdx] },
        { 20, "20. Gamemode Rotation Style",  rotNames[m_cfg.modeRotationStyle] },
        { 21, "21. Cube Gamemode",            m_cfg.enableCube ? "Enabled" : "Disabled" },
        { 22, "22. Ship Gamemode",            m_cfg.enableShip ? "Enabled" : "Disabled" },
        { 23, "23. Ball Gamemode",            m_cfg.enableBall ? "Enabled" : "Disabled" },
        { 24, "24. UFO Gamemode",             m_cfg.enableUFO ? "Enabled" : "Disabled" },
        { 25, "25. Wave Gamemode",            m_cfg.enableWave ? "Enabled" : "Disabled" },
        { 26, "26. Robot Gamemode",           m_cfg.enableRobot ? "Enabled" : "Disabled" },
        { 27, "27. Spider Gamemode",          m_cfg.enableSpider ? "Enabled" : "Disabled" },
        { 28, "28. Swing (2.2) Gamemode",     m_cfg.enableSwing ? "Enabled" : "Disabled" },
        { 29, "29. Jump Orbs & Orb Chains",   orbNames[m_cfg.orbStyleIdx] },
        { 30, "30. Jump Pads & Gravity Pads", padNames[m_cfg.padStyleIdx] },
        { 31, "31. Gravity Portals",          gravNames[m_cfg.gravityPortalIdx] },
        { 32, "32. Mirror / 2.2 Reverse",     mirNames[m_cfg.mirrorReverseIdx] },
        { 33, "33. Mini / Normal Size Portals",sizeNames[m_cfg.sizePortalIdx] },
        { 34, "34. Dual Mode Sections",       dualNames[m_cfg.dualModeIdx] },
        { 35, "35. Architecture & Structures",structNames[m_cfg.structureStyleIdx] },
        { 36, "36. Visual Decoration Theme",  LevelGenerator::getDecoThemeName(m_cfg.decoTheme) },
        { 37, "37. Bevel Tops & 3DL Edges",   m_cfg.decoBevelAnd3DL ? "ON" : "OFF" },
        { 38, "38. Inner Pillar Saw Cores",   m_cfg.decoSawCores ? "ON" : "OFF" },
        { 39, "39. Air Beat-Pulse Rings",     m_cfg.decoPulseRings ? "ON" : "OFF" },
        { 40, "40. BPM BG Color Triggers",    m_cfg.decoBgColorPulses ? "ON" : "OFF" },
        { 41, "41. 2.2 Camera Zoom & Shake",  camNames[m_cfg.cameraEffectIdx] },
        { 42, "42. Randomize Seed Now",       fmt::format("Seed: {}", m_cfg.seed == 0 ? 1337 : m_cfg.seed) }
    };

    float viewW = 400.f;
    float viewH = 146.f;
    float rowH = 26.f;
    float totalH = static_cast<float>(items.size()) * rowH;

    m_scrollLayer->m_contentLayer->setContentSize({viewW, totalH});

    auto menu = CCMenu::create();
    menu->setPosition({0.f, 0.f});
    menu->setContentSize({viewW, totalH});
    m_scrollLayer->m_contentLayer->addChild(menu);

    for (size_t i = 0; i < items.size(); ++i) {
        float y = totalH - (static_cast<float>(i) + 0.5f) * rowH;

        auto rowBg = CCScale9Sprite::create("square02b_001.png");
        rowBg->setColor((i % 2 == 0) ? ccColor3B{25, 32, 52} : ccColor3B{18, 24, 40});
        rowBg->setOpacity(170);
        rowBg->setContentSize({392.f, 23.f});
        rowBg->setPosition({viewW * 0.5f, y});
        m_scrollLayer->m_contentLayer->addChild(rowBg);

        auto nameLbl = CCLabelBMFont::create(items[i].label.c_str(), "chatFont.fnt");
        nameLbl->setAnchorPoint({0.f, 0.5f});
        nameLbl->setScale(0.68f);
        nameLbl->setPosition({12.f, y});
        m_scrollLayer->m_contentLayer->addChild(nameLbl);

        auto valSpr = ButtonSprite::create(items[i].value.c_str(), 145, true, "bigFont.fnt", "GJ_button_04.png", 20.f, 0.36f);
        auto valBtn = CCMenuItemSpriteExtra::create(valSpr, this, menu_selector(ArchitectPopup::onOptionButtonClicked));
        valBtn->setTag(items[i].id);
        valBtn->setPosition({viewW - 84.f, y});
        menu->addChild(valBtn);
    }

    if (!hadContent) {
        m_scrollLayer->m_contentLayer->setPositionY(viewH - totalH);
    } else {
        m_scrollLayer->m_contentLayer->setPositionY(std::clamp(prevOffsetY, viewH - totalH, 0.f));
    }
}

void ArchitectPopup::onOptionButtonClicked(CCObject* sender) {
    int id = sender->getTag();
    switch (id) {
        case 1: m_cfg.useRecordedGameplay = !m_cfg.useRecordedGameplay; break;
        case 2: m_cfg.applySongToLevel = !m_cfg.applySongToLevel; break;
        case 3: m_cfg.bpm += 10; if (m_cfg.bpm > 300) m_cfg.bpm = 60; break;
        case 4: m_cfg.bpm += 1;  if (m_cfg.bpm > 300) m_cfg.bpm = 60; break;
        case 5: m_cfg.beatSubdivision = (m_cfg.beatSubdivision % 4) + 1; break;
        case 6: m_cfg.lengthMode = static_cast<LengthMode>((static_cast<int>(m_cfg.lengthMode) + 1) % 3); break;
        case 7:
            if (m_cfg.exactSeconds < 30) m_cfg.exactSeconds += 5;
            else if (m_cfg.exactSeconds < 120) m_cfg.exactSeconds += 15;
            else m_cfg.exactSeconds += 30;
            if (m_cfg.exactSeconds > 240) m_cfg.exactSeconds = 5;
            break;
        case 8:
            m_cfg.exactBars += 4;
            if (m_cfg.exactBars > 128) m_cfg.exactBars = 4;
            break;
        case 9:  m_cfg.startSpeedIdx = (m_cfg.startSpeedIdx + 1) % 5; break;
        case 10: m_cfg.speedChangeMode = (m_cfg.speedChangeMode + 1) % 4; break;
        case 11: m_cfg.difficultyIdx = (m_cfg.difficultyIdx + 1) % 14; break;
        case 12: m_cfg.difficultyCurve = (m_cfg.difficultyCurve + 1) % 4; break;
        case 13: m_cfg.fairnessMargin += 4; if (m_cfg.fairnessMargin > 44) m_cfg.fairnessMargin = 8; break;
        case 14: m_cfg.maxConsecutiveSpikes = (m_cfg.maxConsecutiveSpikes % 4) + 1; break;
        case 15: m_cfg.portalBufferIdx = (m_cfg.portalBufferIdx + 1) % 4; break;
        case 16: m_cfg.allowBlindTransitions = !m_cfg.allowBlindTransitions; break;
        case 17: {
            static const int caps[] = { 500, 1000, 2500, 5000, 10000, 25000, 50000, 100000 };
            int next = 500;
            for (int i = 0; i < 8; ++i) {
                if (caps[i] == m_cfg.maxObjectsCap) { next = caps[(i + 1) % 8]; break; }
            }
            m_cfg.maxObjectsCap = next;
            break;
        }
        case 18: m_cfg.gameplayDensityIdx = (m_cfg.gameplayDensityIdx + 1) % 4; break;
        case 19: m_cfg.decoDensityIdx = (m_cfg.decoDensityIdx + 1) % 4; break;
        case 20: m_cfg.modeRotationStyle = (m_cfg.modeRotationStyle + 1) % 4; break;
        case 21: m_cfg.enableCube = !m_cfg.enableCube; break;
        case 22: m_cfg.enableShip = !m_cfg.enableShip; break;
        case 23: m_cfg.enableBall = !m_cfg.enableBall; break;
        case 24: m_cfg.enableUFO = !m_cfg.enableUFO; break;
        case 25: m_cfg.enableWave = !m_cfg.enableWave; break;
        case 26: m_cfg.enableRobot = !m_cfg.enableRobot; break;
        case 27: m_cfg.enableSpider = !m_cfg.enableSpider; break;
        case 28: m_cfg.enableSwing = !m_cfg.enableSwing; break;
        case 29: m_cfg.orbStyleIdx = (m_cfg.orbStyleIdx + 1) % 4; break;
        case 30: m_cfg.padStyleIdx = (m_cfg.padStyleIdx + 1) % 3; break;
        case 31: m_cfg.gravityPortalIdx = (m_cfg.gravityPortalIdx + 1) % 3; break;
        case 32: m_cfg.mirrorReverseIdx = (m_cfg.mirrorReverseIdx + 1) % 3; break;
        case 33: m_cfg.sizePortalIdx = (m_cfg.sizePortalIdx + 1) % 3; break;
        case 34: m_cfg.dualModeIdx = (m_cfg.dualModeIdx + 1) % 3; break;
        case 35: m_cfg.structureStyleIdx = (m_cfg.structureStyleIdx + 1) % 4; break;
        case 36: m_cfg.decoTheme = static_cast<DecoTheme>((static_cast<int>(m_cfg.decoTheme) + 1) % 6); break;
        case 37: m_cfg.decoBevelAnd3DL = !m_cfg.decoBevelAnd3DL; break;
        case 38: m_cfg.decoSawCores = !m_cfg.decoSawCores; break;
        case 39: m_cfg.decoPulseRings = !m_cfg.decoPulseRings; break;
        case 40: m_cfg.decoBgColorPulses = !m_cfg.decoBgColorPulses; break;
        case 41: m_cfg.cameraEffectIdx = (m_cfg.cameraEffectIdx + 1) % 3; break;
        case 42: m_cfg.seed = static_cast<unsigned int>(std::rand() % 899999 + 100000); break;
        default: break;
    }

    updateHeaderBanner();
    rebuildOptionsList();
}

void ArchitectPopup::applySongToCurrentLevel(int songID) {
    if (!m_editor || !m_editor->m_levelSettings || songID <= 0) return;
    m_editor->m_levelSettings->m_customSongID = songID;
    m_editor->m_levelSettings->m_songID = 0;
    if (m_editor->m_level) {
        m_editor->m_level->m_songID = songID;
    }
}

void ArchitectPopup::onOpenSongLibrary(CCObject*) {
    auto picker = SavedSongPickerPopup::create([this](const SavedSongEntry& picked) {
        m_selectedSong = picked;
        m_cfg.selectedSongID = picked.songID;
        if (m_cfg.applySongToLevel) {
            this->applySongToCurrentLevel(picked.songID);
        }
        this->updateHeaderBanner();
    });
    if (picker) picker->show();
}

void ArchitectPopup::onClearTrace(CCObject*) {
    GameplayAnalyzer::get().clear();
    m_cfg.useRecordedGameplay = false;
    updateHeaderBanner();
    rebuildOptionsList();
}

void ArchitectPopup::onGenerate(CCObject*) {
    if (!m_editor) return;

    if (m_cfg.applySongToLevel && m_cfg.selectedSongID > 0) {
        applySongToCurrentLevel(m_cfg.selectedSongID);
    }

    if (m_editor->m_objectLayer) {
        float camX = -m_editor->m_objectLayer->getPositionX() + 180.f;
        m_cfg.startX = std::max(300.f, camX);
    }

    int placedCount = 0;
    std::string levelStr = LevelGenerator::generateLevelString(m_cfg, GameplayAnalyzer::get(), placedCount);

    if (!levelStr.empty() && placedCount > 0) {
        // Spawn objects cleanly with Undo enabled; never pass nullptr to updateObjectColors!
        m_editor->createObjectsFromString(levelStr, false, false);
        if (m_editor->m_editorUI) {
            m_editor->m_editorUI->deselectAll();
            m_editor->m_editorUI->updateButtons();
        }
    }

    this->onClose(nullptr);
}

void ArchitectPopup::onClose(CCObject*) {
    this->removeFromParentAndCleanup(true);
}

void ArchitectPopup::keyBackClicked() {
    this->onClose(nullptr);
}
