#include <Geode/Geode.hpp>
#include <Geode/modify/MenuLayer.hpp>
#include <Geode/modify/PauseLayer.hpp>
#include <Geode/modify/PlayLayer.hpp>
#include <Geode/modify/PlayerObject.hpp>
#include <Geode/modify/GameManager.hpp>
#include <Geode/modify/GameStatsManager.hpp>
#include <Geode/modify/GJBaseGameLayer.hpp>
#include <Geode/ui/Popup.hpp>
#include <vector>
#include <string>

using namespace geode::prelude;

enum class BotMode { Disabled = 0, Record = 1, Playback = 2 };

struct MacroAction {
    int frame;
    bool down;
    int button;
    bool isPlayer1;
};

struct HackState {
    bool noclip = false;
    bool safeMode = false;
    bool autoSafeMode = true;
    bool fly = false;
    bool jumpHack = false;
    bool unlockIcons = false;
    bool unlockVaults = false;
    bool unlockPaths = false;
    bool cbf = false;
    float speed = 1.0f;
    int fps = 60;
    int tps = 240;

    BotMode botMode = BotMode::Disabled;
    std::string macroName = "Macro_1";
    int nameIndex = 1;
    int currentFrame = 0;
    size_t playbackCursor = 0;
    std::vector<MacroAction> macro;

    bool isCheatActive() const {
        return noclip || fly || jumpHack || cbf || botMode == BotMode::Playback || std::abs(speed - 1.0f) > 0.01f;
    }

    bool shouldBlockProgress() const {
        return safeMode || (autoSafeMode && isCheatActive());
    }
};

static HackState g_hacks;

void applySpeedAndFPS() {
    CCDirector::sharedDirector()->getScheduler()->setTimeScale(g_hacks.speed);
    if (g_hacks.fps > 0) {
        CCDirector::sharedDirector()->setAnimationInterval(1.0 / static_cast<double>(g_hacks.fps));
    }
}

class ZunkkyHackPopup : public geode::Popup {
protected:
    CCLabelBMFont* m_speedLabel = nullptr;
    CCLabelBMFont* m_fpsLabel = nullptr;
    CCLabelBMFont* m_tpsLabel = nullptr;
    CCLabelBMFont* m_botStatusLabel = nullptr;
    CCLabelBMFont* m_macroNameLabel = nullptr;

    void refreshBotLabels() {
        if (m_botStatusLabel) {
            const char* modeStr = "Bot: DISABLED";
            ccColor3B col = ccc3(200, 200, 200);
            if (g_hacks.botMode == BotMode::Record) { modeStr = "Bot: RECORDING"; col = ccc3(255, 90, 90); }
            else if (g_hacks.botMode == BotMode::Playback) { modeStr = "Bot: PLAYBACK"; col = ccc3(90, 255, 120); }
            m_botStatusLabel->setString(modeStr);
            m_botStatusLabel->setColor(col);
        }
        if (m_macroNameLabel) {
            m_macroNameLabel->setString(fmt::format("{} ({} acts)", g_hacks.macroName, g_hacks.macro.size()).c_str());
        }
    }

    void addToggle(CCNode* parent, char const* title, bool* target, CCPoint pos) {
        auto menu = CCMenu::create();
        menu->setPosition(pos);
        auto toggler = CCMenuItemToggler::createWithStandardSprites(this, menu_selector(ZunkkyHackPopup::onToggle), 0.65f);
        toggler->toggle(*target);
        toggler->setUserData(target);
        toggler->setPosition({0.f, 0.f});
        menu->addChild(toggler);
        auto label = CCLabelBMFont::create(title, "bigFont.fnt");
        label->setScale(0.35f);
        label->setAnchorPoint({0.f, 0.5f});
        label->setPosition({16.f, 0.f});
        menu->addChild(label);
        parent->addChild(menu);
    }

    void onToggle(CCObject* sender) {
        auto toggler = static_cast<CCMenuItemToggler*>(sender);
        if (auto* target = static_cast<bool*>(toggler->getUserData())) *target = !toggler->isToggled();
    }

    void onSpeedDown(CCObject*) {
        g_hacks.speed = std::max(0.1f, g_hacks.speed - 0.1f);
        applySpeedAndFPS();
        if (m_speedLabel) m_speedLabel->setString(fmt::format("Speed: {:.1f}x", g_hacks.speed).c_str());
    }

    void onSpeedUp(CCObject*) {
        g_hacks.speed = std::min(5.0f, g_hacks.speed + 0.1f);
        applySpeedAndFPS();
        if (m_speedLabel) m_speedLabel->setString(fmt::format("Speed: {:.1f}x", g_hacks.speed).c_str());
    }

    void onFPSCycle(CCObject*) {
        g_hacks.fps = (g_hacks.fps == 60) ? 120 : (g_hacks.fps == 120 ? 240 : 60);
        applySpeedAndFPS();
        if (m_fpsLabel) m_fpsLabel->setString(fmt::format("FPS: {}", g_hacks.fps).c_str());
    }

    void onTPSCycle(CCObject*) {
        g_hacks.tps = (g_hacks.tps == 240) ? 360 : (g_hacks.tps == 360 ? 480 : 240);
        if (m_tpsLabel) m_tpsLabel->setString(fmt::format("TPS: {}", g_hacks.tps).c_str());
    }

    void onBotRecord(CCObject*) { g_hacks.botMode = BotMode::Record; g_hacks.macro.clear(); g_hacks.currentFrame = 0; g_hacks.playbackCursor = 0; refreshBotLabels(); }
    void onBotPlayback(CCObject*) { g_hacks.botMode = BotMode::Playback; g_hacks.currentFrame = 0; g_hacks.playbackCursor = 0; refreshBotLabels(); }
    void onBotDisable(CCObject*) { g_hacks.botMode = BotMode::Disabled; refreshBotLabels(); }
    void onBotRename(CCObject*) { g_hacks.nameIndex = (g_hacks.nameIndex % 10) + 1; g_hacks.macroName = fmt::format("ZunkkyBot_{}", g_hacks.nameIndex); refreshBotLabels(); }
bool setup() {
        this->setTitle("Zunkky's Hack Menu v1.0");

        addToggle(m_mainLayer, "Noclip", &g_hacks.noclip, {32.f, 222.f});
        addToggle(m_mainLayer, "Safe Mode", &g_hacks.safeMode, {32.f, 197.f});
        addToggle(m_mainLayer, "Auto Safe Mode", &g_hacks.autoSafeMode, {32.f, 172.f});
        addToggle(m_mainLayer, "Fly Hack", &g_hacks.fly, {32.f, 147.f});
        addToggle(m_mainLayer, "Jump Hack", &g_hacks.jumpHack, {32.f, 122.f});
        addToggle(m_mainLayer, "CBF (Mobile)", &g_hacks.cbf, {32.f, 97.f});

        addToggle(m_mainLayer, "Unlock All Icons", &g_hacks.unlockIcons, {220.f, 222.f});
        addToggle(m_mainLayer, "Unlock All Vaults", &g_hacks.unlockVaults, {220.f, 197.f});
        addToggle(m_mainLayer, "Unlock All Paths", &g_hacks.unlockPaths, {220.f, 172.f});

        auto ctrlMenu = CCMenu::create();
        ctrlMenu->setPosition({0.f, 0.f});
        m_mainLayer->addChild(ctrlMenu);

        auto minusBtn = CCMenuItemSpriteExtra::create(CCLabelBMFont::create("[-]", "bigFont.fnt"), this, menu_selector(ZunkkyHackPopup::onSpeedDown));
        minusBtn->setScale(0.42f);
        minusBtn->setPosition({225.f, 145.f});
        ctrlMenu->addChild(minusBtn);

        m_speedLabel = CCLabelBMFont::create(fmt::format("Speed: {:.1f}x", g_hacks.speed).c_str(), "bigFont.fnt");
        m_speedLabel->setScale(0.35f);
        m_speedLabel->setPosition({292.f, 145.f});
        m_mainLayer->addChild(m_speedLabel);

        auto plusBtn = CCMenuItemSpriteExtra::create(CCLabelBMFont::create("[+]", "bigFont.fnt"), this, menu_selector(ZunkkyHackPopup::onSpeedUp));
        plusBtn->setScale(0.42f);
        plusBtn->setPosition({360.f, 145.f});
        ctrlMenu->addChild(plusBtn);

        m_fpsLabel = CCLabelBMFont::create(fmt::format("FPS: {}", g_hacks.fps).c_str(), "bigFont.fnt");
        m_fpsLabel->setScale(0.36f);
        auto fpsBtn = CCMenuItemSpriteExtra::create(m_fpsLabel, this, menu_selector(ZunkkyHackPopup::onFPSCycle));
        fpsBtn->setPosition({252.f, 118.f});
        ctrlMenu->addChild(fpsBtn);

        m_tpsLabel = CCLabelBMFont::create(fmt::format("TPS: {}", g_hacks.tps).c_str(), "bigFont.fnt");
        m_tpsLabel->setScale(0.36f);
        auto tpsBtn = CCMenuItemSpriteExtra::create(m_tpsLabel, this, menu_selector(ZunkkyHackPopup::onTPSCycle));
        tpsBtn->setPosition({338.f, 118.f});
        ctrlMenu->addChild(tpsBtn);

        m_botStatusLabel = CCLabelBMFont::create("", "bigFont.fnt");
        m_botStatusLabel->setScale(0.36f);
        m_botStatusLabel->setPosition({110.f, 68.f});
        m_mainLayer->addChild(m_botStatusLabel);

        m_macroNameLabel = CCLabelBMFont::create("", "goldFont.fnt");
        m_macroNameLabel->setScale(0.40f);
        m_macroNameLabel->setPosition({300.f, 68.f});
        m_mainLayer->addChild(m_macroNameLabel);

        auto recBtn = CCMenuItemSpriteExtra::create(ButtonSprite::create("Record", 55, true, "bigFont.fnt", "GJ_button_06.png", 24.f, 0.45f), this, menu_selector(ZunkkyHackPopup::onBotRecord));
        recBtn->setPosition({72.f, 40.f});
        ctrlMenu->addChild(recBtn);

        auto playBtn = CCMenuItemSpriteExtra::create(ButtonSprite::create("Playback", 65, true, "bigFont.fnt", "GJ_button_01.png", 24.f, 0.45f), this, menu_selector(ZunkkyHackPopup::onBotPlayback));
        playBtn->setPosition({162.f, 40.f});
        ctrlMenu->addChild(playBtn);

        auto disBtn = CCMenuItemSpriteExtra::create(ButtonSprite::create("Disable", 58, true, "bigFont.fnt", "GJ_button_04.png", 24.f, 0.45f), this, menu_selector(ZunkkyHackPopup::onBotDisable));
        disBtn->setPosition({255.f, 40.f});
        ctrlMenu->addChild(disBtn);

        auto renBtn = CCMenuItemSpriteExtra::create(ButtonSprite::create("Rename", 58, true, "bigFont.fnt", "GJ_button_05.png", 24.f, 0.45f), this, menu_selector(ZunkkyHackPopup::onBotRename));
        renBtn->setPosition({345.f, 40.f});
        ctrlMenu->addChild(renBtn);

        refreshBotLabels();
        return true;
    }

public:
    static ZunkkyHackPopup* create() {
        auto ret = new ZunkkyHackPopup();
        if (ret->Popup::init(420.f, 275.f) && ret->setup()) {ret->autorelease(); return ret; }
        delete ret;
        return nullptr;
    }
};

class $modify(ZunkkyMenuLayer, MenuLayer) {
    bool init() {
        if (!MenuLayer::init()) return false;
        auto spr = CCSprite::createWithSpriteFrameName("GJ_optionsBtn_001.png");
        spr->setScale(0.65f);
        auto menu = CCMenu::create();
        menu->setPosition({30.f, 30.f});
        menu->addChild(CCMenuItemSpriteExtra::create(spr, this, menu_selector(ZunkkyMenuLayer::onOpenZunkkyMenu)));
        this->addChild(menu, 100);
        return true;
    }
    void onOpenZunkkyMenu(CCObject*) { ZunkkyHackPopup::create()->show(); }
};

class $modify(ZunkkyPauseLayer, PauseLayer) {
    void customSetup() {
        PauseLayer::customSetup();
        auto spr = CCSprite::createWithSpriteFrameName("GJ_optionsBtn_001.png");
spr->setScale(0.65f);
        auto menu = CCMenu::create();
        menu->setPosition({35.f, 35.f});
        menu->addChild(CCMenuItemSpriteExtra::create(spr, this, menu_selector(ZunkkyPauseLayer::onOpenZunkkyMenu)));
        this->addChild(menu, 100);
    }
    void onOpenZunkkyMenu(CCObject*) { ZunkkyHackPopup::create()->show(); }
};
// =========================================================================
// 5. GAMEPLAY HOOKS (NOCLIP, SAFE MODE, FLY/JUMP, SPEED, UNLOCKERS, MACRO)
// =========================================================================
class $modify(ZunkkyPlayLayer, PlayLayer) {
    struct Fields {
        int m_tick = 0;
        size_t m_replayIdx = 0;
    };

    bool init(GJGameLevel* level, bool useReplay, bool dontCreateObjects) {
        if (!PlayLayer::init(level, useReplay, dontCreateObjects)) return false;
        m_fields->m_tick = 0;
        m_fields->m_replayIdx = 0;
        if (g_macroMode == 1) {
            g_macroActions.clear();
        }
        return true;
    }

    void resetLevel() {
        PlayLayer::resetLevel();
        m_fields->m_tick = 0;
        m_fields->m_replayIdx = 0;
        if (g_macroMode == 1) {
            g_macroActions.clear();
        }
    }

    void destroyPlayer(PlayerObject* player, GameObject* obj) {
        if (g_noclip && obj != m_anticheatSpike) {
            return;
        }
        PlayLayer::destroyPlayer(player, obj);
    }

    void levelComplete() {
        if (g_safeMode || (g_autoSafeMode && (g_noclip || g_flyHack || g_jumpHack || g_speed != 1.0f || g_macroMode == 2))) {
            this->resetLevel();
            return;
        }
        PlayLayer::levelComplete();
    }

    void showNewBest(bool newReward, int orbs, int diamonds, bool demonKey, bool noRetry, bool noTitle) {
        if (g_safeMode || (g_autoSafeMode && (g_noclip || g_flyHack || g_jumpHack || g_speed != 1.0f || g_macroMode == 2))) {
            return;
        }
        PlayLayer::showNewBest(newReward, orbs, diamonds, demonKey, noRetry, noTitle);
    }

    void postUpdate(float dt) {
        if (g_speed > 0.0f && g_speed != 1.0f) {
            CCDirector::sharedDirector()->getScheduler()->setTimeScale(g_speed);
        } else {
            CCDirector::sharedDirector()->getScheduler()->setTimeScale(1.0f);
        }

        if (g_macroMode == 2 && m_player1) {
            while (m_fields->m_replayIdx < g_macroActions.size() &&
                   g_macroActions[m_fields->m_replayIdx].tick <= m_fields->m_tick) {
                auto const& act = g_macroActions[m_fields->m_replayIdx];
                PlayerObject* target = act.player2 && m_player2 ? m_player2 : m_player1;
                if (act.down) {
                    target->pushButton(static_cast<PlayerButton>(act.button));
                } else {
                    target->releaseButton(static_cast<PlayerButton>(act.button));
                }
                m_fields->m_replayIdx++;
            }
        }
        m_fields->m_tick++;
        PlayLayer::postUpdate(dt);
    }

    void onQuit() {
        CCDirector::sharedDirector()->getScheduler()->setTimeScale(1.0f);
        PlayLayer::onQuit();
    }
};

class $modify(ZunkkyPlayerObject, PlayerObject) {
    void update(float dt) {
        if (g_flyHack && m_isHolding) {
            this->setYVelocity(6.5, 0);
        }
        PlayerObject::update(dt);
    }

    void pushButton(PlayerButton btn) {
        if (g_jumpHack) {
            m_isOnGround = true;
        }
        if (g_macroMode == 1) {
            if (auto* pl = PlayLayer::get()) {
                auto* zpl = static_cast<ZunkkyPlayLayer*>(pl);
                g_macroActions.push_back({zpl->m_fields->m_tick, static_cast<int>(btn), true, m_isSecondPlayer});
            }
        }
        PlayerObject::pushButton(btn);
    }

    void releaseButton(PlayerButton btn) {
        if (g_macroMode == 1) {
            if (auto* pl = PlayLayer::get()) {
                auto* zpl = static_cast<ZunkkyPlayLayer*>(pl);
                g_macroActions.push_back({zpl->m_fields->m_tick, static_cast<int>(btn), false, m_isSecondPlayer});
            }
        }
        PlayerObject::releaseButton(btn);
    }
};

class $modify(ZunkkyGameManager, GameManager) {
    bool isIconUnlocked(int id, IconType type) {
        if (g_unlockAllIcons) return true;
        return GameManager::isIconUnlocked(id, type);
    }

    bool isColorUnlocked(int id, UnlockType type) {
        if (g_unlockAllIcons) return true;
        return GameManager::isColorUnlocked(id, type);
    }
};

class $modify(ZunkkyGameStatsManager, GameStatsManager) {
    bool isItemUnlocked(UnlockType type, int id) {
        if (g_unlockAllIcons || g_unlockAllVaults || g_unlockAllPaths) return true;
        return GameStatsManager::isItemUnlocked(type, id);
    }
};
