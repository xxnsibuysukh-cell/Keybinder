#include "KeybindSettingsLayer.hpp"

#include <Geode/ui/Notification.hpp>
#include <Geode/ui/TextInput.hpp>
#include <cocos2d.h>

using namespace geode::prelude;

namespace keybinder {

namespace {
    ButtonSprite* makeSprite(char const* text, int width, char const* texture, float scale) {
        return ButtonSprite::create(text, width, true, "goldFont.fnt", texture, 30.f, scale);
    }
}

KeybindSettingsLayer* KeybindSettingsLayer::create() {
    auto ret = new KeybindSettingsLayer();
    if (ret->init()) {
        ret->autorelease();
        return ret;
    }
    delete ret;
    return nullptr;
}

bool KeybindSettingsLayer::init() {
    if (!Popup::init(420.f, 300.f)) return false;
    this->setTitle("CUSTOMIZE KEYBINDS");

    KeybindManager::get().ensureLoaded();

    m_search = TextInput::create(330.f, "SEARCH BINDINGS...");
    m_search->setScale(.75f);
    m_mainLayer->addChildAtPosition(m_search, Anchor::Top, { 0.f, -38.f });

    m_status = Label::create("Tap an action key to change it", "bigFont.fnt");
    m_status->setScale(.38f);
    m_mainLayer->addChildAtPosition(m_status, Anchor::Top, { 0.f, -72.f });

    auto reset = Button::createWithNode(makeSprite("RESET ALL", 100, "GJ_button_04.png", .52f),
        [this](auto) { this->onReset(); });
    m_mainLayer->addChildAtPosition(reset, Anchor::TopRight, { -48.f, -58.f });

    this->rebuildRows();
    return true;
}

void KeybindSettingsLayer::rebuildRows() {
    if (m_scroll) {
        m_scroll->removeFromParent();
        m_scroll = nullptr;
    }

    m_scroll = cocos2d::CCScrollView::create({ 360.f, 175.f });
    m_scroll->setDirection(cocos2d::CCScrollViewDirection::Vertical);
    m_scroll->setPosition({ -180.f, -118.f });
    m_mainLayer->addChild(m_scroll);

    m_rows = cocos2d::CCMenu::create();
    m_rows->setContentSize({ 360.f, 175.f });
    m_scroll->setContainer(m_rows);

    auto actions = allActions();
    float cy = 145.f;

    for (size_t i = 0; i < actions.size(); ++i) {
        auto const& action = actions[i];

        auto row = cocos2d::CCLayerColor::create({ 82, 54, 138, 255 }, 340.f, 42.f);
        row->setPosition({ 10.f, cy - 21.f });
        m_rows->addChild(row);

        auto name = Label::create(fmt::format("{} {}", action.player == 1 ? "JUMP P1" : "JUMP P2", action.label), "bigFont.fnt");
        name->setScale(.48f);
        name->setAnchorPoint({ 0.f, .5f });
        name->setPosition({ 20.f, cy });
        m_rows->addChild(name);

        std::string keyText = KeybindManager::get().describe(action.id);
        auto keySprite = makeSprite(keyText.c_str(), 82, "GJ_button_04.png", .5f);
        auto keyButton = geode::Button::createWithNode(keySprite, [this, id = action.id](auto) {
            this->beginListening(id);
        });
        keyButton->setPosition({ 310.f, cy });
        m_rows->addChild(keyButton);

        cy -= 48.f;
    }

    float contentHeight = 175.f;
    if (actions.size() * 48.f > contentHeight) contentHeight = actions.size() * 48.f + 20.f;
    m_rows->setContentSize({ 360.f, contentHeight });
    m_scroll->setContentSize({ 360.f, 175.f });
    m_scroll->setViewSize({ 360.f, 175.f });
}

void KeybindSettingsLayer::onSearch(std::string const& text) {
    // Kept as a hook for a future filtered-row implementation.
    (void)text;
}

void KeybindSettingsLayer::setStatus(std::string const& text) {
    if (!m_status) return;
    m_status->setText(text);
    m_status->setLimitLabelWidth(390.f, .38f, .1f);
}

void KeybindSettingsLayer::beginListening(int actionId) {
    m_listeningAction = actionId;
    if (auto const* action = findAction(actionId)) {
        this->setStatus(fmt::format("{}: press any key (Back/Esc cancels)", fullName(*action)));
    }
    m_listener.start([this](KeybindListener::Captured const& captured) {
        this->onKeyCaptured(captured);
    });
}

void KeybindSettingsLayer::stopListening() {
    m_listener.stop();
    m_listeningAction = 0;
}

void KeybindSettingsLayer::onKeyCaptured(KeybindListener::Captured const& captured) {
    if (m_listeningAction == 0) return;
    int actionId = m_listeningAction;

    if (captured.key == KEY_Escape) {
        this->stopListening();
        this->setStatus("Cancelled. Nothing was changed.");
        return;
    }

    auto keybind = KeybindManager::fromPressedKey(captured.key);
    if (!KeybindManager::isBindable(keybind)) {
        if (captured.androidCode != 0 && (captured.key == KEY_None || captured.key == KEY_Unknown)) {
            this->setStatus(fmt::format("Key not supported (Android code {}). Try another key.", captured.androidCode));
        } else {
            this->setStatus("That key cannot be bound. Try another key.");
        }
        return;
    }

    auto conflicts = KeybindManager::get().findConflicts(actionId, keybind);
    if (conflicts.empty()) {
        this->assign(actionId, keybind, false);
        return;
    }

    this->stopListening();
    this->askAboutConflicts(actionId, keybind, std::move(conflicts));
}

void KeybindSettingsLayer::assign(int actionId, geode::Keybind const& keybind, bool takeFromConflicts) {
    KeybindManager::get().setBinding(actionId, keybind, takeFromConflicts);
    this->stopListening();
    this->rebuildRows();
    if (auto const* action = findAction(actionId)) {
        this->setStatus(fmt::format("{} is now {}", fullName(*action), keybind.toString()));
    }
}

void KeybindSettingsLayer::askAboutConflicts(int actionId, geode::Keybind const& keybind,
                                             std::vector<Conflict> conflicts) {
    std::string message = fmt::format("<cy>{}</c> is already used by:\n", keybind.toString());
    for (auto const& conflict : conflicts) message += fmt::format("- {}\n", conflict.name);
    message += "\nMove it to this action?";

    createQuickPopup("Duplicate key", message, "Cancel", "Move key",
        [self = Ref(this), actionId, keybind](FLAlertLayer*, bool moveIt) {
            if (moveIt) self->assign(actionId, keybind, true);
            else self->setStatus("Cancelled. Nothing was changed.");
        });
}

void KeybindSettingsLayer::onReset() {
    this->stopListening();
    createQuickPopup("Reset to Default", "Reset all six KeyBinder controls?", "Cancel", "Reset",
        [self = Ref(this)](FLAlertLayer*, bool reset) {
            if (!reset) return;
            KeybindManager::get().resetToDefaults();
            self->rebuildRows();
            self->setStatus("All keys were reset to the defaults.");
        });
}

void KeybindSettingsLayer::keyBackClicked() {
    if (m_listeningAction != 0) {
        this->stopListening();
        this->setStatus("Cancelled. Nothing was changed.");
        return;
    }
    Popup::keyBackClicked();
}

void KeybindSettingsLayer::onClose(CCObject* sender) {
    m_listener.stop();
    Popup::onClose(sender);
}

}
