#include "KeybindSettingsLayer.hpp"

#include <Geode/ui/Notification.hpp>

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
    if (!Popup::init(430.f, 300.f)) return false;
    this->setTitle("KeyBinder");

    KeybindManager::get().ensureLoaded();

    // Two columns: PLAYER 1 on the left, PLAYER 2 on the right.
    for (int player = 1; player <= 2; ++player) {
        float cx = player == 1 ? -105.f : 105.f;
        auto header = Label::create(player == 1 ? "PLAYER 1" : "PLAYER 2", "goldFont.fnt");
        header->setScale(.6f);
        m_mainLayer->addChildAtPosition(header, Anchor::Center, { cx, 98.f });
    }

    auto const& actions = allActions();
    for (size_t i = 0; i < actions.size(); ++i) {
        auto const& a = actions[i];
        float cx = a.player == 1 ? -105.f : 105.f;
        float cy = 62.f - static_cast<float>(i % 3) * 35.f;

        auto name = Label::create(a.label, "bigFont.fnt");
        name->setScale(.5f);
        m_mainLayer->addChildAtPosition(name, Anchor::Center, { cx - 92.f, cy }, { 0.f, .5f });

        auto text = KeybindManager::get().describe(a.id);
        auto sprite = makeSprite(text.c_str(), 90, "GJ_button_04.png", .55f);
        m_keySprites[i] = sprite;
        int actionId = a.id;
        auto button = Button::createWithNode(sprite, [this, actionId](auto) {
            this->beginListening(actionId);
        });
        m_mainLayer->addChildAtPosition(button, Anchor::Center, { cx + 40.f, cy });
    }

    m_status = Label::create("Pick an action, then press a key on your keyboard.", "bigFont.fnt");
    m_status->setScale(.4f);
    m_mainLayer->addChildAtPosition(m_status, Anchor::Center, { 0.f, -42.f });
    this->setStatus("Pick an action, then press a key on your keyboard.");

    // Row 1: Cancel / Clear Binding / Reset to Default
    auto cancel = Button::createWithNode(makeSprite("Cancel", 120, "GJ_button_04.png", .6f), [this](auto) { this->onCancel(); });
    auto clear = Button::createWithNode(makeSprite("Clear Binding", 120, "GJ_button_01.png", .5f), [this](auto) { this->onClear(); });
    auto reset = Button::createWithNode(makeSprite("Reset to Default", 120, "GJ_button_01.png", .45f), [this](auto) { this->onReset(); });
    m_mainLayer->addChildAtPosition(cancel, Anchor::Center, { -130.f, -78.f });
    m_mainLayer->addChildAtPosition(clear, Anchor::Center, { 0.f, -78.f });
    m_mainLayer->addChildAtPosition(reset, Anchor::Center, { 130.f, -78.f });

    // Row 2: Export / Import
    auto exportBtn = Button::createWithNode(makeSprite("Export", 120, "GJ_button_01.png", .6f), [this](auto) { this->onExport(); });
    auto importBtn = Button::createWithNode(makeSprite("Import", 120, "GJ_button_01.png", .6f), [this](auto) { this->onImport(); });
    m_mainLayer->addChildAtPosition(exportBtn, Anchor::Center, { -65.f, -115.f });
    m_mainLayer->addChildAtPosition(importBtn, Anchor::Center, { 65.f, -115.f });

    return true;
}

void KeybindSettingsLayer::setStatus(std::string const& text) {
    m_status->setText(text);
    m_status->setLimitLabelWidth(400.f, .4f, .1f);
}

void KeybindSettingsLayer::refreshButtons() {
    auto const& actions = allActions();
    for (size_t i = 0; i < actions.size(); ++i) {
        std::string text = m_listeningAction == actions[i].id
            ? std::string("...")
            : KeybindManager::get().describe(actions[i].id);
        m_keySprites[i]->setString(text.c_str());
    }
}

void KeybindSettingsLayer::beginListening(int actionId) {
    m_listeningAction = actionId;
    this->refreshButtons();
    if (auto const* a = findAction(actionId)) {
        this->setStatus(fmt::format("{}: Press any key...  (Esc / Back = cancel)", fullName(*a)));
    }
    m_listener.start([this](KeybindListener::Captured const& c) {
        this->onKeyCaptured(c);
    });
}

void KeybindSettingsLayer::stopListening() {
    m_listener.stop();
    m_listeningAction = 0;
    this->refreshButtons();
}

void KeybindSettingsLayer::onKeyCaptured(KeybindListener::Captured const& captured) {
    if (m_listeningAction == 0) return;
    int actionId = m_listeningAction;

    if (captured.key == KEY_Escape) {
        this->stopListening();
        this->setStatus("Cancelled. Nothing was changed.");
        return;
    }

    auto kb = KeybindManager::fromPressedKey(captured.key);
    if (!KeybindManager::isBindable(kb)) {
        // Stay in listening mode so the user can simply try another key.
        if (captured.androidCode != 0 && (captured.key == KEY_None || captured.key == KEY_Unknown)) {
            this->setStatus(fmt::format("That key isn't supported (Android code {}). Try another key.", captured.androidCode));
        }
        else {
            this->setStatus("That key can't be used here. Try another key.");
        }
        return;
    }

    auto conflicts = KeybindManager::get().findConflicts(actionId, kb);
    if (conflicts.empty()) {
        this->assign(actionId, kb, false);
        return;
    }

    // Duplicate key warning
    this->stopListening();
    this->askAboutConflicts(actionId, kb, std::move(conflicts));
}

void KeybindSettingsLayer::assign(int actionId, Keybind const& kb, bool takeFromConflicts) {
    KeybindManager::get().setBinding(actionId, kb, takeFromConflicts);
    this->stopListening();
    if (auto const* a = findAction(actionId)) {
        this->setStatus(fmt::format("{} is now {}", fullName(*a), kb.toString()));
    }
}

void KeybindSettingsLayer::askAboutConflicts(int actionId, Keybind const& kb, std::vector<Conflict> conflicts) {
    std::string msg = fmt::format("<cy>{}</c> is already used by:\n", kb.toString());
    for (auto const& c : conflicts) {
        msg += fmt::format("- {}\n", c.name);
    }
    msg += "\nMove it to this action? The other action(s) will lose this key.";

    createQuickPopup(
        "Duplicate key", msg, "Cancel", "Move key",
        [self = Ref(this), actionId, kb](FLAlertLayer*, bool moveIt) {
            if (moveIt) {
                self->assign(actionId, kb, true);
            }
            else {
                self->setStatus("Cancelled. Nothing was changed.");
            }
        }
    );
}

void KeybindSettingsLayer::onCancel() {
    if (m_listeningAction != 0) {
        this->stopListening();
        this->setStatus("Cancelled. Nothing was changed.");
    }
    else {
        this->onClose(nullptr);
    }
}

void KeybindSettingsLayer::onClear() {
    if (m_listeningAction == 0) {
        this->setStatus("Pick an action first, then press Clear Binding.");
        return;
    }
    int actionId = m_listeningAction;
    KeybindManager::get().clearBinding(actionId);
    this->stopListening();
    if (auto const* a = findAction(actionId)) {
        this->setStatus(fmt::format("{} has no key now", fullName(*a)));
    }
}

void KeybindSettingsLayer::onReset() {
    this->stopListening();
    createQuickPopup(
        "Reset to Default",
        "Reset all six keys to the defaults?\n"
        "<cy>Player 1:</c> Up / Left / Right\n"
        "<cy>Player 2:</c> W / A / D",
        "Cancel", "Reset",
        [self = Ref(this)](FLAlertLayer*, bool reset) {
            if (!reset) return;
            KeybindManager::get().resetToDefaults();
            self->refreshButtons();
            self->setStatus("All keys were reset to the defaults.");
        }
    );
}

void KeybindSettingsLayer::onExport() {
    this->stopListening();
    auto res = KeybindManager::get().exportProfile();
    if (res) {
        Notification::create("Profile copied to the clipboard and saved", NotificationIcon::Success)->show();
        this->setStatus("Exported: copied to the clipboard + saved as keybinder-profile.txt");
    }
    else {
        Notification::create(res.unwrapErr(), NotificationIcon::Warning)->show();
    }
}

void KeybindSettingsLayer::onImport() {
    this->stopListening();
    auto res = KeybindManager::get().importProfile();
    if (res) {
        this->refreshButtons();
        Notification::create("Profile imported", NotificationIcon::Success)->show();
        this->setStatus("Imported the profile.");
    }
    else {
        Notification::create(res.unwrapErr(), NotificationIcon::Error)->show();
    }
}

void KeybindSettingsLayer::keyBackClicked() {
    // Android Back button (or Esc on a keyboard that reaches here):
    // first press cancels listening, second press closes the screen.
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
