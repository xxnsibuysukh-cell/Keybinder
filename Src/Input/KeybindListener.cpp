#include "KeybindListener.hpp"
#include "PlatformInput.hpp"

using namespace geode::prelude;

namespace keybinder {

KeybindListener::KeybindListener() : m_alive(std::make_shared<bool>(true)) {}

KeybindListener::~KeybindListener() {
    *m_alive = false;
}

void KeybindListener::start(Callback cb) {
    this->stop();
    m_cb = std::move(cb);
    m_active = true;

    m_handle = KeyboardInputEvent().listen([this, alive = m_alive](KeyboardInputData& data) {
        if (!m_active) return ListenerResult::Propagate;
        if (data.action == KeyboardInputData::Action::Release) return ListenerResult::Propagate;

        if (data.action == KeyboardInputData::Action::Press) {
            Captured captured { data.key, PlatformInput::lastAndroidKeycode() };
            // Never tear the listener down from inside itself: hand over to the main loop.
            queueInMainThread([this, alive, captured] {
                if (!*alive || !m_active || !m_cb) return;
                m_cb(captured);
            });
        }
        // Press and Repeat are swallowed while we are listening.
        return ListenerResult::Stop;
    });
}

void KeybindListener::stop() {
    m_active = false;
    m_handle = ListenerHandle();
}

}
