#pragma once

#include "Actions.hpp"
#include <unordered_map>
#include <vector>

namespace keybinder {

    struct Conflict {
        int actionId;
        std::string name;
        bool isKeyBinder; // true = one of KeyBinder's six actions, false = another game action
    };

    // Central place that knows "which key is on which action".
    // - keeps the list in memory
    // - saves it with Geode's saved values (survives restarts)
    // - pushes it into the game's own keybind manager
    class KeybindManager {
    public:
        static KeybindManager& get();

        // Call once the game is ready (main menu). Loads saved keys, or reads the
        // game's current keys if the user never configured anything, and applies.
        void ensureLoaded();

        std::string describe(int actionId); // "Up", "W", ... or "None"

        // Keys that make no sense for gameplay (None, Escape, controller buttons...).
        static bool isBindable(geode::Keybind const& kb);
        // Turns a raw pressed key into the Keybind we store (modifier keys carry their own modifier).
        static geode::Keybind fromPressedKey(cocos2d::enumKeyCodes key);

        std::vector<Conflict> findConflicts(int actionId, geode::Keybind const& kb);
        void setBinding(int actionId, geode::Keybind const& kb, bool takeFromConflicts);
        void clearBinding(int actionId);
        void resetToDefaults();

        // Export: writes keybinder-profile.txt in the mod's save folder AND copies the text to the clipboard.
        geode::Result<> exportProfile();
        // Import: reads the clipboard if it holds a profile, otherwise the file above.
        geode::Result<> importProfile();

    private:
        KeybindManager() = default;

        void commit();       // save + apply
        void applyToGame();  // push all six actions into GJKeybindManager
        std::vector<geode::Keybind> readFromGame(int actionId);
        geode::Result<> applyProfileText(std::string const& text);

        std::unordered_map<int, std::vector<geode::Keybind>> m_binds;
        bool m_loaded = false;
    };
}
