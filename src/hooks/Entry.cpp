// Загрузка настроек, горячие клавиши и кнопки открытия меню.
#include <Geode/Geode.hpp>
#include <Geode/loader/SettingV3.hpp>
#include <Geode/modify/MenuLayer.hpp>
#include <Geode/modify/PauseLayer.hpp>

#include "../Config.hpp"
#include "../ui/Draw.hpp"
#include "../ui/MenuPopup.hpp"
#include "Gameplay.hpp"

using namespace geode::prelude;
using namespace aurora;

namespace {
    void onKey(char const* setting, void (*handler)()) {
        listenForKeybindSettingPresses(setting, [handler](Keybind const&, bool down, bool repeat, double) {
            if (down && !repeat) handler();
        });
    }

    void quickToggle(Opt id) {
        if (!PlayLayer::get()) return;
        toggle(id);
        ui::toast(fmt::format("{}: {}", option(id).name, enabled(id) ? "вкл" : "выкл"));
        ui::MenuPopup::refreshIfOpen();
    }

    // Добавляет кнопку в существующее меню, а если его нет — создаёт своё
    void addLauncher(CCNode* layer, char const* menuID, float size, CCPoint fallback) {
        auto item = CCMenuItemExt::createSpriteExtra(ui::launcherSprite(size), [](auto) {
            ui::MenuPopup::open();
        });
        item->setID("launcher"_spr);

        if (auto menu = layer->getChildByID(menuID)) {
            menu->addChild(item);
            menu->updateLayout();
            return;
        }
        auto menu = CCMenu::createWithItem(item);
        menu->setPosition(fallback);
        layer->addChild(menu, 10);
    }
}

$on_mod(Loaded) {
    loadConfig();

    onKey("open-menu", [] { ui::MenuPopup::toggleOpen(); });
    onKey("startpos-prev", [] { switchStartPosition(-1); });
    onKey("startpos-next", [] { switchStartPosition(1); });
    onKey("toggle-noclip", [] { quickToggle(Opt::Noclip); });
    onKey("toggle-speedhack", [] { quickToggle(Opt::Speedhack); });
    onKey("toggle-autoclicker", [] { quickToggle(Opt::AutoClicker); });
    onKey("toggle-hitboxes", [] { quickToggle(Opt::Hitboxes); });
    onKey("toggle-practice", [] {
        if (auto layer = PlayLayer::get()) {
            layer->togglePracticeMode(!layer->m_isPracticeMode);
            ui::toast(layer->m_isPracticeMode ? "Практика включена" : "Практика выключена");
        }
    });
    onKey("toggle-hud", [] { toggle(Opt::Hud); ui::MenuPopup::refreshIfOpen(); });
    onKey("disable-cheats", [] { disableCheats(); ui::toast("Все читы выключены"); ui::MenuPopup::refreshIfOpen(); });
}

class $modify(AuroraMenuLayer, MenuLayer) {
    bool init() {
        if (!MenuLayer::init()) return false;
        addLauncher(this, "bottom-menu", 40.f, { 30.f, 90.f });
        return true;
    }
};

class $modify(AuroraPauseLayer, PauseLayer) {
    struct Fields {
        std::chrono::steady_clock::time_point quitPressed {};
    };

    void customSetup() {
        PauseLayer::customSetup();
        if (!enabled(Opt::PauseButton)) return;
        auto win = CCDirector::get()->getWinSize();
        addLauncher(this, "right-button-menu", 30.f, { win.width - 25.f, win.height - 25.f });
    }

    void onQuit(CCObject* sender) {
        if (enabled(Opt::ConfirmExit)) {
            auto now = std::chrono::steady_clock::now();
            if (now - m_fields->quitPressed > std::chrono::seconds(2)) {
                m_fields->quitPressed = now;
                ui::toast("Нажмите «выход» ещё раз");
                return;
            }
        }
        PauseLayer::onQuit(sender);
    }
};
