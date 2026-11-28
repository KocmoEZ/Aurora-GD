// Попытка, ноуклип, безопасный режим, стартпозы, HUD, скорость.
#include <Geode/Geode.hpp>
#include <Geode/modify/CCScheduler.hpp>
#include <Geode/modify/GJBaseGameLayer.hpp>
#include <Geode/modify/GJGameLevel.hpp>
#include <Geode/modify/PlayLayer.hpp>

#include <algorithm>

#include "../Config.hpp"
#include "../Session.hpp"
#include "../ui/Draw.hpp"
#include "../ui/Hud.hpp"
#include "Gameplay.hpp"

using namespace geode::prelude;
using namespace aurora;

namespace {
    constexpr int START_POS_ID = 31;
    constexpr int RESPAWN_ACTION_TAG = 16;

    // Прячет узел, пока опция включена, и возвращает прежнюю видимость после
    struct Hider {
        bool active = false;
        bool previous = true;

        void apply(CCNode* node, bool hide) {
            if (!node) return;
            if (hide) {
                if (!active) {
                    active = true;
                    previous = node->isVisible();
                }
                node->setVisible(false);
            }
            else if (active) {
                active = false;
                node->setVisible(previous);
            }
        }
    };
}

class $modify(AuroraPlayLayer, PlayLayer) {
    struct Fields {
        std::vector<StartPosObject*> startPositions;
        bool startPositionsSorted = false;\n        bool smartStartApplied = false;

        bool forcedTestMode = false;
        bool savedTestMode = false;

        ui::Hud* hud = nullptr;
        CCLayerColor* flash = nullptr;
        CCMenu* startMenu = nullptr;
        Label* startLabel = nullptr;

        Hider attempts;
        Hider progress;
        Hider percent;
        Hider pauseSprite;

        bool clickerHeld = false;
        float clickerTimer = 0.f;
        bool hitboxesShown = false;
    };

    bool init(GJGameLevel* level, bool dontCreateObjects) {
        session().resetAttempt();
        session().tainted = false;
        return PlayLayer::init(level, dontCreateObjects);
    }

    void addObject(GameObject* object) {
        PlayLayer::addObject(object);
        if (object && object->m_objectID == START_POS_ID) {
            m_fields->startPositions.push_back(static_cast<StartPosObject*>(object));
            m_fields->startPositionsSorted = false;
        }
    }

    void startGame() {
        PlayLayer::startGame();

        // Смарт-стартпоз запоминает X выбранного объекта отдельно для каждого уровня.
        // Восстанавливаем его только после того, как игра создала список объектов.
        if (enabled(Opt::SmartStartPos) && !m_fields->smartStartApplied && m_level
            && m_level->m_levelID > 0 && !m_fields->startPositions.empty()) {
            m_fields->smartStartApplied = true;
            auto key = fmt::format("smart-startpos-{}", m_level->m_levelID);
            float savedX = Mod::get()->getSavedValue<float>(key, -1.f);
            if (savedX >= 0.f) {
                auto nearest = *std::min_element(
                    m_fields->startPositions.begin(), m_fields->startPositions.end(),
                    [savedX](StartPosObject* a, StartPosObject* b) {
                        return std::abs(a->getPositionX() - savedX) < std::abs(b->getPositionX() - savedX);
                    }
                );
                if (nearest) {
                    if (m_startPosObject != nearest) {
                        nearest->retain();
                        if (m_startPosObject) m_startPosObject->release();
                        m_startPosObject = nearest;
                    }
                    m_isTestMode = true;
                    this->resetLevelFromStart();
                    this->updateVisibility(0.f);
                    this->updateTestModeLabel();
                }
            }
        }

        if (enabled(Opt::AutoPractice) && !m_isPracticeMode) {
            this->togglePracticeMode(true);
        }
    }

    // ---- Безопасный режим ----

    void forceTestMode() {
        if (m_fields->forcedTestMode) return;
        m_fields->forcedTestMode = true;
        m_fields->savedTestMode = m_isTestMode;
        m_isTestMode = true;
    }

    void restoreTestMode() {
        if (!m_fields->forcedTestMode) return;
        m_fields->forcedTestMode = false;
        m_isTestMode = m_fields->savedTestMode;
    }

    void levelComplete() {
        if (cheatsActive()) session().tainted = true;
        // Остаётся включённым до перезапуска: окно результатов тоже читает флаг
        if (session().tainted) this->forceTestMode();
        PlayLayer::levelComplete();
    }

    void resetLevel() {
        this->releaseClicker();
        this->restoreTestMode();
        PlayLayer::resetLevel();
        session().resetAttempt();

        // Пометка снимается только при перезапуске с самого начала
        if (!m_checkpointArray || m_checkpointArray->count() == 0) {
            session().tainted = cheatsActive();
        }
    }

    // ---- Ноуклип и смерть ----

    void destroyPlayer(PlayerObject* player, GameObject* object) {
        // Служебный объект античита проверяется игрой в начале уровня
        if (object && object == m_anticheatSpike) {
            return PlayLayer::destroyPlayer(player, object);
        }

        if (enabled(Opt::Noclip)) {
            int target = choice(Opt::NoclipTarget);
            bool second = player == m_player2;
            if (target == 0 || (target == 1 && !second) || (target == 2 && second)) {
                session().tainted = true;
                session().hitThisFrame = true;
                return;
            }
        }

        if (cheatsActive()) session().tainted = true;

        bool wasTestMode = m_isTestMode;
        if (session().tainted) m_isTestMode = true;
        PlayLayer::destroyPlayer(player, object);
        m_isTestMode = wasTestMode;

        // Игра планирует респавн действием с тегом 16, заменяем его своим
        if (enabled(Opt::FastRespawn) && this->getActionByTag(RESPAWN_ACTION_TAG)) {
            this->stopActionByTag(RESPAWN_ACTION_TAG);
            auto sequence = CCSequence::create(
                CCDelayTime::create(value(Opt::RespawnDelay)),
                CCCallFunc::create(this, callfunc_selector(PlayLayer::delayedResetLevel)),
                nullptr
            );
            sequence->setTag(RESPAWN_ACTION_TAG);
            this->runAction(sequence);
        }
    }

    void showNewBest(bool newReward, int orbs, int diamonds, bool demonKey, bool noRetry, bool noTitle) {
        if (enabled(Opt::NoNewBest)) return;
        PlayLayer::showNewBest(newReward, orbs, diamonds, demonKey, noRetry, noTitle);
    }

    void updateProgressbar() {
        PlayLayer::updateProgressbar();
        if (enabled(Opt::AccuratePercent) && m_percentageLabel && !m_isPlatformer) {
            auto text = fmt::format("{:.{}f}%", this->getCurrentPercent(), choice(Opt::PercentDecimals));
            m_percentageLabel->setString(text.c_str());
        }
    }

    // ---- Хитбоксы ----

    bool shouldDrawHitboxTrail() {
        if (enabled(Opt::Hitboxes) && enabled(Opt::HitboxTrail)) return true;
        return PlayLayer::shouldDrawHitboxTrail();
    }

    bool shouldRecordHitboxTrail() {
        if (enabled(Opt::Hitboxes) && enabled(Opt::HitboxTrail)) return true;
        return PlayLayer::shouldRecordHitboxTrail();
    }

    void updateHitboxes() {
        if (!m_debugDrawNode) return;
        if (enabled(Opt::Hitboxes)) {
            bool previous = m_isDebugDrawEnabled;
            m_isDebugDrawEnabled = true;
            m_debugDrawNode->setVisible(true);
            this->updateDebugDraw();
            m_isDebugDrawEnabled = previous;
            m_fields->hitboxesShown = true;
        }
        else if (m_fields->hitboxesShown) {
            m_fields->hitboxesShown = false;
            m_debugDrawNode->clear();
            this->updateDebugDrawSettings();
        }
    }

    // ---- Автокликер ----

    void releaseClicker() {
        if (!m_fields->clickerHeld) return;
        m_fields->clickerHeld = false;
        this->handleButton(false, static_cast<int>(PlayerButton::Jump), true);
    }

    void updateClicker(float dt) {
        bool active = enabled(Opt::AutoClicker) && !m_hasCompletedLevel
            && m_player1 && !m_player1->m_isDead;
        if (!active) {
            this->releaseClicker();
            m_fields->clickerTimer = 0.f;
            return;
        }

        float halfPeriod = .5f / value(Opt::ClickRate);
        m_fields->clickerTimer += dt;
        if (m_fields->clickerTimer < halfPeriod) return;

        // не больше одного переключения за кадр
        m_fields->clickerTimer = std::fmod(m_fields->clickerTimer, halfPeriod);
        m_fields->clickerHeld = !m_fields->clickerHeld;
        this->handleButton(m_fields->clickerHeld, static_cast<int>(PlayerButton::Jump), true);
    }

    // ---- Стартпозы ----

    void switchStartPosition(int direction) {
        auto& list = m_fields->startPositions;
        if (!enabled(Opt::StartPos) || list.empty() || m_hasCompletedLevel) return;

        if (!m_fields->startPositionsSorted) {
            std::stable_sort(list.begin(), list.end(), [](StartPosObject* a, StartPosObject* b) {
                return a->getPositionX() < b->getPositionX();
            });
            m_fields->startPositionsSorted = true;
        }

        auto found = std::find(list.begin(), list.end(), m_startPosObject);
        int index = found == list.end() ? -1 : static_cast<int>(found - list.begin());

        // -1 означает начало уровня
        int count = static_cast<int>(list.size());
        index += direction;
        if (index < -1) index = count - 1;
        if (index >= count) index = -1;

        this->releaseClicker();
        this->restoreTestMode();

        StartPosObject* target = index < 0 ? nullptr : list[index];
        if (target != m_startPosObject) {
            if (target) target->retain();
            if (m_startPosObject) m_startPosObject->release();
            m_startPosObject = target;
        }
        // Со стартпоза игра сама не сохраняет прогресс
        m_isTestMode = target != nullptr;

        if (enabled(Opt::SmartStartPos) && m_level && m_level->m_levelID > 0) {
            auto key = fmt::format("smart-startpos-{}", m_level->m_levelID);
            Mod::get()->setSavedValue<float>(key, target ? target->getPositionX() : -1.f);
            (void) Mod::get()->saveData();
        }

        this->resetLevelFromStart();
        this->updateVisibility(0.f);
        this->updateTestModeLabel();
        this->startMusic();

        ui::toast(index < 0
            ? std::string("Начало уровня")
            : fmt::format("Стартпоз {} из {}", index + 1, count));
    }

    void createStartMenu() {
        auto win = CCDirector::get()->getWinSize();
        auto menu = CCMenu::create();
        menu->setID("startpos-menu"_spr);
        menu->setPosition({ win.width / 2.f, 16.f });

        auto arrow = [this, menu](char const* glyph, float x, int direction) {
            auto sprite = ui::panel({ 26.f, 22.f }, 7.f, ui::color::Sidebar);
            auto caption = ui::label(glyph, font::title(), .5f, ui::theme().accent);
            caption->setPosition({ 13.f, 11.f });
            sprite->addChild(caption);

            auto item = CCMenuItemExt::createSpriteExtra(sprite, [this, direction](auto) {
                this->switchStartPosition(direction);
            });
            item->setPosition({ x, 0.f });
            menu->addChild(item);
        };
        arrow("‹", -26.f, -1);
        arrow("›", 26.f, 1);

        m_uiLayer->addChild(menu, 20);
        m_fields->startMenu = menu;
    }

    // ---- Кадр ----

    void postUpdate(float dt) {
        PlayLayer::postUpdate(dt);

        auto& s = session();
        if (cheatsActive()) s.tainted = true;

        bool alive = m_player1 && !m_player1->m_isDead;
        if (alive && !m_hasCompletedLevel) {
            s.attemptTime += dt;
            if (enabled(Opt::Noclip)) {
                ++s.frames;
                if (s.hitThisFrame) {
                    ++s.hitFrames;
                    if (!s.wasHit) ++s.noclipHits;
                }
            }
        }

        this->updateClicker(dt);
        this->updateHitboxes();

        if (m_uiLayer) {
            if (!m_fields->hud) {
                m_fields->hud = ui::Hud::create();
                m_fields->hud->setID("hud"_spr);
                m_uiLayer->addChild(m_fields->hud, 30);
            }
            m_fields->hud->refresh(this);

            if (!m_fields->flash) {
                m_fields->flash = CCLayerColor::create({ 255, 45, 70, 0 });
                m_uiLayer->addChild(m_fields->flash, -1);
            }
            auto flash = m_fields->flash;
            int opacity = flash->getOpacity();
            if (s.hitThisFrame && enabled(Opt::NoclipFlash)) opacity = 70;
            else opacity = std::max(0, opacity - static_cast<int>(dt * 350.f) - 1);
            flash->setOpacity(static_cast<GLubyte>(opacity));

            bool wantMenu = enabled(Opt::StartPos) && !m_fields->startPositions.empty();
            if (wantMenu && !m_fields->startMenu) this->createStartMenu();
            if (m_fields->startMenu) m_fields->startMenu->setVisible(wantMenu);

            if (auto pause = m_uiLayer->m_pauseBtn) {
                m_fields->pauseSprite.apply(pause->getNormalImage(), enabled(Opt::HidePauseButton));
            }
        }

        s.wasHit = s.hitThisFrame;
        s.hitThisFrame = false;

        m_fields->attempts.apply(m_attemptLabel, enabled(Opt::HideAttempts));
        m_fields->progress.apply(m_progressBar, enabled(Opt::HideProgress));
        m_fields->percent.apply(m_percentageLabel, enabled(Opt::HideProgress));
    }
};

namespace aurora {
    void switchStartPosition(int direction) {
        auto layer = PlayLayer::get();
        if (!layer || layer->m_isPaused) return;
        static_cast<AuroraPlayLayer*>(layer)->switchStartPosition(direction);
    }
}

class $modify(AuroraBaseLayer, GJBaseGameLayer) {
    void handleButton(bool down, int button, bool isPlayer1) {
        GJBaseGameLayer::handleButton(down, button, isPlayer1);
        if (down && button == static_cast<int>(PlayerButton::Jump) && PlayLayer::get() == static_cast<GJBaseGameLayer*>(this)) {
            ++session().jumps;
            session().clicks.push_back(Session::Clock::now());
            session().cps();  // выбрасывает старые записи
        }
    }
};

// Второй рубеж безопасного режима: запись рекордов во время «грязной» попытки
class $modify(AuroraLevel, GJGameLevel) {
    void savePercentage(int percent, bool isPracticeMode, int clicks, int attempts, bool isChkValid) {
        if (PlayLayer::get() && session().tainted) return;
        GJGameLevel::savePercentage(percent, isPracticeMode, clicks, attempts, isChkValid);
    }

    void saveNewScore(int newValue, int type, int ticks, int clicks, int coins, std::string inputs, bool save) {
        if (PlayLayer::get() && session().tainted) return;
        GJGameLevel::saveNewScore(newValue, type, ticks, clicks, coins, std::move(inputs), save);
    }
};

class $modify(AuroraScheduler, CCScheduler) {
    void update(float dt) {
        // реальные кадры в секунду
        static int frames = 0;
        static auto since = Session::Clock::now();
        ++frames;
        auto now = Session::Clock::now();
        float elapsed = std::chrono::duration<float>(now - since).count();
        if (elapsed >= .5f) {
            session().fps = frames / elapsed;
            frames = 0;
            since = now;
        }

        float speed = currentSpeed();

        static float appliedPitch = 1.f;
        float pitch = enabled(Opt::SpeedAudio) ? speed : 1.f;
        // пока звук ускорен, переустанавливаем каждый кадр: игра может его сбросить
        if (pitch != 1.f || appliedPitch != 1.f) {
            auto audio = FMODAudioEngine::get();
            if (audio && audio->m_system) {
                FMOD::ChannelGroup* master = nullptr;
                if (audio->m_system->getMasterChannelGroup(&master) == FMOD_OK && master) {
                    master->setPitch(pitch);
                    appliedPitch = pitch;
                }
            }
        }

        CCScheduler::update(dt * speed);
    }
};
