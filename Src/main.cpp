#include <Geode/Geode.hpp>
#include <Geode/loader/SettingV3.hpp>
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

    // Open the full binding interface immediately from the Geode mod settings button.
    ButtonSettingPressedEventV3(Mod::get(), "open-keybinder").listen([](std::string_view) {
        openKeybindSettings();
        return ListenerResult::Propagate;
    }).leak();
}
