#pragma once

#include <Geode/Geode.hpp>
#include <Geode/utils/Keyboard.hpp>
#include <functional>
#include <memory>

namespace keybinder {

    // "Press any key..." helper.
    // While active it swallows keyboard presses (so the game / menus don't react)
    // and reports the first key of each press to the callback on the main thread.
    class KeybindListener {
    public:
        struct Captured {
            cocos2d::enumKeyCodes key;  // KEY_None if the key can't be translated
            int androidCode;            // raw Android keycode (0 on Windows)
        };
        using Callback = std::function<void(Captured const&)>;

        KeybindListener();
        ~KeybindListener();

        void start(Callback cb);
        void stop();
        bool active() const { return m_active; }

    private:
        std::shared_ptr<bool> m_alive;
        Callback m_cb;
        bool m_active = false;
        geode::ListenerHandle m_handle; // keep last: destroyed first
    };
}
