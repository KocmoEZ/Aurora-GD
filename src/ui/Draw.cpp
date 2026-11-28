#include "Draw.hpp"
#include "../Config.hpp"

#include <Geode/ui/OverlayManager.hpp>
#include <algorithm>
#include <array>
#include <cmath>

using namespace geode::prelude;

namespace aurora::ui {

    Theme theme() {
        static constexpr std::array<Theme, 10> themes = {{
            { { 92, 240, 190 },  { 140, 110, 255 } },  // аврора
            { { 168, 128, 255 }, { 255, 118, 214 } },  // фиалка
            { { 74, 200, 255 },  { 88, 124, 255 } },   // лазурь
            { { 255, 112, 120 }, { 255, 168, 90 } },   // коралл
            { { 255, 192, 72 },  { 255, 122, 72 } },   // янтарь
            { { 80, 230, 190 },  { 70, 170, 220 } },   // мята
            { { 255, 120, 190 }, { 190, 100, 255 } },  // розовый
            { { 160, 220, 255 }, { 110, 150, 220 } },  // ледяной
            { { 255, 150, 70 },  { 240, 80, 100 } },   // оранжевый
            { { 210, 215, 230 }, { 100, 110, 135 } },  // монохром
        }};
        auto index = std::clamp(choice(Opt::Accent), 0, static_cast<int>(themes.size()) - 1);
        if (enabled(Opt::ThemeCustom)) {
            auto r = static_cast<GLubyte>(value(Opt::ThemeRed));
            auto g = static_cast<GLubyte>(value(Opt::ThemeGreen));
            auto b = static_cast<GLubyte>(value(Opt::ThemeBlue));
            auto second = ccColor3B{
                static_cast<GLubyte>(std::min(255, static_cast<int>(r) + 35)),
                static_cast<GLubyte>(std::max(0, static_cast<int>(g) - 25)),
                static_cast<GLubyte>(std::min(255, static_cast<int>(b) + 45))
            };
            return { { r, g, b }, second };
        }
        return themes[index];
    }

    ccColor4F toF(ccColor3B c) {
        return { c.r / 255.f, c.g / 255.f, c.b / 255.f, 1.f };
    }

    ccColor3B mix(ccColor3B a, ccColor3B b, float t) {
        auto lerp = [t](GLubyte x, GLubyte y) {
            return static_cast<GLubyte>(x + (y - x) * t);
        };
        return { lerp(a.r, b.r), lerp(a.g, b.g), lerp(a.b, b.b) };
    }

    void roundedRect(CCDrawNode* node, CCRect rect, float radius, ccColor3B fill) {
        constexpr int SEGMENTS = 6;
        constexpr float HALF_PI = 1.57079632679f;

        radius = std::min({ radius, rect.size.width / 2.f, rect.size.height / 2.f });

        float left = rect.origin.x + radius;
        float right = rect.origin.x + rect.size.width - radius;
        float bottom = rect.origin.y + radius;
        float top = rect.origin.y + rect.size.height - radius;

        // обход против часовой стрелки, начиная с правого верхнего угла
        std::array<CCPoint, 4> centers = {{ { right, top }, { left, top }, { left, bottom }, { right, bottom } }};
        std::array<CCPoint, 4 * (SEGMENTS + 1)> points;

        size_t n = 0;
        for (int corner = 0; corner < 4; ++corner) {
            for (int i = 0; i <= SEGMENTS; ++i) {
                float angle = HALF_PI * (corner + static_cast<float>(i) / SEGMENTS);
                points[n++] = ccp(
                    centers[corner].x + std::cos(angle) * radius,
                    centers[corner].y + std::sin(angle) * radius
                );
            }
        }

        auto c = toF(fill);
        node->drawPolygon(points.data(), static_cast<unsigned int>(n), c, 0.f, c);
    }

    CCNode* panel(CCSize size, float radius, ccColor3B fill) {
        auto node = CCNode::create();
        node->setContentSize(size);
        node->setAnchorPoint({ .5f, .5f });

        auto draw = CCDrawNode::create();
        roundedRect(draw, { 0.f, 0.f, size.width, size.height }, radius, fill);
        node->addChild(draw, -1);
        return node;
    }

    Label* label(std::string text, char const* font, float scale, ccColor3B color) {
        auto result = Label::create(std::move(text), font);
        result->setScale(scale);
        result->setColor(color);
        return result;
    }

    void toast(std::string text) {
        auto overlay = OverlayManager::get();
        overlay->removeChildByID("toast"_spr);

        auto caption = label(std::move(text), font::bold(), .4f, color::Text);
        float width = caption->getScaledContentSize().width + 24.f;

        auto box = panel({ width, 24.f }, 12.f, color::Sidebar);
        box->setID("toast"_spr);
        caption->setPosition({ width / 2.f, 12.f });
        box->addChild(caption);

        auto win = CCDirector::get()->getWinSize();
        box->setPosition({ win.width / 2.f, 48.f });
        box->runAction(CCSequence::create(
            CCDelayTime::create(1.4f),
            CCRemoveSelf::create(),
            nullptr
        ));
        overlay->addChild(box);
    }

    CCNode* launcherSprite(float size) {
        auto colors = theme();
        auto node = panel({ size, size }, size * .28f, colors.accentSecond);

        auto inner = panel({ size - 4.f, size - 4.f }, size * .23f, color::Window);
        inner->setPosition({ size / 2.f, size / 2.f });
        node->addChild(inner);

        auto letter = label("A", font::title(), size / 34.f, colors.accent);
        letter->setPosition({ size / 2.f, size / 2.f });
        node->addChild(letter, 1);
        return node;
    }
}
