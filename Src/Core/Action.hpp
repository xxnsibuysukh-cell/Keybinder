#pragma once

#include <Geode/Geode.hpp>
#include <Geode/utils/Keyboard.hpp>
#include <array>
#include <string>

// The six gameplay actions KeyBinder controls.
//
// These are GD's OWN action ids (GJActionID in Geode's bindings), so the game's
// built-in keybind system does the actual gameplay work. KeyBinder only decides
// which key is attached to which action.
//
// Adding "multiple keys per action" later only needs UI work: KeybindManager
// already stores a list of keys per action.

namespace keybinder {

    struct ActionInfo {
        int id;                     // GD action id
        char const* saveKey;        // key in saved settings + export file
        char const* label;          // short label shown in the UI
        int player;                 // 1 or 2
        geode::Keybind defaultBind; // KeyBinder's default key
    };

    inline std::array<ActionInfo, 6> const& allActions() {
        using geode::Keybind;
        using geode::KeyboardModifier;
        static std::array<ActionInfo, 6> const s_actions = {{
            { static_cast<int>(GJActionID::Player1Jump),  "p1-jump",  "Jump",  1, Keybind(cocos2d::KEY_Up,    KeyboardModifier::None) },
            { static_cast<int>(GJActionID::Player1Left),  "p1-left",  "Left",  1, Keybind(cocos2d::KEY_Left,  KeyboardModifier::None) },
            { static_cast<int>(GJActionID::Player1Right), "p1-right", "Right", 1, Keybind(cocos2d::KEY_Right, KeyboardModifier::None) },
            { static_cast<int>(GJActionID::Player2Jump),  "p2-jump",  "Jump",  2, Keybind(cocos2d::KEY_W,     KeyboardModifier::None) },
            { static_cast<int>(GJActionID::Player2Left),  "p2-left",  "Left",  2, Keybind(cocos2d::KEY_A,     KeyboardModifier::None) },
            { static_cast<int>(GJActionID::Player2Right), "p2-right", "Right", 2, Keybind(cocos2d::KEY_D,     KeyboardModifier::None) },
        }};
        return s_actions;
    }

    inline ActionInfo const* findAction(int id) {
        for (auto const& a : allActions()) {
            if (a.id == id) return &a;
        }
        return nullptr;
    }

    inline ActionInfo const* findActionBySaveKey(std::string const& key) {
        for (auto const& a : allActions()) {
            if (key == a.saveKey) return &a;
        }
        return nullptr;
    }

    inline std::string fullName(ActionInfo const& a) {
        return fmt::format("Player {} {}", a.player, a.label);
    }
}
