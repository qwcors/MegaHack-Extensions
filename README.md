# Mega Hack Extensions

## Setup

Copy `MegaHackExtensions.hpp` and `MegaHackExtensions.cpp` into your Geode mod, add the `.cpp` to your `CMakeLists.txt`, and include the header.

```cmake
add_library(${PROJECT_NAME} SHARED
    src/main.cpp
    src/MegaHackExtensions.cpp
)
```

## Tabs and controls

Register tabs inside `MenuLayer::init`. Calling `registerTab` in `$on_mod(Loaded)` runs too early before Mega Hack finishes setting up nxUI.

```cpp
nx::TabBuilder("EXT_EXAMPLE", "Example")
    .addCheckbox("EXT_EX_NOCLIP", "Noclip", false, [](bool on) {
        g_noclip = on;
    })
    .desc("Ignores player death")
    .addDropdownSpinner(
        "EXT_EX_VALUE",
        "Value",
        {.min = 0.0, .max = 10.0, .step = 0.5, .defaultValue = 1.0, .decimal = true},
        [](double v) {
            log::info("value = {}", v);
        }
    )
    .addButton("EXT_EX_CHECK", "Check Cheats", []() {
        bool active = nx::ext::areCheatsEnabled();
        bool used = nx::ext::hasCheatedInAttempt();
        nx::ext::showMessage(
            (active || used) ? nx::MessageType::Warning : nx::MessageType::Info,
            fmt::format("active: {}, in attempt: {}", active, used)
        );
    })
    .registerTab();
```

Notes:
- IDs are normalized to uppercase with underscores because Mega Hack's `addDefinition` ignores lowercase keys and keys containing dots.
- `addCheckbox` is the safe toggle element for custom tabs. `addHack` is also available, though Mega Hack expects hack listeners on it.
- Listeners and default config values are bound after `registerTab` completes, using both short and nested `TAB/OPT/ID` paths.
- Custom toggle and spinner values are saved automatically to `hackpro.json` and restored on startup.
- `Delegate` uses a 32-slot vtable with no-op fallbacks to avoid null virtual calls when the menu closes.

## Exports wrapped (`nx::ext`)

- Cheat status: `areCheatsEnabled()`, `hasCheatedInAttempt()`, `disableAllCheats()`
- Hacks: `isHackEnabled(id)`, `setHackEnabled(id, enabled)`
- Tags / strings: `tagFor(key)`, `keyFor(tag)`, `addDefinition(key, value)`, `define(key)`
- Config vars: `getConfigBool/Int/Double/String/Bytes`, `setConfigBool/Int/Double/String/Bytes`
- Listeners: `registerActionListener`, `registerHackListener`, `registerBool/Int/Double/String/BytesListener`
- UI: `registerRawTab`, `showError`, `showMessage`, `showNumberInput`

## Geode `$modify` helper (`nx::modify`)

Sets hook priority above Mega Hack so your hook runs first:

```cpp
static void onModify(auto& self) {
    // false = keep Mega Hack's hook active too
    // true  = disable Mega Hack's hook on the same address
    nx::modify::replaceMegaHackHook(self, "PlayLayer::destroyPlayer", false);
}
```

You can also use `NX_OVERRIDE_HOOK(PlayLayer, destroyPlayer);` or `nx::modify::overrideHooks(self, "Class::a", "Class::b");`.

## Example

See [`example/`](example/) for a full Geode mod example.
