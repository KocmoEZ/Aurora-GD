// Визуальные переключатели и прыжки в воздухе.
#include <Geode/Geode.hpp>
#include <Geode/modify/GJBaseGameLayer.hpp>
#include <Geode/modify/HardStreak.hpp>
#include <Geode/modify/PlayerObject.hpp>

#include "../Config.hpp"

using namespace geode::prelude;
using namespace aurora;

namespace {
    bool inLevel(PlayerObject* player) {
        auto layer = PlayLayer::get();
        return layer && (player == layer->m_player1 || player == layer->m_player2);
    }

    bool isPlayLayer(GJBaseGameLayer* layer) {
        auto play = PlayLayer::get();
        return play && static_cast<GJBaseGameLayer*>(play) == layer;
    }
}

class $modify(AuroraEffectsPlayer, PlayerObject) {
    bool pushButton(PlayerButton button) {
        if (button == PlayerButton::Jump && enabled(Opt::AirJump) && inLevel(this)) {
            m_isOnGround = true;
        }
        return PlayerObject::pushButton(button);
    }

    void playDeathEffect() {
        if (enabled(Opt::NoDeathEffect) && inLevel(this)) return;
        PlayerObject::playDeathEffect();
    }

    void playSpawnEffect() {
        if (enabled(Opt::NoSpawnEffect) && inLevel(this)) return;
        PlayerObject::playSpawnEffect();
    }

    void activateStreak() {
        if (enabled(Opt::NoTrail) && inLevel(this)) return;
        PlayerObject::activateStreak();
    }

    void spawnCircle() {
        if (enabled(Opt::NoCircles) && inLevel(this)) return;
        PlayerObject::spawnCircle();
    }

    void spawnDualCircle() {
        if (enabled(Opt::NoCircles) && inLevel(this)) return;
        PlayerObject::spawnDualCircle();
    }

    void spawnPortalCircle(ccColor3B color, float startRadius) {
        if (enabled(Opt::NoCircles) && inLevel(this)) return;
        PlayerObject::spawnPortalCircle(color, startRadius);
    }

    void playSpiderDashEffect(CCPoint from, CCPoint to) {
        if (enabled(Opt::NoSpiderDash) && inLevel(this)) return;
        PlayerObject::playSpiderDashEffect(from, to);
    }
};

class $modify(AuroraStreak, HardStreak) {
    struct Fields {
        bool forcedSolid = false;
        bool savedSolid = false;
    };

    void updateStroke(float dt) {
        bool level = PlayLayer::get() != nullptr;

        if (level && enabled(Opt::SolidWaveTrail)) {
            if (!m_fields->forcedSolid) {
                m_fields->forcedSolid = true;
                m_fields->savedSolid = m_isSolid;
            }
            m_isSolid = true;
        }
        else if (m_fields->forcedSolid) {
            m_fields->forcedSolid = false;
            m_isSolid = m_fields->savedSolid;
        }

        HardStreak::updateStroke(dt);

        if (level && enabled(Opt::NoWaveTrail)) this->clear();
    }
};

class $modify(AuroraEffectsLayer, GJBaseGameLayer) {
    void shakeCamera(float duration, float strength, float interval) {
        if (enabled(Opt::NoShake) && isPlayLayer(this)) return;
        GJBaseGameLayer::shakeCamera(duration, strength, interval);
    }

    void toggleFlipped(bool flip, bool noEffects) {
        // отменяем только отражение; возврат в обычный вид пропускаем
        if (flip && enabled(Opt::NoMirror) && isPlayLayer(this)) return;
        GJBaseGameLayer::toggleFlipped(flip, noEffects);
    }

    void lightningFlash(CCPoint from, CCPoint to, ccColor3B color, float lineWidth, float duration, int displacement, bool flash, float opacity) {
        if (enabled(Opt::NoLightning) && isPlayLayer(this)) return;
        GJBaseGameLayer::lightningFlash(from, to, color, lineWidth, duration, displacement, flash, opacity);
    }
};
