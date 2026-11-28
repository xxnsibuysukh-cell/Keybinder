#include <Geode/Geode.hpp>
#include <Geode/loader/SettingV3.hpp>
#include <Geode/modify/PauseLayer.hpp>
#include "KeybindSettingsLayer.hpp"
#include "PlatformInput.hpp"

using namespace geode::prelude;

namespace {
    void openKeybindSettings() {
        if (auto* layer = keybinder::KeybindSettingsLayer::create()) {
            layer->show();
        }
    }
}

$on_mod(Loaded) {
    keybinder::PlatformInput::install();

    // Keep the Geode mod-settings entry as a fallback.
    ButtonSettingPressedEventV3(Mod::get(), "open-keybinder").listen([](std::string_view) {
        openKeybindSettings();
        return ListenerResult::Propagate;
    }).leak();
}

// Add an in-game shortcut to the pause menu so bindings can be edited between
// attempts without leaving the level.
class $modify(KeyBinderPauseLayer, PauseLayer) {
    void customSetup() {
        PauseLayer::customSetup();

        auto sprite = ButtonSprite::create("KEYS", 80, true, "goldFont.fnt", "GJ_button_04.png", 30.f, .6f);
        auto button = geode::Button::createWithNode(sprite, [](auto) {
            openKeybindSettings();
        });

        auto menu = CCMenu::create();
        menu->setPosition(CCPointZero);
        menu->addChild(button);
        button->setPosition({ CCDirector::get()->getWinSize().width - 55.f,
                              CCDirector::get()->getWinSize().height - 65.f });
        this->addChild(menu, 100);
    }
};
