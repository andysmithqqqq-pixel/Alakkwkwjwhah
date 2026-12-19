#include <Geode/Geode.hpp>
#include <Geode/modify/MenuLayer.hpp>
#include <Geode/modify/OptionsLayer.hpp>
#include <Geode/modify/LevelCell.hpp>
#include <Geode/modify/LevelInfoLayer.hpp>
#include <Geode/modify/EditLevelLayer.hpp>
#include <Geode/modify/LevelBrowserLayer.hpp>

using namespace geode::prelude;

static bool levelsLocked() {
    return Mod::get()->getSavedValue<bool>("lock-levels", false);
}

static bool editorLocked() {
    return Mod::get()->getSavedValue<bool>("lock-editor", false);
}

static char const* LEVELS_TITLE = "You Are Banned";
static char const* LEVELS_BODY =
    "Your account has been <cr>banned</c> from playing levels.\n"
    "You can no longer open or play any level.\n"
    "If you think this is a mistake, contact support.";

static char const* EDITOR_TITLE = "Banned";
static char const* EDITOR_BODY =
    "Your account has been <cr>banned</c> from the level editor.\n"
    "You can no longer copy, edit or create levels.\n"
    "If you think this is a mistake, contact support.";

static void showLevelsAlert() {
    FLAlertLayer::create(LEVELS_TITLE, LEVELS_BODY, "OK")->show();
}

static void showEditorAlert() {
    FLAlertLayer::create(EDITOR_TITLE, EDITOR_BODY, "OK")->show();
}

class ExitHandler : public CCNode, public FLAlertLayerProtocol {
protected:
    CCLayer* m_layer = nullptr;

    void FLAlert_Clicked(FLAlertLayer*, bool) override {
        if (m_layer) m_layer->keyBackClicked();
    }

public:
    static ExitHandler* create(CCLayer* layer) {
        auto ret = new ExitHandler();
        if (ret->init()) {
            ret->m_layer = layer;
            ret->autorelease();
            return ret;
        }
        delete ret;
        return nullptr;
    }
};

static void blockLayer(CCLayer* layer, char const* title, char const* body) {
    if (auto children = layer->getChildren()) {
        for (auto child : CCArrayExt<CCNode*>(children)) {
            child->setVisible(false);
        }
    }
    auto handler = ExitHandler::create(layer);
    layer->addChild(handler);
    FLAlertLayer::create(handler, title, body, "OK", nullptr)->show();
}

class ToggleHandler : public CCNode {
protected:
    std::string m_key;

public:
    static ToggleHandler* create(std::string const& key) {
        auto ret = new ToggleHandler();
        if (ret->init()) {
            ret->m_key = key;
            ret->autorelease();
            return ret;
        }
        delete ret;
        return nullptr;
    }

    void onToggle(CCObject* sender) {
        auto toggler = static_cast<CCMenuItemToggler*>(sender);
        Mod::get()->setSavedValue<bool>(m_key, !toggler->isToggled());
    }
};

static void openLocksMenu() {
    auto alert = FLAlertLayer::create(
        nullptr, "Locks", "", "OK", nullptr, 320.f, false, 190.f, 1.f
    );

    auto addRow = [&](char const* text, char const* key, float y) {
        auto handler = ToggleHandler::create(key);
        alert->m_mainLayer->addChild(handler);

        auto toggler = CCMenuItemToggler::createWithStandardSprites(
            handler, menu_selector(ToggleHandler::onToggle), 0.8f
        );
        toggler->toggle(Mod::get()->getSavedValue<bool>(key, false));
        toggler->setPosition({-125.f, y});
        alert->m_buttonMenu->addChild(toggler);

        auto label = CCLabelBMFont::create(text, "bigFont.fnt");
        label->setScale(0.55f);
        label->setAnchorPoint({0.f, 0.5f});
        label->setPosition({-95.f, y});
        alert->m_buttonMenu->addChild(label);
    };

    addRow("Lock Levels", "lock-levels", 22.f);
    addRow("Lock Editor", "lock-editor", -18.f);

    alert->show();
}

class $modify(LocksOptionsLayer, OptionsLayer) {
    void customSetup() {
        OptionsLayer::customSetup();

        auto winSize = CCDirector::get()->getWinSize();

        auto menu = CCMenu::create();
        menu->setPosition({0.f, 0.f});

        // invisible but tappable button
        auto spr = CCSprite::createWithSpriteFrameName("GJ_button_01.png");
        spr->setOpacity(0);
        auto btn = CCMenuItemSpriteExtra::create(
            spr,
            this,
            menu_selector(LocksOptionsLayer::onLocks)
        );
        btn->setPosition({winSize.width - 60.f, 28.f});
        menu->addChild(btn);

        m_mainLayer->addChild(menu, 100);
        handleTouchPriority(this);
    }

    void onLocks(CCObject*) {
        openLocksMenu();
    }
};

class $modify(LocksMenuLayer, MenuLayer) {
    void onPlay(CCObject* sender) {
        if (levelsLocked()) {
            showLevelsAlert();
            return;
        }
        MenuLayer::onPlay(sender);
    }
};

class $modify(LocksLevelCell, LevelCell) {
    void onClick(CCObject* sender) {
        if (m_level) {
            if (m_level->m_levelType == GJLevelType::Editor) {
                if (editorLocked()) {
                    showEditorAlert();
                    return;
                }
            } else if (levelsLocked()) {
                showLevelsAlert();
                return;
            }
        }
        LevelCell::onClick(sender);
    }
};

class $modify(LocksLevelInfoLayer, LevelInfoLayer) {
    bool init(GJGameLevel* level, bool challenge) {
        if (!LevelInfoLayer::init(level, challenge)) return false;

        if (levelsLocked()) {
            blockLayer(this, LEVELS_TITLE, LEVELS_BODY);
        }
        return true;
    }

    void onClone(CCObject* sender) {
        if (editorLocked()) {
            showEditorAlert();
            return;
        }
        LevelInfoLayer::onClone(sender);
    }
};

class $modify(LocksEditLevelLayer, EditLevelLayer) {
    bool init(GJGameLevel* level) {
        if (!EditLevelLayer::init(level)) return false;

        if (editorLocked()) {
            blockLayer(this, EDITOR_TITLE, EDITOR_BODY);
        }
        return true;
    }

    void onPlay(CCObject* sender) {
        if (levelsLocked()) {
            showLevelsAlert();
            return;
        }
        EditLevelLayer::onPlay(sender);
    }
};

class $modify(LocksLevelBrowserLayer, LevelBrowserLayer) {
    void onNew(CCObject* sender) {
        if (editorLocked()) {
            showEditorAlert();
            return;
        }
        LevelBrowserLayer::onNew(sender);
    }
};
