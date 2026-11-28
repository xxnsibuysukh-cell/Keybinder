#pragma once

#include <Geode/Geode.hpp>
#include <Geode/ui/Popup.hpp>
#include "KeybindListener.hpp"
#include "KeybindManager.hpp"
#include <array>

namespace keybinder {

    // The KeyBinder screen: pick an action, press a key, done.
    class KeybindSettingsLayer : public geode::Popup {
    protected:
        std::array<ButtonSprite*, 6> m_keySprites {};
        geode::Label* m_status = nullptr;
        int m_listeningAction = 0; // 0 = not listening
        KeybindListener m_listener;

        bool init();
        void keyBackClicked() override;

        void refreshButtons();
        void setStatus(std::string const& text);
        void beginListening(int actionId);
        void stopListening();
        void onKeyCaptured(KeybindListener::Captured const& captured);
        void assign(int actionId, geode::Keybind const& kb, bool takeFromConflicts);
        void askAboutConflicts(int actionId, geode::Keybind const& kb, std::vector<Conflict> conflicts);
        void onCancel();
        void onClear();
        void onReset();
        void onExport();
        void onImport();

    public:
        void onClose(cocos2d::CCObject*) override;
        static KeybindSettingsLayer* create();
    };
}
