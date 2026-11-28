#pragma once

#include <Geode/Geode.hpp>
#include <string>

namespace aurora::ui {

    struct Theme {
        cocos2d::ccColor3B accent;
        cocos2d::ccColor3B accentSecond;
    };

    Theme theme();

    namespace color {
        inline constexpr cocos2d::ccColor3B Window   { 14, 16, 25 };
        inline constexpr cocos2d::ccColor3B Border   { 43, 49, 72 };
        inline constexpr cocos2d::ccColor3B Sidebar  { 20, 23, 36 };
        inline constexpr cocos2d::ccColor3B Card     { 25, 29, 45 };
        inline constexpr cocos2d::ccColor3B Control  { 39, 45, 68 };
        inline constexpr cocos2d::ccColor3B Text     { 236, 239, 250 };
        inline constexpr cocos2d::ccColor3B Muted    { 134, 143, 175 };
        inline constexpr cocos2d::ccColor3B Danger   { 255, 92, 112 };
        inline constexpr cocos2d::ccColor3B Safe     { 80, 224, 160 };
    }

    cocos2d::ccColor4F toF(cocos2d::ccColor3B c);
    cocos2d::ccColor3B mix(cocos2d::ccColor3B a, cocos2d::ccColor3B b, float t);

    void roundedRect(cocos2d::CCDrawNode* node, cocos2d::CCRect rect, float radius, cocos2d::ccColor3B fill);

    // CCNode с заданным размером и скруглённым фоном
    cocos2d::CCNode* panel(cocos2d::CCSize size, float radius, cocos2d::ccColor3B fill);

    geode::Label* label(std::string text, char const* font, float scale, cocos2d::ccColor3B color);

    // Всплывающая подсказка своим шрифтом (в стандартных шрифтах GD нет кириллицы)
    void toast(std::string text);

    // Квадратная кнопка-значок для главного меню и паузы
    cocos2d::CCNode* launcherSprite(float size);
}

namespace aurora::font {
    using namespace geode::prelude;
    inline char const* title() { return "title.fnt"_spr; }
    inline char const* bold()  { return "bold.fnt"_spr; }
    inline char const* text()  { return "text.fnt"_spr; }
    inline char const* mono()  { return "mono.fnt"_spr; }
}
