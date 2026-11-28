#include <Geode/Geode.hpp>
#include <Geode/loader/SettingV3.hpp>
#include "KeybindSettingsLayer.hpp"
#include "PlatformInput.hpp"

using namespace geode::prelude;

$on_mod(Loaded) {
    keybinder::PlatformInput::install();

    // The "Open KeyBinder" button in KeyBinder's page in the Geode mods list.
    ButtonSettingPressedEventV3(Mod::get(), "open-keybinder").listen([](std::string_view) {
        if (auto* layer = keybinder::KeybindSettingsLayer::create()) {
            layer->show();
        }
        return ListenerResult::Propagate;
    }).leak();
}
