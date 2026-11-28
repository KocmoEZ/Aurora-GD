#include "Config.hpp"

#include <Geode/Geode.hpp>
#include <algorithm>
#include <cmath>
#include <filesystem>
#include <fstream>
#include <regex>
#include <sstream>

using namespace geode::prelude;

namespace aurora {
    namespace {
        constexpr char const* TARGETS[] = { "оба", "игрок 1", "игрок 2" };
        constexpr char const* CORNERS[] = { "слева вверху", "справа вверху", "слева внизу", "справа внизу" };
        constexpr char const* ACCENTS[] = { "аврора", "фиалка", "лазурь", "коралл", "янтарь", "мята", "розовый", "ледяной", "оранжевый", "монохром" };

        Option flag(Opt id, char const* key, Category cat, char const* name, char const* hint, bool cheat = false, bool def = false) {
            float d = def ? 1.f : 0.f;
            return { id, key, name, hint, cat, Kind::Toggle, cheat, d, 0.f, 1.f, 1.f, 0, "", {}, d };
        }

        Option number(Opt id, char const* key, Category cat, char const* name, char const* hint,
                      float def, float min, float max, float step, int decimals, char const* suffix) {
            return { id, key, name, hint, cat, Kind::Number, false, def, min, max, step, decimals, suffix, {}, def };
        }

        Option list(Opt id, char const* key, Category cat, char const* name, char const* hint,
                    std::span<char const* const> choices, int def = 0) {
            float d = static_cast<float>(def);
            return { id, key, name, hint, cat, Kind::Choice, false, d, 0.f,
                     static_cast<float>(choices.size() - 1), 1.f, 0, "", choices, d };
        }

        Option action(Opt id, char const* key, Category cat, char const* name, char const* hint) {
            return { id, key, name, hint, cat, Kind::Action, false, 0.f, 0.f, 0.f, 0.f, 0, "", {}, 0.f };
        }
    }

    std::array<Option, static_cast<size_t>(Opt::Count)>& options() {
        using C = Category;
        using O = Opt;
        static std::array<Option, static_cast<size_t>(Opt::Count)> table = {
            // ---- Игрок ----
            flag(O::Noclip, "noclip", C::Player, "Ноуклип", "Препятствия не убивают", true),
            list(O::NoclipTarget, "noclip-target", C::Player, "Ноуклип для", "Кого защищать в дуал-режиме", TARGETS),
            flag(O::NoclipFlash, "noclip-flash", C::Player, "Вспышка при касании", "Красный экран, когда спасает ноуклип", false, true),
            flag(O::AirJump, "air-jump", C::Player, "Прыжки в воздухе", "Прыгать без опоры", true),
            flag(O::AutoClicker, "auto-clicker", C::Player, "Автокликер", "Сам нажимает прыжок", true),
            number(O::ClickRate, "click-rate", C::Player, "Частота кликов", "Нажатий в секунду", 10.f, 1.f, 30.f, 1.f, 0, " cps"),
            flag(O::NoDeathEffect, "no-death-effect", C::Player, "Без эффекта смерти", "Игрок не взрывается"),
            flag(O::NoSpawnEffect, "no-spawn-effect", C::Player, "Без мигания при старте", "Убирает эффект появления"),
            flag(O::NoTrail, "no-trail", C::Player, "Без следа", "Не включает обычный шлейф"),
            flag(O::NoWaveTrail, "no-wave-trail", C::Player, "Без следа волны", "Прячет линию за волной"),
            flag(O::SolidWaveTrail, "solid-wave-trail", C::Player, "Сплошной след волны", "Без полупрозрачного свечения"),

            // ---- Уровень ----
            flag(O::StartPos, "startpos", C::Level, "Переключатель стартпозов", "Q / E или стрелки внизу экрана", false, true),
            flag(O::SmartStartPos, "smart-startpos", C::Level, "Смарт-стартпоз", "Запоминать выбранный стартпоз отдельно для каждого уровня"),
            flag(O::AutoPractice, "auto-practice", C::Level, "Сразу в практику", "Уровень начинается в режиме практики"),
            flag(O::FastRespawn, "fast-respawn", C::Level, "Своя задержка респавна", "Меняет паузу после смерти"),
            number(O::RespawnDelay, "respawn-delay", C::Level, "Задержка респавна", "Сколько ждать после смерти", .25f, .05f, 2.f, .05f, 2, " с"),
            flag(O::ConfirmExit, "confirm-exit", C::Level, "Подтверждать выход", "Выход из паузы по двойному нажатию"),
            flag(O::NoNewBest, "no-new-best", C::Level, "Без окна рекорда", "Не показывать «New Best»"),
            flag(O::AccuratePercent, "accurate-percent", C::Level, "Точные проценты", "Знаки после запятой в проценте", false, true),
            number(O::PercentDecimals, "percent-decimals", C::Level, "Знаков после запятой", "Для точных процентов", 2.f, 0.f, 4.f, 1.f, 0, ""),

            // ---- Визуал ----
            flag(O::Hitboxes, "hitboxes", C::Visual, "Хитбоксы", "Показывать зоны столкновений", true),
            flag(O::HitboxTrail, "hitbox-trail", C::Visual, "След хитбокса", "Работает вместе с хитбоксами", true),
            flag(O::NoShake, "no-shake", C::Visual, "Без тряски камеры", "Игнорировать триггеры тряски"),
            flag(O::NoMirror, "no-mirror", C::Visual, "Без зеркала", "Порталы не отражают экран", true),
            flag(O::NoLightning, "no-lightning", C::Visual, "Без молний", "Отключает вспышки молний"),
            flag(O::NoCircles, "no-circles", C::Visual, "Без кругов", "Волны от порталов и сфер игрока"),
            flag(O::NoSpiderDash, "no-spider-dash", C::Visual, "Без луча паука", "Прячет эффект телепорта паука"),
            flag(O::HideAttempts, "hide-attempts", C::Visual, "Скрыть счётчик попыток", "Надпись «Attempt» на уровне"),
            flag(O::HideProgress, "hide-progress", C::Visual, "Скрыть прогресс-бар", "Вместе с процентом"),
            flag(O::HidePauseButton, "hide-pause-button", C::Visual, "Невидимая кнопка паузы", "Нажимается, но не видна"),

            // ---- Скорость ----
            flag(O::Speedhack, "speedhack", C::Speed, "Спидхак", "Меняет скорость игры", true),
            number(O::SpeedValue, "speed-value", C::Speed, "Множитель", "Нажмите на число для сброса", 1.f, .1f, 4.f, .05f, 2, "x"),
            flag(O::SpeedAudio, "speed-audio", C::Speed, "Менять звук", "Музыка ускоряется вместе с игрой", false, true),
            flag(O::SpeedOnlyLevel, "speed-only-level", C::Speed, "Только на уровне", "Меню работают с обычной скоростью", false, true),

            // ---- HUD ----
            flag(O::Hud, "hud", C::Hud, "Инфо-панель", "Показывать данные на уровне", false, true),
            list(O::HudCorner, "hud-corner", C::Hud, "Расположение", "Угол экрана", CORNERS),
            number(O::HudScale, "hud-scale", C::Hud, "Размер", "Масштаб панели", 1.f, .5f, 2.f, .1f, 1, "x"),
            number(O::HudOpacity, "hud-opacity", C::Hud, "Непрозрачность", "Насколько заметна панель", 80.f, 20.f, 100.f, 10.f, 0, "%"),
            flag(O::HudStatus, "hud-status", C::Hud, "Статус читов", "Зелёная или красная точка", false, true),
            flag(O::HudFps, "hud-fps", C::Hud, "FPS", "Кадры в секунду", false, true),
            flag(O::HudCps, "hud-cps", C::Hud, "CPS", "Клики в секунду и максимум", false, true),
            flag(O::HudProgress, "hud-progress", C::Hud, "Прогресс", "Текущий процент уровня"),
            flag(O::HudTime, "hud-time", C::Hud, "Время попытки", "Секундомер"),
            flag(O::HudAttempt, "hud-attempt", C::Hud, "Номер попытки", "За текущий заход"),
            flag(O::HudJumps, "hud-jumps", C::Hud, "Нажатия", "Прыжки за попытку"),
            flag(O::HudNoclip, "hud-noclip", C::Hud, "Точность ноуклипа", "Процент и число касаний", false, true),
            flag(O::HudClock, "hud-clock", C::Hud, "Часы", "Местное время"),

            // ---- Меню ----
            list(O::Accent, "accent", C::Menu, "Цвет акцента", "Тема оформления", ACCENTS),
            flag(O::ThemeCustom, "theme-custom", C::Menu, "Своя тема", "Использовать собственный RGB-цвет"),
            number(O::ThemeRed, "theme-red", C::Menu, "Красный канал", "RGB: красный", 92.f, 0.f, 255.f, 5.f, 0, ""),
            number(O::ThemeGreen, "theme-green", C::Menu, "Зелёный канал", "RGB: зелёный", 240.f, 0.f, 255.f, 5.f, 0, ""),
            number(O::ThemeBlue, "theme-blue", C::Menu, "Синий канал", "RGB: синий", 190.f, 0.f, 255.f, 5.f, 0, ""),
            number(O::MenuScale, "menu-scale", C::Menu, "Размер меню", "Масштаб окна от 80% до 120%", 1.f, .8f, 1.2f, .05f, 2, "x"),
            number(O::ProfileSlot, "profile-slot", C::Menu, "Слот профиля", "Профиль для сохранения и загрузки", 1.f, 1.f, 3.f, 1.f, 0, ""),
            flag(O::PauseButton, "pause-button", C::Menu, "Кнопка в паузе", "Значок меню на экране паузы", false, true),
            action(O::DisableCheats, "disable-cheats", C::Menu, "Выключить все читы", "Одним нажатием"),
            action(O::ResetAll, "reset-all", C::Menu, "Сбросить настройки", "Вернуть значения по умолчанию"),
            action(O::SaveProfile, "save-profile", C::Menu, "Сохранить профиль", "Сохранить текущие настройки в выбранный слот"),
            action(O::LoadProfile, "load-profile", C::Menu, "Загрузить профиль", "Загрузить настройки из выбранного слота"),
            action(O::ExportConfig, "export-config", C::Menu, "Экспорт JSON", "Сохранить настройки в папку сохранений мода"),
            action(O::ImportConfig, "import-config", C::Menu, "Импорт JSON", "Загрузить настройки из aurora-config.json"),
        };
        return table;
    }

    Option& option(Opt id) {
        return options()[static_cast<size_t>(id)];
    }

    void setValue(Opt id, float v) {
        auto& o = option(id);
        if (o.kind == Kind::Action) return;
        v = std::clamp(v, o.min, o.max);
        // убираем накопленную погрешность шагов вроде 0.05
        v = std::round(v * 10000.f) / 10000.f;
        o.value = v;
        Mod::get()->setSavedValue<float>(o.key, v);
    }

    void toggle(Opt id) {
        setValue(id, enabled(id) ? 0.f : 1.f);
    }

    void loadConfig() {
        for (auto& o : options()) {
            if (o.kind == Kind::Action) continue;
            auto saved = Mod::get()->getSavedValue<float>(o.key, o.def);
            o.value = std::isfinite(saved) ? std::clamp(saved, o.min, o.max) : o.def;
        }
    }

    void disableCheats() {
        for (auto& o : options()) {
            if (o.cheat) setValue(o.id, 0.f);
        }
    }

    void resetAll() {
        for (auto& o : options()) setValue(o.id, o.def);
    }

    bool isFavorite(Opt id) {
        auto const& o = option(id);
        return Mod::get()->getSavedValue<bool>(std::string("favorite-") + o.key, false);
    }

    void setFavorite(Opt id, bool favorite) {
        auto const& o = option(id);
        Mod::get()->setSavedValue<bool>(std::string("favorite-") + o.key, favorite);
    }

    void saveProfile(int slot) {
        if (slot < 1 || slot > 3) return;
        for (auto const& o : options()) {
            if (o.kind == Kind::Action) continue;
            Mod::get()->setSavedValue<float>(fmt::format("profile-{}-{}", slot, o.key), o.value);
        }
        (void) Mod::get()->saveData();
    }

    void loadProfile(int slot) {
        if (slot < 1 || slot > 3) return;
        for (auto& o : options()) {
            if (o.kind == Kind::Action) continue;
            auto key = fmt::format("profile-{}-{}", slot, o.key);
            auto saved = Mod::get()->getSavedValue<float>(key, o.def);
            setValue(o.id, std::isfinite(saved) ? saved : o.def);
        }
    }

    bool exportConfig() {
        auto path = Mod::get()->getSaveDir() / "aurora-config.json";
        std::ofstream file(path.string(), std::ios::binary | std::ios::trunc);
        if (!file) return false;
        file << "{\n  \"format\": 1,\n  \"settings\": {\n";
        bool first = true;
        for (auto const& o : options()) {
            if (o.kind == Kind::Action) continue;
            if (!first) file << ",\n";
            first = false;
            file << "    \"" << o.key << "\": " << o.value;
        }
        file << "\n  }\n}\n";
        return file.good();
    }

    bool importConfig() {
        auto path = Mod::get()->getSaveDir() / "aurora-config.json";
        std::ifstream file(path.string(), std::ios::binary);
        if (!file) return false;
        std::string json((std::istreambuf_iterator<char>(file)), std::istreambuf_iterator<char>());
        if (json.size() > 256 * 1024 || json.find("\"settings\"") == std::string::npos) return false;
        bool imported = false;
        for (auto& o : options()) {
            if (o.kind == Kind::Action) continue;
            auto pattern = std::regex("\\\"" + std::string(o.key) + "\\\"\\s*:\\s*(-?[0-9]+(?:\\.[0-9]+)?)");
            std::smatch match;
            if (!std::regex_search(json, match, pattern)) continue;
            try {
                float parsed = std::stof(match[1].str());
                if (std::isfinite(parsed)) {
                    setValue(o.id, parsed);
                    imported = true;
                }
            } catch (...) {}
        }
        if (imported) (void) Mod::get()->saveData();
        return imported;
    }

    bool cheatsActive() {
        for (auto const& o : options()) {
            if (!o.cheat || o.value < .5f) continue;
            // спидхак на 1.00x ничего не меняет
            if (o.id == Opt::Speedhack && std::abs(value(Opt::SpeedValue) - 1.f) < .001f) continue;
            return true;
        }
        return false;
    }

    float currentSpeed() {
        if (!enabled(Opt::Speedhack)) return 1.f;
        if (enabled(Opt::SpeedOnlyLevel) && !PlayLayer::get()) return 1.f;
        return value(Opt::SpeedValue);
    }
}
