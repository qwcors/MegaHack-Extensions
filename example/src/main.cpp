#include <Geode/Geode.hpp>
#include <Geode/modify/MenuLayer.hpp>
#include <Geode/modify/PlayLayer.hpp>
#include "MegaHackExtensions.hpp"

using namespace geode::prelude;

static bool g_noclip = false;
static bool g_tabReady = false;

static void initTab() {
    if (g_tabReady || !nx::ext::isLoaded()) return;

    bool ok = nx::TabBuilder("EXT_EXAMPLE", "Example")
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

    if (ok) {
        g_tabReady = true;
    }
}

class $modify(ExMenuLayer, MenuLayer) {
    bool init() {
        if (!MenuLayer::init()) return false;
        initTab();
        return true;
    }
};

class $modify(ExPlayLayer, PlayLayer) {
    static void onModify(auto& self) {
        nx::modify::replaceMegaHackHook(self, "PlayLayer::destroyPlayer", false);
    }

    void destroyPlayer(PlayerObject* player, GameObject* obj) {
        if (g_noclip) return;
        PlayLayer::destroyPlayer(player, obj);
    }
};
