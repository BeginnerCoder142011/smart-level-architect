#include <Geode/Geode.hpp>
#include <Geode/modify/LevelEditorLayer.hpp>
#include <Geode/modify/EditorUI.hpp>
#include <Geode/modify/PlayerObject.hpp>
#include "GameplayAnalyzer.hpp"
#include "ArchitectPopup.hpp"

using namespace geode::prelude;

namespace {
    ActiveGamemode detectPlayerMode(PlayerObject* p) {
        if (!p) return ActiveGamemode::Cube;
        if (p->m_isShip)   return ActiveGamemode::Ship;
        if (p->m_isBall)   return ActiveGamemode::Ball;
        if (p->m_isBird)   return ActiveGamemode::UFO;
        if (p->m_isDart)   return ActiveGamemode::Wave;
        if (p->m_isRobot)  return ActiveGamemode::Robot;
        if (p->m_isSpider) return ActiveGamemode::Spider;
        if (p->m_isSwing)  return ActiveGamemode::Swing;
        return ActiveGamemode::Cube;
    }

    float g_sessionClock = 0.f;
}

class $modify(SmartPlayerHook, PlayerObject) {
    void pushButton(PlayerButton btn) {
        PlayerObject::pushButton(btn);
        if (btn == PlayerButton::Jump && GameplayAnalyzer::get().isRecording()) {
            InputEventSample ev;
            ev.x = this->getPositionX();
            ev.y = this->getPositionY();
            ev.pressed = true;
            ev.mode = detectPlayerMode(this);
            ev.onGround = this->m_isOnGround;
            ev.timestamp = g_sessionClock;
            GameplayAnalyzer::get().recordInput(ev);
        }
    }

    void releaseButton(PlayerButton btn) {
        PlayerObject::releaseButton(btn);
        if (btn == PlayerButton::Jump && GameplayAnalyzer::get().isRecording()) {
            InputEventSample ev;
            ev.x = this->getPositionX();
            ev.y = this->getPositionY();
            ev.pressed = false;
            ev.mode = detectPlayerMode(this);
            ev.onGround = this->m_isOnGround;
            ev.timestamp = g_sessionClock;
            GameplayAnalyzer::get().recordInput(ev);
        }
    }
};

class $modify(SmartEditorLayerHook, LevelEditorLayer) {
    void onPlaytest() {
        LevelEditorLayer::onPlaytest();
        g_sessionClock = 0.f;
        float startX = m_player1 ? m_player1->getPositionX() : 0.f;
        GameplayAnalyzer::get().beginSession(startX);
    }

    void onStopPlaytest() {
        GameplayAnalyzer::get().endSession();
        LevelEditorLayer::onStopPlaytest();
    }

    void postUpdate(float dt) {
        LevelEditorLayer::postUpdate(dt);
        if (this->m_playbackMode == PlaybackMode::Playing && m_player1 && GameplayAnalyzer::get().isRecording()) {
            g_sessionClock += dt;
            TrajectorySample s;
            s.x = m_player1->getPositionX();
            s.y = m_player1->getPositionY();
            s.vy = static_cast<float>(m_player1->m_yVelocity);
            s.mode = detectPlayerMode(m_player1);
            s.upsideDown = m_player1->m_isUpsideDown;
            s.onGround = m_player1->m_isOnGround;
            s.speedMult = m_player1->m_playerSpeed;
            s.timestamp = g_sessionClock;
            GameplayAnalyzer::get().recordSample(s);
        }
    }
};

class $modify(SmartEditorUIHook, EditorUI) {
    bool init(LevelEditorLayer* editorLayer) {
        if (!EditorUI::init(editorLayer)) return false;

        auto winSize = CCDirector::sharedDirector()->getWinSize();
        auto menu = CCMenu::create();
        menu->setPosition({0.f, 0.f});
        this->addChild(menu, 100);

        auto spr = ButtonSprite::create("SmartGen", 62, true, "bigFont.fnt", "GJ_button_01.png", 24.f, 0.42f);
        auto btn = CCMenuItemSpriteExtra::create(spr, this, menu_selector(SmartEditorUIHook::onOpenSmartGen));
        btn->setPosition({winSize.width - 52.f, winSize.height - 82.f});
        menu->addChild(btn);

        return true;
    }

    void onOpenSmartGen(CCObject*) {
        if (auto editor = LevelEditorLayer::get()) {
            if (auto popup = ArchitectPopup::create(editor)) {
                popup->show();
            }
        }
    }
};
