#pragma once

namespace keybinder {

    // Platform-specific input helpers.
    //
    // Windows: key events already arrive through Geode's KeyboardInputEvent.
    // Android: Geode's launcher forwards physical keyboard events (USB OTG and
    //          Bluetooth look identical to the game) and tells us when an input
    //          device is removed, which is what we use to avoid stuck keys.
    class PlatformInput {
    public:
        // Registers the listeners. Safe to call more than once.
        static void install();

        // Android keycode of the last key-down (0 on Windows or if none yet).
        // Only used to give a helpful message when a key can't be translated.
        static int lastAndroidKeycode();

        // Sends a "key up" to the game for every key we saw going down and not up.
        static void releaseAllHeldKeys();
    };
}
