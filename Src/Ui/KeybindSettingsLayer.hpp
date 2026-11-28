#pragma once

#include <Geode/Geode.hpp>
#include <Geode/ui/Popup.hpp>
#include <array>

#include "KeybindListener.hpp"
#include "KeybindManager.hpp"

namespace keybinder {

    class KeybindSettingsLayer : public geode::Popup {
    protected:
        geode::Label* m_status = nullptr;
        geode::TextInput* m_search = nullptr;
        cocos2d::CCScrollView* m_scroll = nullptr;
        cocos2d::CCMenu* m_rows = nullptr;
        cocos2d::CCArray* m_rowNodes = nullptr;
        std::array<geode::Button*, 6> m_keyButtons {};
        std::array<geode::Label*, 6> m_keyLabels {};
        int m_listeningAction = 0;
        KeybindListener m_listener;

        bool init() override;
        void keyBackClicked() override;

        void rebuildRows();
        void setStatus(std::string const& text);
        void beginListening(int actionId);
        void stopListening();
        void onKeyCaptured(KeybindListener::Captured const& captured);
        void assign(int actionId, geode::Keybind const& kb, bool takeFromConflicts);
        void askAboutConflicts(int actionId, geode::Keybind const& kb, std::vector<Conflict> conflicts);
        void onReset();
        void onSearch(std::string const& text);

    public:
        static KeybindSettingsLayer* create();
        void onClose(cocos2d::CCObject*) override;
    };
}
