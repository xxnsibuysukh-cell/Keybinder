# KeyBinder (Geometry Dash / Geode mod)

Custom keyboard controls for Player 1 and Player 2 on Windows and Android.

- Mod ID: `yourname.keybinder` (change it in `mod.json` before you release)
- Geode SDK: 6.0.0, Geometry Dash 2.2091 (see "Why not 2.2081" below)
- Languages: C++23

## How it works

The game (2.209x) already has its own keybind system. KeyBinder does **not** hook gameplay.
It only decides which key is attached to which game action:

| Action          | GD action id (`GJActionID`) |
|-----------------|-----------------------------|
| Player 1 Jump   | 10001 |
| Player 2 Jump   | 10002 |
| Player 1 Left   | 10003 |
| Player 1 Right  | 10004 |
| Player 2 Left   | 10005 |
| Player 2 Right  | 10006 |

Key path on Android: physical keyboard -> Geode launcher (`internalKeyEvent`) -> Geode `KeyboardInputEvent`
-> `CCKeyboardDispatcher::dispatchKeyboardMSG` -> the game's keybind manager -> `UILayer::handleAction`.
Touch input uses a different path (`internalTouchEvent`), so the two never mix.

## Files

| File | Role |
|------|------|
| `src/Actions.hpp` | the six actions, ids, defaults |
| `src/KeybindManager.*` | state, save/load (Geode saved values), apply to the game, conflicts, import/export |
| `src/KeybindListener.*` | "Press any key..." capture (swallows the key while listening) |
| `src/KeybindSettingsLayer.*` | the settings screen (Popup) |
| `src/PlatformInput.*` | platform part: tracks held keys; on Android releases them when a keyboard is unplugged |
| `src/InputHook.cpp` | loads + applies saved keys when the main menu appears |
| `src/main.cpp` | registers listeners, opens the screen from the settings button |

## Why not 2.2081

The game's own keybind system (chords, `GJKeybindManager`) first appears in 2.209x. Geode 6 targets 2.2091 only.
For 2.2081 a different approach (hooking button handling directly) would be needed; this project does not do that.

## Known limits (v0.1.0)

- One key per action in the UI (storage already supports a list).
- Escape (and Android Back) cancels capture; Escape cannot be bound.
- Shift / Ctrl / Alt can be bound, but holding another modifier changes the key combination the game sees.
- Level-specific bindings made in the game's own level binding screen can override these keys for that level.
- Export writes `keybinder-profile.txt` in the mod's save folder and copies the same text to the clipboard. Import reads the clipboard first, then the file.
