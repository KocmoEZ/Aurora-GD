#pragma once

#include <array>
#include <span>

namespace aurora {

    enum class Category { Player, Level, Visual, Speed, Hud, Menu, Favorites, About, Count };

    enum class Kind { Toggle, Number, Choice, Action };

    // Порядок должен совпадать с таблицей в Config.cpp
    enum class Opt {
        Noclip, NoclipTarget, NoclipFlash, AirJump, AutoClicker, ClickRate,
        NoDeathEffect, NoSpawnEffect, NoTrail, NoWaveTrail, SolidWaveTrail,

        StartPos, SmartStartPos, AutoPractice, FastRespawn, RespawnDelay, ConfirmExit, NoNewBest,
        AccuratePercent, PercentDecimals,

        Hitboxes, HitboxTrail, NoShake, NoMirror, NoLightning, NoCircles, NoSpiderDash,
        HideAttempts, HideProgress, HidePauseButton,

        Speedhack, SpeedValue, SpeedAudio, SpeedOnlyLevel,

        Hud, HudCorner, HudScale, HudOpacity, HudStatus, HudFps, HudCps, HudProgress,
        HudTime, HudAttempt, HudJumps, HudNoclip, HudClock,

        Accent, ThemeCustom, ThemeRed, ThemeGreen, ThemeBlue, MenuScale, ProfileSlot, PauseButton, DisableCheats, ResetAll, SaveProfile, LoadProfile, ExportConfig, ImportConfig,

        Count
    };

    struct Option {
        Opt id;
        char const* key;   // имя в сохранениях
        char const* name;
        char const* hint;
        Category category;
        Kind kind;
        bool cheat;        // отключает сохранение прогресса
        float def;
        float min;
        float max;
        float step;
        int decimals;
        char const* suffix;
        std::span<char const* const> choices;
        float value;
    };

    std::array<Option, static_cast<size_t>(Opt::Count)>& options();
    Option& option(Opt id);

    inline float value(Opt id) { return option(id).value; }
    inline bool enabled(Opt id) { return option(id).value > .5f; }
    inline int choice(Opt id) { return static_cast<int>(option(id).value + .5f); }

    void setValue(Opt id, float value);
    void toggle(Opt id);
    void loadConfig();
    void disableCheats();
    void resetAll();
    bool isFavorite(Opt id);
    void setFavorite(Opt id, bool favorite);
    void saveProfile(int slot);
    void loadProfile(int slot);
    bool exportConfig();
    bool importConfig();

    bool cheatsActive();
    float currentSpeed();
}
