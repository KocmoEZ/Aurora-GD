#pragma once

#include <Geode/Geode.hpp>

namespace aurora::ui {

    // Инфо-панель поверх уровня
    class Hud : public cocos2d::CCNode {
    public:
        static Hud* create();
        void refresh(PlayLayer* layer);

    private:
        bool init() override;

        geode::Label* m_text = nullptr;
        cocos2d::CCDrawNode* m_dot = nullptr;
        geode::Label* m_status = nullptr;
        float m_sinceRefresh = 1.f;
        std::chrono::steady_clock::time_point m_last {};
    };
}
