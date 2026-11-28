#pragma once

#include <Geode/Geode.hpp>
#include <Geode/ui/ScrollLayer.hpp>
#include <Geode/ui/TextInput.hpp>

#include "../Config.hpp"

namespace aurora::ui {

    class MenuPopup : public geode::Popup {
    public:
        static MenuPopup* create();
        static void open();
        static void toggleOpen();
        static void refreshIfOpen();

        void onClose(cocos2d::CCObject* sender) override;

    protected:
        ~MenuPopup() override;

    private:
        bool setup();
        void buildSidebar();
        void buildHeader();
        void buildList();
        void refreshValues();
        void updateStatus();
        void tick(float);

        cocos2d::CCNode* buildRow(Option& option);

        geode::ScrollLayer* m_scroll = nullptr;
        geode::TextInput* m_search = nullptr;
        geode::Label* m_heading = nullptr;
        geode::Label* m_status = nullptr;
        cocos2d::CCDrawNode* m_statusDot = nullptr;
        cocos2d::CCDrawNode* m_aurora = nullptr;
        std::vector<std::pair<Category, cocos2d::CCDrawNode*>> m_tabs;
        std::vector<geode::Function<void()>> m_updaters;
        std::string m_query;
        float m_phase = 0.f;
        bool m_animating = false;
    };
}
