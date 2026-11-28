#include "MenuPopup.hpp"
#include "Draw.hpp"
#include "../Session.hpp"

#include <algorithm>
#include <cmath>

using namespace geode::prelude;

namespace aurora::ui {
    namespace {
        constexpr float WIDTH = 420.f;
        constexpr float HEIGHT = 272.f;
        constexpr float SIDEBAR = 108.f;
        constexpr float LIST_X = 122.f;
        constexpr float LIST_Y = 30.f;
        constexpr float LIST_W = 288.f;
        constexpr float LIST_H = 196.f;
        constexpr float ROW_H = 34.f;
        constexpr float GAP = 4.f;

        constexpr std::array<char const*, static_cast<size_t>(Category::Count)> CATEGORY_NAMES = {
            "Игрок", "Уровень", "Визуал", "Скорость", "Инфо-панель", "Меню", "Избранное", "О моде"
        };

        MenuPopup* s_instance = nullptr;
        Category s_category = Category::Player;

        // Нижний регистр для латиницы и кириллицы в UTF-8
        std::string lowercase(std::string_view input) {
            std::string out;
            out.reserve(input.size());
            for (size_t i = 0; i < input.size(); ++i) {
                auto c = static_cast<unsigned char>(input[i]);
                if (c < 0x80) {
                    out += static_cast<char>(c >= 'A' && c <= 'Z' ? c + 32 : c);
                    continue;
                }
                if (c == 0xD0 && i + 1 < input.size()) {
                    auto d = static_cast<unsigned char>(input[i + 1]);
                    if (d >= 0x90 && d <= 0x9F) {        // А..П
                        out += static_cast<char>(0xD0);
                        out += static_cast<char>(d + 0x20);
                        ++i;
                        continue;
                    }
                    if (d >= 0xA0 && d <= 0xAF) {        // Р..Я
                        out += static_cast<char>(0xD1);
                        out += static_cast<char>(d - 0x20);
                        ++i;
                        continue;
                    }
                    if (d == 0x81) {                     // Ё
                        out += static_cast<char>(0xD1);
                        out += static_cast<char>(0x91);
                        ++i;
                        continue;
                    }
                }
                out += static_cast<char>(c);
            }
            return out;
        }

        // Кнопка из любого узла. Меню создаётся под неё, чтобы позиции были локальными.
        CCMenuItemSpriteExtra* button(CCNode* parent, CCNode* sprite, CCPoint position, geode::Function<void()> callback) {
            auto item = CCMenuItemExt::createSpriteExtra(
                sprite,
                [callback = std::move(callback)](CCMenuItemSpriteExtra*) mutable { callback(); }
            );
            item->m_scaleMultiplier = sprite->getContentSize().width > 100.f ? 1.02f : 1.15f;

            auto menu = CCMenu::createWithItem(item);
            menu->setPosition({ 0.f, 0.f });
            item->setPosition(position);
            parent->addChild(menu, 2);
            return item;
        }

        CCNode* chip(std::string const& text, CCSize size, ccColor3B background, ccColor3B foreground) {
            auto node = panel(size, 6.f, background);
            // значки ‹ › × крупнее обычных подписей
            float scale = text.size() <= 3 ? .55f : .34f;
            auto caption = label(text, font::bold(), scale, foreground);
            caption->setLimitLabelWidth(size.width - 6.f, scale, .1f);
            caption->setPosition(size / 2.f);
            node->addChild(caption);
            return node;
        }
    }

    MenuPopup* MenuPopup::create() {
        auto result = new MenuPopup();
        if (result->setup()) {
            result->autorelease();
            return result;
        }
        delete result;
        return nullptr;
    }

    MenuPopup::~MenuPopup() {
        if (s_instance == this) s_instance = nullptr;
    }

    void MenuPopup::open() {
        if (s_instance) return;
        if (auto popup = MenuPopup::create()) {
            s_instance = popup;
            popup->show();
        }
    }

    void MenuPopup::toggleOpen() {
        if (s_instance) {
            s_instance->onClose(nullptr);
            return;
        }
        // На уровне сначала ставим паузу, чтобы не умереть с открытым меню
        if (auto layer = PlayLayer::get()) {
            if (!layer->m_isPaused && !layer->m_hasCompletedLevel) {
                layer->pauseGame(false);
            }
        }
        MenuPopup::open();
    }

    void MenuPopup::refreshIfOpen() {
        if (s_instance) s_instance->refreshValues();
    }

    void MenuPopup::onClose(CCObject* sender) {
        if (s_instance == this) s_instance = nullptr;
        // Сохраняем сразу, а не только при выходе из игры
        (void) Mod::get()->saveData();
        Popup::onClose(sender);
    }

    bool MenuPopup::setup() {
        if (!Popup::init(WIDTH, HEIGHT)) return false;
        this->setScale(value(Opt::MenuScale));

        // Убираем стандартное оформление GD
        m_bgSprite->setVisible(false);
        m_closeBtn->setVisible(false);

        auto background = CCDrawNode::create();
        roundedRect(background, { -1.f, -1.f, WIDTH + 2.f, HEIGHT + 2.f }, 13.f, color::Border);
        roundedRect(background, { 0.f, 0.f, WIDTH, HEIGHT }, 12.f, color::Window);
        roundedRect(background, { 6.f, 6.f, SIDEBAR, HEIGHT - 12.f }, 9.f, color::Sidebar);
        m_mainLayer->addChild(background);

        m_aurora = CCDrawNode::create();
        m_mainLayer->addChild(m_aurora, 1);

        this->buildSidebar();
        this->buildHeader();

        m_scroll = ScrollLayer::create(CCSize { LIST_W, LIST_H });
        // ScrollLayer использует центральную точку привязки (anchor = 0.5, 0.5).
        // LIST_X и LIST_Y задают левый нижний угол области списка, поэтому
        // переводим их в координаты центра, иначе список смещается влево и вниз.
        m_scroll->setPosition({ LIST_X + LIST_W / 2.f, LIST_Y + LIST_H / 2.f });
        m_mainLayer->addChild(m_scroll, 2);

        m_statusDot = CCDrawNode::create();
        m_mainLayer->addChild(m_statusDot, 1);

        m_status = label("", font::text(), .28f, color::Muted);
        m_status->setAnchorPoint({ 0.f, .5f });
        m_status->setPosition({ LIST_X + 12.f, 17.f });
        m_mainLayer->addChild(m_status, 1);

        this->buildList();
        this->updateStatus();
        // Плавное появление через масштаб: CCLayer не поддерживает setOpacity.
        m_mainLayer->setScale(.96f);
        m_mainLayer->runAction(CCEaseBackOut::create(
            CCScaleTo::create(.18f, 1.f)
        ));
        this->schedule(schedule_selector(MenuPopup::tick));
        this->tick(0.f);
        return true;
    }

    void MenuPopup::tick(float dt) {
        // Переливающаяся полоса под заголовком
        m_phase = std::fmod(m_phase + dt * .35f, 2.f);
        auto colors = theme();
        m_aurora->clear();

        constexpr int PARTS = 48;
        float part = LIST_W / PARTS;
        for (int i = 0; i < PARTS; ++i) {
            float t = std::fmod(static_cast<float>(i) / PARTS + m_phase, 2.f);
            float blend = t <= 1.f ? t : 2.f - t;
            roundedRect(
                m_aurora,
                { LIST_X + i * part, LIST_Y + LIST_H + 5.f, part + .3f, 1.5f },
                0.f,
                mix(colors.accent, colors.accentSecond, blend)
            );
        }
    }

    void MenuPopup::buildSidebar() {
        auto colors = theme();
        float center = 6.f + SIDEBAR / 2.f;

        auto logo = label("AURORA", font::title(), .5f, colors.accent);
        logo->setLimitLabelWidth(SIDEBAR - 18.f, .5f, .1f);
        logo->setPosition({ center, HEIGHT - 24.f });
        m_mainLayer->addChild(logo, 1);

        auto version = label("menu · 1.0", font::mono(), .27f, color::Muted);
        version->setPosition({ center, HEIGHT - 39.f });
        m_mainLayer->addChild(version, 1);

        float y = HEIGHT - 62.f;
        for (size_t i = 0; i < CATEGORY_NAMES.size(); ++i) {
            auto category = static_cast<Category>(i);
            CCSize size { SIDEBAR - 12.f, 25.f };

            auto sprite = CCNode::create();
            sprite->setContentSize(size);
            sprite->setAnchorPoint({ .5f, .5f });

            auto highlight = CCDrawNode::create();
            sprite->addChild(highlight);
            m_tabs.emplace_back(category, highlight);

            auto caption = label(CATEGORY_NAMES[i], font::bold(), .37f, color::Text);
            caption->setAnchorPoint({ 0.f, .5f });
            caption->setLimitLabelWidth(size.width - 20.f, .37f, .1f);
            caption->setPosition({ 14.f, size.height / 2.f });
            sprite->addChild(caption, 1);

            button(m_mainLayer, sprite, { center, y }, [this, category] {
                s_category = category;
                m_query.clear();
                m_search->setString("");
                this->buildList();
            });
            y -= 22.f;
        }

        auto hint = label("Создатель: KocmoEZ", font::text(), .24f, color::Muted);
        hint->setLimitLabelWidth(SIDEBAR - 12.f, .24f, .1f);
        hint->setPosition({ center, 18.f });
        m_mainLayer->addChild(hint, 1);
    }

    void MenuPopup::buildHeader() {
        m_heading = label("", font::title(), .5f, color::Text);
        m_heading->setAnchorPoint({ 0.f, .5f });
        m_heading->setPosition({ LIST_X + 2.f, HEIGHT - 24.f });
        m_mainLayer->addChild(m_heading, 1);

        m_search = TextInput::create(116.f, "Поиск", font::text());
        m_search->setCommonFilter(CommonFilter::Text);
        m_search->setMaxCharCount(24);
        m_search->setScale(.75f);
        m_search->setPosition({ WIDTH - 83.f, HEIGHT - 24.f });
        m_search->setCallback([this](std::string const& text) {
            m_query = lowercase(text);
            this->buildList();
        });
        m_mainLayer->addChild(m_search, 3);

        auto close = chip("×", { 22.f, 22.f }, color::Control, color::Text);
        button(m_mainLayer, close, { WIDTH - 21.f, HEIGHT - 24.f }, [this] {
            this->onClose(nullptr);
        });
    }

    void MenuPopup::buildList() {
        auto colors = theme();
        bool searching = !m_query.empty();

        for (auto& [category, highlight] : m_tabs) {
            highlight->clear();
            if (!searching && category == s_category) {
                roundedRect(highlight, { 0.f, 0.f, SIDEBAR - 12.f, 25.f }, 7.f, color::Control);
                roundedRect(highlight, { 5.f, 6.f, 3.f, 13.f }, 1.5f, colors.accent);
            }
        }

        m_heading->setText(searching ? "Поиск" : CATEGORY_NAMES[static_cast<size_t>(s_category)]);
        m_heading->setLimitLabelWidth(150.f, .5f, .1f);

        std::vector<Option*> found;
        for (auto& o : options()) {
            bool matches = searching
                ? lowercase(o.name).find(m_query) != std::string::npos
                    || lowercase(o.hint).find(m_query) != std::string::npos
                : (s_category == Category::Favorites ? isFavorite(o.id) : o.category == s_category);
            if (matches) found.push_back(&o);
        }

        auto content = m_scroll->m_contentLayer;
        content->removeAllChildren();
        m_updaters.clear();

        float needed = found.size() * (ROW_H + GAP);
        float height = std::max(needed, LIST_H);
        content->setContentSize({ LIST_W, height });

        float y = height - ROW_H / 2.f;
        for (auto o : found) {
            auto row = this->buildRow(*o);
            row->setPosition({ LIST_W / 2.f, y });
            content->addChild(row);
            y -= ROW_H + GAP;
        }

        if (s_category == Category::About && !searching) {
            std::array<std::string, 5> lines = {
                "AURORA MENU", "Создатель: KocmoEZ",
                "Инструменты практики и визуальной настройки",
                "Горячие клавиши: настройки Geode",
                "Читы отключают сохранение прогресса"
            };
            float lineY = height / 2.f + 34.f;
            for (auto const& line : lines) {
                auto aboutLine = label(line, font::text(), .31f, color::Text);
                aboutLine->setLimitLabelWidth(LIST_W - 20.f, .31f, .1f);
                aboutLine->setPosition({ LIST_W / 2.f, lineY });
                content->addChild(aboutLine);
                lineY -= 18.f;
            }
        }

        if (found.empty() && s_category != Category::About) {
            auto empty = label("Ничего не найдено", font::text(), .38f, color::Muted);
            empty->setPosition({ LIST_W / 2.f, height / 2.f });
            content->addChild(empty);
        }

        m_scroll->scrollToTop();
        this->refreshValues();
    }

    CCNode* MenuPopup::buildRow(Option& o) {
        CCSize size { LIST_W, ROW_H };
        auto id = o.id;

        auto face = panel(size, 7.f, color::Card);

        float textWidth = (o.kind == Kind::Number || o.kind == Kind::Choice) ? 160.f : 200.f;

        auto name = label(o.name, font::bold(), .37f, color::Text);
        name->setAnchorPoint({ 0.f, .5f });
        name->setLimitLabelWidth(textWidth, .37f, .1f);
        name->setPosition({ 10.f, 22.f });
        face->addChild(name);

        if (o.cheat) {
            auto mark = CCDrawNode::create();
            mark->drawDot({ 15.f + name->getScaledContentSize().width, 22.f }, 2.f, toF(color::Danger));
            face->addChild(mark);
        }

        auto hint = label(o.hint, font::text(), .27f, color::Muted);
        hint->setAnchorPoint({ 0.f, .5f });
        hint->setLimitLabelWidth(textWidth, .27f, .1f);
        hint->setPosition({ 10.f, 10.f });
        face->addChild(hint);

        // Избранное сохраняется между запусками игры.
        auto star = chip(isFavorite(id) ? "★" : "☆", { 18.f, 18.f }, color::Window, theme().accent);
        button(face, star, { LIST_W - 122.f, ROW_H / 2.f }, [this, id] {
            setFavorite(id, !isFavorite(id));
            this->buildList();
        });

        if (o.kind == Kind::Toggle) {
            auto track = CCDrawNode::create();
            face->addChild(track);

            m_updaters.push_back([track, id] {
                bool on = enabled(id);
                float x = LIST_W - 44.f;
                track->clear();
                roundedRect(track, { x, 8.f, 34.f, 18.f }, 9.f, on ? theme().accent : color::Control);
                roundedRect(
                    track, { x + (on ? 18.f : 2.f), 10.f, 14.f, 14.f }, 7.f,
                    on ? color::Window : color::Muted
                );
            });

            // Переключается нажатием на всю строку
            auto wrapper = CCNode::create();
            wrapper->setContentSize(size);
            wrapper->setAnchorPoint({ .5f, .5f });
            button(wrapper, face, size / 2.f, [this, id] {
                toggle(id);
                this->refreshValues();
            });
            return wrapper;
        }

        if (o.kind == Kind::Action) {
            auto run = chip("Выполнить", { 66.f, 22.f }, theme().accent, color::Window);
            button(face, run, { LIST_W - 41.f, ROW_H / 2.f }, [this, id] {
                if (id == Opt::DisableCheats) {
                    disableCheats();
                    toast("Все читы выключены");
                    this->refreshValues();
                    return;
                }
                if (id == Opt::SaveProfile) {
                    int slot = static_cast<int>(value(Opt::ProfileSlot));
                    saveProfile(slot);
                    toast(fmt::format("Профиль {} сохранён", slot));
                    return;
                }
                if (id == Opt::LoadProfile) {
                    int slot = static_cast<int>(value(Opt::ProfileSlot));
                    loadProfile(slot);
                    toast(fmt::format("Профиль {} загружен", slot));
                    this->refreshValues();
                    return;
                }
                if (id == Opt::ExportConfig) {
                    toast(exportConfig() ? "JSON сохранён в папке Aurora Menu" : "Не удалось экспортировать JSON");
                    return;
                }
                if (id == Opt::ImportConfig) {
                    bool ok = importConfig();
                    toast(ok ? "Настройки импортированы" : "Файл не найден или повреждён");
                    this->refreshValues();
                    return;
                }
                resetAll();
                toast("Настройки сброшены");
                // тема могла измениться, поэтому пересоздаём окно
                queueInMainThread([] {
                    if (s_instance) s_instance->onClose(nullptr);
                    MenuPopup::open();
                });
            });
            return face;
        }

        auto field = panel({ 58.f, 20.f }, 5.f, color::Window);
        auto current = label("", font::mono(), .36f, theme().accent);
        current->setPosition({ 29.f, 10.f });
        field->addChild(current);

        m_updaters.push_back([current, id] {
            auto& option = aurora::option(id);
            std::string text = option.kind == Kind::Choice
                ? std::string(option.choices[choice(id)])
                : fmt::format("{:.{}f}{}", option.value, option.decimals, option.suffix);
            current->setText(std::move(text));
            current->setLimitLabelWidth(54.f, .36f, .1f);
        });

        auto step = [this, id](int direction) {
            auto& option = aurora::option(id);
            float next = option.value + option.step * direction;
            if (option.kind == Kind::Choice) {
                if (next > option.max + .5f) next = option.min;
                if (next < option.min - .5f) next = option.max;
            }
            setValue(id, next);
            if (id == Opt::Accent || id == Opt::ThemeCustom || id == Opt::ThemeRed || id == Opt::ThemeGreen || id == Opt::ThemeBlue || id == Opt::MenuScale) {
                queueInMainThread([] {
                    if (s_instance) s_instance->onClose(nullptr);
                    MenuPopup::open();
                });
                return;
            }
            this->refreshValues();
        };

        float y = ROW_H / 2.f;
        button(face, chip("‹", { 20.f, 22.f }, color::Control, color::Text), { LIST_W - 96.f, y }, [step] { step(-1); });
        // нажатие на значение возвращает значение по умолчанию
        button(face, field, { LIST_W - 55.f, y }, [this, id] {
            setValue(id, aurora::option(id).def);
            if (id == Opt::Accent || id == Opt::ThemeCustom || id == Opt::ThemeRed || id == Opt::ThemeGreen || id == Opt::ThemeBlue || id == Opt::MenuScale) {
                queueInMainThread([] {
                    if (s_instance) s_instance->onClose(nullptr);
                    MenuPopup::open();
                });
                return;
            }
            this->refreshValues();
        });
        button(face, chip("›", { 20.f, 22.f }, color::Control, color::Text), { LIST_W - 14.f, y }, [step] { step(1); });
        return face;
    }

    void MenuPopup::refreshValues() {
        for (auto& update : m_updaters) update();
        this->updateStatus();
    }

    void MenuPopup::updateStatus() {
        if (!m_status) return;

        bool tainted = PlayLayer::get() && session().tainted;
        bool dirty = tainted || cheatsActive();

        m_statusDot->clear();
        m_statusDot->drawDot({ LIST_X + 5.f, 17.f }, 3.f, toF(dirty ? color::Danger : color::Safe));

        m_status->setText(
            dirty ? "Безопасный режим: прогресс этой попытки не сохраняется"
                  : "Читы выключены · точка у функции отмечает чит"
        );
        m_status->setLimitLabelWidth(LIST_W - 16.f, .28f, .1f);
    }
}
