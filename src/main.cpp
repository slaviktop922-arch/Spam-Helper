#include <Geode/Geode.hpp>
#include <Geode/modify/PlayerObject.hpp>
#include <Geode/modify/PlayLayer.hpp>

#include <algorithm>
#include <chrono>
#include <cstdio>
#include <cstdint>
#include <deque>

using namespace geode::prelude;

namespace spam_booster {
    using Clock = std::chrono::steady_clock;

    std::deque<Clock::time_point> s_acceptedInputs;

    void trimInputs(Clock::time_point now = Clock::now()) {
        while (!s_acceptedInputs.empty() &&
               now - s_acceptedInputs.front() > std::chrono::seconds(1)) {
            s_acceptedInputs.pop_front();
        }
    }

    void resetInputs() {
        s_acceptedInputs.clear();
    }

    void recordAcceptedInput() {
        const auto now = Clock::now();
        trimInputs(now);
        s_acceptedInputs.push_back(now);
    }

    int getCurrentCPS() {
        trimInputs();
        return static_cast<int>(s_acceptedInputs.size());
    }

    int getMaxCPS() {
        const auto value = Mod::get()->getSettingValue<int64_t>("max-cps");
        return static_cast<int>(std::clamp<int64_t>(value, 1, 60));
    }

    bool isEnabled() {
        return Mod::get()->getSettingValue<bool>("enabled");
    }

    bool isWaveOnly() {
        return Mod::get()->getSettingValue<bool>("wave-only");
    }
}

// Controls the rate of accepted jump inputs per player.
// The limiter is intentionally opt-in and defaults to Wave Only.
class $modify(SpamBoosterPlayer, PlayerObject) {
    struct Fields {
        spam_booster::Clock::time_point m_lastAcceptedInput{};
        bool m_hasAcceptedInput = false;
    };

    bool pushButton(PlayerButton button) {
        if (button != PlayerButton::Jump) {
            return PlayerObject::pushButton(button);
        }

        const bool shouldLimit =
            spam_booster::isEnabled() &&
            (!spam_booster::isWaveOnly() || this->m_isDart);

        if (!shouldLimit) {
            m_fields->m_hasAcceptedInput = false;
            return PlayerObject::pushButton(button);
        }

        const auto now = spam_booster::Clock::now();
        const auto minInterval = std::chrono::milliseconds(
            1000 / spam_booster::getMaxCPS()
        );

        if (m_fields->m_hasAcceptedInput &&
            now - m_fields->m_lastAcceptedInput < minInterval) {
            return false;
        }

        const bool accepted = PlayerObject::pushButton(button);
        if (accepted) {
            m_fields->m_lastAcceptedInput = now;
            m_fields->m_hasAcceptedInput = true;
            spam_booster::recordAcceptedInput();
        }

        return accepted;
    }
};

// Small in-level HUD showing the accepted input rate over the last second.
class $modify(SpamBoosterPlayLayer, PlayLayer) {
    struct Fields {
        CCLabelBMFont* m_hud = nullptr;
        float m_refreshTimer = 0.f;
    };

    bool init(GJGameLevel* level, bool useReplay, bool dontCreateObjects) {
        if (!PlayLayer::init(level, useReplay, dontCreateObjects)) {
            return false;
        }

        spam_booster::resetInputs();

        if (!Mod::get()->getSettingValue<bool>("show-hud")) {
            return true;
        }

        const auto winSize = CCDirector::sharedDirector()->getWinSize();
        auto label = CCLabelBMFont::create("SPAM: 0 CPS", "bigFont.fnt");
        if (!label) {
            return true;
        }

        label->setAnchorPoint({0.f, 1.f});
        label->setPosition({12.f, winSize.height - 12.f});
        label->setScale(0.38f);
        label->setColor({180, 220, 255});
        this->addChild(label, 10000);
        m_fields->m_hud = label;
        return true;
    }

    void postUpdate(float dt) {
        PlayLayer::postUpdate(dt);

        auto* hud = m_fields->m_hud;
        if (!hud) {
            return;
        }

        m_fields->m_refreshTimer += dt;
        if (m_fields->m_refreshTimer < 0.10f) {
            return;
        }
        m_fields->m_refreshTimer = 0.f;

        char text[80];
        if (!spam_booster::isEnabled()) {
            std::snprintf(text, sizeof(text), "SPAM BOOSTER: OFF");
            hud->setColor({170, 170, 170});
        } else {
            std::snprintf(
                text,
                sizeof(text),
                "SPAM: %d CPS  /  MAX: %d",
                spam_booster::getCurrentCPS(),
                spam_booster::getMaxCPS()
            );
            hud->setColor({100, 255, 150});
        }
        hud->setString(text);
    }
};
