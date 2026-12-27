#include "Api.hpp"
#include "Wifi.hpp"

#include <Geode/Geode.hpp>
#ifdef GEODE_IS_DESKTOP
#include <Geode/modify/AppDelegate.hpp>
#endif

using namespace geode::prelude;

$on_mod(Loaded) {
    wifi::load();
    listenForSettingChanges<bool>("wifi", [](bool on) { wifi::setEnabled(on); });
    startServer(static_cast<int>(Mod::get()->getSettingValue<int64_t>("port")));
}

#ifdef GEODE_IS_DESKTOP
// GD stops its main loop when minimized, which would make every AI request
// time out. In the editor, keep running so the AI can work in the background.
// Not on phones: there the system takes the screen away from a game in the background.
class $modify(AppDelegate) {
    void applicationDidEnterBackground() {
        if (LevelEditorLayer::get() && Mod::get()->getSettingValue<bool>("run-minimized")) return;
        AppDelegate::applicationDidEnterBackground();
    }

    void applicationWillEnterForeground() {
        if (LevelEditorLayer::get() && Mod::get()->getSettingValue<bool>("run-minimized")) return;
        AppDelegate::applicationWillEnterForeground();
    }
};
#endif
