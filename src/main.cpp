#include <Geode/Geode.hpp>
#include <Geode/modify/PlayerObject.hpp>

#include <algorithm>
#include <cmath>
#include <deque>

using namespace geode::prelude;

namespace {
    struct PendingInput {
        bool down;
        float dueTime;
    };

    constexpr float kMaxDelaySeconds = 0.100f;

    bool g_forwardingInput = false;

    float clampFinite(float value, float low, float high, float fallback) {
        if (!std::isfinite(value))
            return fallback;
        return std::clamp(value, low, high);
    }

    float selectedProfileMultiplier() {
        auto profile = Mod::get()->getSettingValue<std::string>("profile");
        if (profile == "Easy") return 1.0f;
        if (profile == "Advanced") return 2.0f;
        return 1.35f; // Balanced
    }
}

class $modify(SpamHelperPlayer, PlayerObject) {
    struct Fields {
        std::deque<PendingInput> pending;
        bool physicalDown = false;
        bool outputDown = false;
        float clock = 0.0f;
    };

    float effectiveDelay(bool isRelease) const {
        auto* mod = Mod::get();
        if (!mod->getSettingValue<bool>("enabled") ||
            !mod->getSettingValue<bool>("wave-assist") ||
            !m_isDart) {
            return 0.0f;
        }

        if (isRelease && !mod->getSettingValue<bool>("release-control"))
            return 0.0f;

        float delayMs = static_cast<float>(mod->getSettingValue<double>("input-delay"));
        float precision = static_cast<float>(mod->getSettingValue<double>("input-precision"));
        float multiplier = static_cast<float>(mod->getSettingValue<double>("spam-multiplier"));

        // Profiles provide a stable baseline. The multiplier changes responsiveness,
        // not the number of generated taps.
        multiplier *= selectedProfileMultiplier();
        multiplier = clampFinite(multiplier, 0.5f, 5.0f, 1.0f);
        precision = clampFinite(precision, 0.0f, 30.0f, 0.0f);
        delayMs = clampFinite(delayMs, 0.0f, 100.0f, 0.0f);

        const float precisionMs = precision / multiplier;
        return std::clamp((delayMs + precisionMs) / 1000.0f, 0.0f, kMaxDelaySeconds);
    }

    void enqueueOrForward(bool down) {
        const float delay = effectiveDelay(!down);
        if (delay <= 0.0f) {
            m_fields->pending.clear();
            forwardInput(down);
            return;
        }

        // Preserve every physical edge and its order. Duplicate states are ignored;
        // no extra press/release edges are ever manufactured.
        const bool lastQueuedState = m_fields->pending.empty()
            ? m_fields->outputDown
            : m_fields->pending.back().down;
        if (lastQueuedState == down)
            return;

        m_fields->pending.push_back({down, m_fields->clock + delay});
    }

    void forwardInput(bool down) {
        if (m_fields->outputDown == down)
            return;

        g_forwardingInput = true;
        if (down)
            PlayerObject::pushButton(PlayerButton::Jump);
        else
            PlayerObject::releaseButton(PlayerButton::Jump);
        g_forwardingInput = false;

        m_fields->outputDown = down;
    }

    bool pushButton(PlayerButton button) {
        if (button != PlayerButton::Jump || g_forwardingInput ||
            !Mod::get()->getSettingValue<bool>("enabled") ||
            !Mod::get()->getSettingValue<bool>("wave-assist") ||
            !m_isDart) {
            return PlayerObject::pushButton(button);
        }

        m_fields->physicalDown = true;
        enqueueOrForward(true);
        return true;
    }

    bool releaseButton(PlayerButton button) {
        if (button != PlayerButton::Jump || g_forwardingInput ||
            !Mod::get()->getSettingValue<bool>("enabled") ||
            !Mod::get()->getSettingValue<bool>("wave-assist") ||
            !m_isDart) {
            return PlayerObject::releaseButton(button);
        }

        m_fields->physicalDown = false;
        enqueueOrForward(false);
        return true;
    }

    void releaseAllButtons() {
        PlayerObject::releaseAllButtons();
        if (!g_forwardingInput) {
            m_fields->pending.clear();
            m_fields->physicalDown = false;
            m_fields->outputDown = false;
        }
    }

    void update(float dt) {
        PlayerObject::update(dt);

        if (!std::isfinite(dt) || dt <= 0.0f)
            return;

        m_fields->clock += dt;

        if (!Mod::get()->getSettingValue<bool>("enabled") ||
            !Mod::get()->getSettingValue<bool>("wave-assist") ||
            !m_isDart) {
            m_fields->pending.clear();
            // If the assist was disabled while holding, leave the game input
            // in the same state as the physical input.
            if (m_fields->outputDown != m_fields->physicalDown)
                forwardInput(m_fields->physicalDown);
            return;
        }

        while (!m_fields->pending.empty() &&
               m_fields->pending.front().dueTime <= m_fields->clock) {
            const bool down = m_fields->pending.front().down;
            m_fields->pending.pop_front();
            forwardInput(down);
        }
    }
};

$on_mod(Loaded) {
    log::info("Wave Spam Booster loaded: physical-input timing assist only");
}
