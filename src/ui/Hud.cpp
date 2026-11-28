#include "Hud.hpp"
#include "Draw.hpp"
#include "../Config.hpp"
#include "../Session.hpp"

#include <ctime>

using namespace geode::prelude;

namespace aurora::ui {

    Hud* Hud::create() {
        auto result = new Hud();
        if (result->init()) {
            result->autorelease();
            return result;
        }
        delete result;
        return nullptr;
    }

    bool Hud::init() {
        if (!CCNode::init()) return false;

        m_text = label("", font::mono(), .34f, color::Text);
        this->addChild(m_text);

        m_dot = CCDrawNode::create();
        this->addChild(m_dot);

        m_status = label("", font::bold(), .3f, color::Text);
        this->addChild(m_status);
        return true;
    }

    void Hud::refresh(PlayLayer* layer) {
        this->setVisible(enabled(Opt::Hud));
        if (!enabled(Opt::Hud)) return;

        // Обновляем 10 раз в секунду реального времени, независимо от спидхака
        auto now = std::chrono::steady_clock::now();
        if (now - m_last < std::chrono::milliseconds(100)) return;
        m_last = now;

        auto& s = session();
        std::string lines;
        auto add = [&lines](std::string const& line) {
            if (!lines.empty()) lines += '\n';
            lines += line;
        };

        if (enabled(Opt::HudFps)) add(fmt::format("FPS {:.0f}", s.fps));
        if (enabled(Opt::HudCps)) {
            int cps = s.cps();
            s.maxCps = std::max(s.maxCps, cps);
            add(fmt::format("CPS {} / {}", cps, s.maxCps));
        }
        if (enabled(Opt::HudProgress) && !layer->m_isPlatformer) {
            add(fmt::format("{:.{}f}%", layer->getCurrentPercent(), choice(Opt::PercentDecimals)));
        }
        if (enabled(Opt::HudTime)) {
            int minutes = static_cast<int>(s.attemptTime) / 60;
            add(fmt::format("Время {}:{:04.1f}", minutes, s.attemptTime - minutes * 60));
        }
        if (enabled(Opt::HudAttempt)) add(fmt::format("Попытка {}", layer->m_attempts));
        if (enabled(Opt::HudJumps)) add(fmt::format("Нажатий {}", s.jumps));
        if (enabled(Opt::HudNoclip) && enabled(Opt::Noclip)) {
            add(fmt::format("Точность {:.2f}%", s.accuracy()));
            add(fmt::format("Касаний {}", s.noclipHits));
        }
        if (enabled(Opt::HudClock)) {
            std::time_t t = std::time(nullptr);
            if (auto local = std::localtime(&t)) {
                add(fmt::format("{:02}:{:02}", local->tm_hour, local->tm_min));
            }
        }

        // раскладка по выбранному углу
        int corner = choice(Opt::HudCorner);
        bool right = corner == 1 || corner == 3;
        bool bottom = corner >= 2;
        float scale = value(Opt::HudScale);
        auto opacity = static_cast<GLubyte>(value(Opt::HudOpacity) * 2.55f);
        auto win = CCDirector::get()->getWinSize();

        float x = right ? win.width - 5.f : 5.f;
        float y = bottom ? 5.f : win.height - 5.f;
        CCPoint anchor { right ? 1.f : 0.f, bottom ? 0.f : 1.f };

        m_dot->clear();
        bool showStatus = enabled(Opt::HudStatus);
        m_status->setVisible(showStatus);

        if (showStatus) {
            bool dirty = s.tainted || cheatsActive();
            auto tint = dirty ? color::Danger : color::Safe;
            m_status->setText(dirty ? "читы: прогресс не сохранится" : "чисто");
            m_status->setColor(color::Text);
            m_status->setOpacity(opacity);
            m_status->setScale(.3f * scale);
            m_status->setAnchorPoint(anchor);

            float dotSpace = 11.f * scale;
            m_status->setPosition({ right ? x - dotSpace : x + dotSpace, y });
            float height = m_status->getScaledContentSize().height;
            float centerY = bottom ? y + height / 2.f : y - height / 2.f;
            float centerX = right ? x - 4.f * scale : x + 4.f * scale;
            m_dot->drawDot({ centerX, centerY }, 3.f * scale, toF(tint));

            y += (bottom ? 1.f : -1.f) * (height + 1.f);
        }

        m_text->setText(std::move(lines));
        m_text->setAlignment(right ? Label::Alignment::Right : Label::Alignment::Left);
        m_text->setScale(.34f * scale);
        m_text->setOpacity(opacity);
        m_text->setAnchorPoint(anchor);
        m_text->setPosition({ x, y });
    }
}
