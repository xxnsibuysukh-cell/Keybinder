#include "PlatformInput.hpp"

#include <Geode/Geode.hpp>
#include <Geode/utils/Keyboard.hpp>
#include <Geode/utils/AndroidEvent.hpp> // empty on non-Android
#include <unordered_set>
#include <variant>

using namespace geode::prelude;

namespace keybinder {

namespace {
    std::unordered_set<int> s_held; // keys currently down (enumKeyCodes as int)
    double s_lastTimestamp = 0.0;
    int s_lastAndroidKeycode = 0;
    bool s_installed = false;
}

int PlatformInput::lastAndroidKeycode() {
    return s_lastAndroidKeycode;
}

void PlatformInput::releaseAllHeldKeys() {
    auto* dispatcher = CCDirector::get()->getKeyboardDispatcher();
    if (!dispatcher || s_held.empty()) return;

    auto held = std::move(s_held);
    s_held.clear();
    for (int key : held) {
        dispatcher->dispatchKeyboardMSG(static_cast<enumKeyCodes>(key), false, false, s_lastTimestamp);
    }
    dispatcher->updateModifierKeys(false, false, false, false);
}

void PlatformInput::install() {
    if (s_installed) return;
    s_installed = true;

    // Track which keys are down. We never stop or change the event.
    KeyboardInputEvent().listen([](KeyboardInputData& data) {
        s_lastTimestamp = data.timestamp;
        if (data.key != KEY_None && data.key != KEY_Unknown) {
            if (data.action == KeyboardInputData::Action::Press) {
                s_held.insert(static_cast<int>(data.key));
            }
            else if (data.action == KeyboardInputData::Action::Release) {
                s_held.erase(static_cast<int>(data.key));
            }
        }
        return ListenerResult::Propagate;
    }).leak();

#ifdef GEODE_IS_ANDROID
    // Raw Android key code, for diagnostics.
    AndroidRichInputEvent().listen([](int64_t, int, int, AndroidRichInput data) {
        if (auto* key = std::get_if<AndroidKeyInput>(&data)) {
            if (key->isDown()) s_lastAndroidKeycode = key->keycode();
        }
        return ListenerResult::Propagate;
    }).leak();

    // Keyboard unplugged / Bluetooth keyboard disconnected while a key is held:
    // no "key up" will ever arrive, so release everything ourselves.
    AndroidInputDeviceEvent().listen([](int, AndroidInputDeviceStatus status) {
        if (status == AndroidInputDeviceStatus::Removed) {
            queueInMainThread([] {
                PlatformInput::releaseAllHeldKeys();
            });
        }
        return ListenerResult::Propagate;
    }).leak();
#endif
}

}
