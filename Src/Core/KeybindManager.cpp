#include "KeybindManager.hpp"

#include <Geode/binding/GJKeybindManager.hpp>
#include <Geode/utils/file.hpp>
#include <Geode/utils/general.hpp>
#include <sstream>

using namespace geode::prelude;

namespace keybinder {

namespace {
    constexpr auto kProfileFile = "keybinder-profile.txt";
    constexpr auto kProfileHeader = "# KeyBinder profile v1";

    std::string trim(std::string s) {
        auto const* ws = " \t\r\n";
        auto start = s.find_first_not_of(ws);
        if (start == std::string::npos) return {};
        auto end = s.find_last_not_of(ws);
        return s.substr(start, end - start + 1);
    }

    std::vector<Keybind> parseNames(std::vector<std::string> const& names) {
        std::vector<Keybind> out;
        for (auto const& n : names) {
            auto parsed = Keybind::fromString(n);
            if (!parsed) {
                log::warn("KeyBinder: ignoring unknown key '{}'", n);
                continue;
            }
            auto kb = parsed.unwrap();
            if (!KeybindManager::isBindable(kb)) {
                log::warn("KeyBinder: ignoring unsupported key '{}'", n);
                continue;
            }
            out.push_back(kb);
        }
        return out;
    }
}

KeybindManager& KeybindManager::get() {
    static KeybindManager s_instance;
    return s_instance;
}

bool KeybindManager::isBindable(Keybind const& kb) {
    auto k = kb.key;
    if (k == KEY_None || k == KEY_Unknown || k == KEY_Escape) return false;
    // controller buttons belong to a future "controller support" feature
    if ((k >= CONTROLLER_A && k <= CONTROLLER2_RTHUMBSTICK_RIGHT) || (k >= CONTROLLER_L3 && k <= CONTROLLER2_R3)) {
        return false;
    }
    return kb.toVanillaChord().has_value();
}

Keybind KeybindManager::fromPressedKey(enumKeyCodes key) {
    // Same convention as Keybind::fromString: a bare Shift/Ctrl/Alt key carries its own modifier flag.
    switch (key) {
        case KEY_LeftShift:
        case KEY_RightShift:
            return Keybind(key, KeyboardModifier::Shift);
        case KEY_LeftControl:
        case KEY_RightControl:
            return Keybind(key, KeyboardModifier::Control);
        case KEY_LeftMenu:
        case KEY_RightMenu:
            return Keybind(key, KeyboardModifier::Alt);
        default:
            return Keybind(key, KeyboardModifier::None);
    }
}

std::vector<Keybind> KeybindManager::readFromGame(int actionId) {
    std::vector<Keybind> out;
    auto* mgr = GJKeybindManager::sharedState();
    if (!mgr) return out;
    for (int chord : mgr->chordsForAction(actionId)) {
        if (GJKeybindManager::isControllerChord(chord)) continue;
        auto kb = Keybind::fromVanillaChord(chord);
        if (kb.key != KEY_None && kb.key != KEY_Unknown) out.push_back(kb);
    }
    return out;
}

void KeybindManager::ensureLoaded() {
    if (m_loaded) return;
    m_loaded = true;

    auto* mod = Mod::get();
    bool configured = false;
    for (auto const& a : allActions()) {
        if (mod->hasSavedValue(a.saveKey)) {
            configured = true;
            m_binds[a.id] = parseNames(mod->getSavedValue<std::vector<std::string>>(a.saveKey));
        }
        else {
            m_binds[a.id] = this->readFromGame(a.id);
        }
    }
    // Never touch the game's keys until the user has actually configured something.
    if (configured) this->applyToGame();
}

std::string KeybindManager::describe(int actionId) {
    this->ensureLoaded();
    auto it = m_binds.find(actionId);
    if (it == m_binds.end() || it->second.empty()) return "None";
    return it->second.front().toString();
}

std::vector<Conflict> KeybindManager::findConflicts(int actionId, Keybind const& kb) {
    this->ensureLoaded();
    std::vector<Conflict> out;

    for (auto const& a : allActions()) {
        if (a.id == actionId) continue;
        for (auto const& other : m_binds[a.id]) {
            if (other == kb) {
                out.push_back({ a.id, fullName(a), true });
                break;
            }
        }
    }

    auto chord = kb.toVanillaChord();
    auto* mgr = GJKeybindManager::sharedState();
    if (!chord || !mgr) return out;

    int group = actionId / 10000; // same rule as GJKeybindManager::groupForAction
    for (int other : mgr->actionsForChord(*chord)) {
        if (findAction(other) || GJKeybindManager::isMovementAction(other)) continue;
        if (!GJKeybindManager::groupsConflict(group, other / 10000)) continue;
        char const* name = GJKeybindManager::actionToString(other);
        out.push_back({ other, name ? name : "Another game action", false });
    }
    return out;
}

void KeybindManager::setBinding(int actionId, Keybind const& kb, bool takeFromConflicts) {
    this->ensureLoaded();
    if (takeFromConflicts) {
        auto* mgr = GJKeybindManager::sharedState();
        for (auto const& c : this->findConflicts(actionId, kb)) {
            if (c.isKeyBinder) {
                std::erase(m_binds[c.actionId], kb);
            }
            else if (mgr) {
                if (auto chord = kb.toVanillaChord()) mgr->unbindChord(*chord, c.actionId);
            }
        }
    }
    m_binds[actionId] = { kb };
    this->commit();
}

void KeybindManager::clearBinding(int actionId) {
    this->ensureLoaded();
    m_binds[actionId].clear();
    this->commit();
}

void KeybindManager::resetToDefaults() {
    this->ensureLoaded();
    for (auto const& a : allActions()) {
        m_binds[a.id] = { a.defaultBind };
    }
    this->commit();
}

void KeybindManager::commit() {
    auto* mod = Mod::get();
    for (auto const& a : allActions()) {
        std::vector<std::string> names;
        for (auto const& kb : m_binds[a.id]) names.push_back(kb.toString());
        mod->setSavedValue<std::vector<std::string>>(a.saveKey, names);
    }
    this->applyToGame();
}

void KeybindManager::applyToGame() {
    auto* mgr = GJKeybindManager::sharedState();
    if (!mgr) return;

    // Pass 1: drop the old keyboard keys of our six actions (controller buttons stay).
    // Doing this for all six first makes swapping two keys safe.
    for (auto const& a : allActions()) {
        for (int chord : mgr->chordsForAction(a.id)) {
            if (!GJKeybindManager::isControllerChord(chord)) {
                mgr->unbindChord(chord, a.id);
            }
        }
    }
    // Pass 2: attach ours.
    for (auto const& a : allActions()) {
        for (auto const& kb : m_binds[a.id]) {
            if (auto chord = kb.toVanillaChord()) mgr->bindChord(*chord, a.id);
        }
    }
}

Result<> KeybindManager::exportProfile() {
    this->ensureLoaded();
    std::string text = std::string(kProfileHeader) + "\n";
    for (auto const& a : allActions()) {
        text += a.saveKey;
        text += "=";
        bool first = true;
        for (auto const& kb : m_binds[a.id]) {
            if (!first) text += "|";
            text += kb.toString();
            first = false;
        }
        text += "\n";
    }

    utils::clipboard::write(text);
    auto written = utils::file::writeStringSafe(Mod::get()->getSaveDir() / kProfileFile, text);
    if (!written) {
        return Err("Copied to the clipboard, but the profile file could not be written.");
    }
    return Ok();
}

Result<> KeybindManager::importProfile() {
    this->ensureLoaded();

    auto clip = utils::clipboard::read();
    if (clip.find("KeyBinder profile") != std::string::npos) {
        return this->applyProfileText(clip);
    }

    auto read = utils::file::readString(Mod::get()->getSaveDir() / kProfileFile);
    if (!read) {
        return Err("No profile found. Copy an exported profile first, or put keybinder-profile.txt in KeyBinder's save folder.");
    }
    return this->applyProfileText(read.unwrap());
}

Result<> KeybindManager::applyProfileText(std::string const& text) {
    std::unordered_map<int, std::vector<Keybind>> incoming;
    int recognised = 0;
    int skipped = 0;

    std::istringstream lines(text);
    std::string line;
    while (std::getline(lines, line)) {
        line = trim(line);
        if (line.empty() || line[0] == '#') continue;

        auto eq = line.find('=');
        if (eq == std::string::npos) { ++skipped; continue; }

        auto const* action = findActionBySaveKey(trim(line.substr(0, eq)));
        if (!action) { ++skipped; continue; }
        ++recognised;

        std::vector<Keybind> list;
        std::istringstream values(line.substr(eq + 1));
        std::string token;
        while (std::getline(values, token, '|')) {
            token = trim(token);
            if (token.empty()) continue;
            auto parsed = Keybind::fromString(token);
            if (!parsed || !isBindable(parsed.unwrap())) { ++skipped; continue; }
            list.push_back(parsed.unwrap());
        }
        incoming[action->id] = std::move(list);
    }

    if (recognised == 0) {
        return Err("That text does not look like a KeyBinder profile.");
    }
    for (auto& [id, list] : incoming) {
        m_binds[id] = std::move(list);
    }
    if (skipped > 0) log::warn("KeyBinder: skipped {} invalid line(s)/key(s) while importing", skipped);
    this->commit();
    return Ok();
}

}
