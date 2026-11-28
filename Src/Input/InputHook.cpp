#include <Geode/Geode.hpp>
#include <Geode/modify/MenuLayer.hpp>
#include "KeybindManager.hpp"

using namespace geode::prelude;

// "InputHook": the only place KeyBinder touches the game directly.
// The game is fully loaded when the main menu appears, so this is where saved
// keys are loaded and pushed into the game's own keybind system. Gameplay input
// itself is handled by the game (UILayer::handleAction) - no per-frame hooks.
class $modify(KeyBinderMenuLayer, MenuLayer) {
    bool init() {
        if (!MenuLayer::init()) return false;
        keybinder::KeybindManager::get().ensureLoaded();
        return true;
    }
};
