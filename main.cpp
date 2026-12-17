#include <Geode/Geode.hpp>
#include <Geode/modify/PlayerObject.hpp>

#include <algorithm>
#include <cmath>

using namespace geode::prelude;

namespace {
    // The game calls these hooks on the main gameplay thread.
    // This flag prevents our own generated transitions from being mistaken
    // for physical touch input by the hooks below.
    bool g_isGeneratedWaveInput = false;

    constexpr float kBaseCyclesPerSecond = 6.0f;
}

class $modify(WaveSpamBoosterPlayer, PlayerObject) {
    struct Fields {
        bool m_physicalJumpHeld = false;
        bool m_generatedButtonDown = false;
        float m_cycleTimer = 0.0f;
    };

    bool pushButton(PlayerButton button) {
        const bool handled = PlayerObject::pushButton(button);

        if (button == PlayerButton::Jump && !g_isGeneratedWaveInput && handled) {
            m_fields->m_physicalJumpHeld = true;
            m_fields->m_generatedButtonDown = true;
            m_fields->m_cycleTimer = 0.0f;
        }

        return handled;
    }

    bool releaseButton(PlayerButton button) {
        const bool handled = PlayerObject::releaseButton(button);

        if (button == PlayerButton::Jump && !g_isGeneratedWaveInput) {
            m_fields->m_physicalJumpHeld = false;
            m_fields->m_generatedButtonDown = false;
            m_fields->m_cycleTimer = 0.0f;
        }

        return handled;
    }

    void releaseAllButtons() {
        PlayerObject::releaseAllButtons();

        if (!g_isGeneratedWaveInput) {
            m_fields->m_physicalJumpHeld = false;
            m_fields->m_generatedButtonDown = false;
            m_fields->m_cycleTimer = 0.0f;
        }
    }

    void update(float dt) {
        PlayerObject::update(dt);

        if (!std::isfinite(dt) || dt <= 0.0f) {
            return;
        }

        const bool enabled = Mod::get()->getSettingValue<bool>("enabled");
        const bool isWave = m_isDart;
        const bool physicallyHeld = m_fields->m_physicalJumpHeld;

        // If automation is disabled or the player leaves Wave while the
        // generated state is released, restore the real held-touch state.
        if ((!enabled || !isWave) && physicallyHeld && !m_fields->m_generatedButtonDown) {
            g_isGeneratedWaveInput = true;
            PlayerObject::pushButton(PlayerButton::Jump);
            g_isGeneratedWaveInput = false;
            m_fields->m_generatedButtonDown = true;
        }

        if (!enabled || !isWave || !physicallyHeld) {
            m_fields->m_cycleTimer = 0.0f;
            return;
        }

        double configuredMultiplier = Mod::get()->getSettingValue<double>("multiplier");
        if (!std::isfinite(configuredMultiplier)) {
            configuredMultiplier = 1.5;
        }
        const float multiplier = static_cast<float>(std::clamp(configuredMultiplier, 1.0, 5.0));

        // One complete up/down wave cycle consists of a press and a release.
        // At 1x this is 6 cycles/sec; at 5x it is 30 cycles/sec.
        const float halfCycleSeconds = 1.0f / (2.0f * kBaseCyclesPerSecond * multiplier);
        m_fields->m_cycleTimer += dt;

        if (m_fields->m_cycleTimer < halfCycleSeconds) {
            return;
        }

        // Drop excess accumulated time instead of issuing a burst of inputs
        // after a lag spike. This keeps the hook bounded to one transition/update.
        m_fields->m_cycleTimer = std::fmod(m_fields->m_cycleTimer, halfCycleSeconds);

        g_isGeneratedWaveInput = true;
        if (m_fields->m_generatedButtonDown) {
            PlayerObject::releaseButton(PlayerButton::Jump);
            m_fields->m_generatedButtonDown = false;
        } else {
            PlayerObject::pushButton(PlayerButton::Jump);
            m_fields->m_generatedButtonDown = true;
        }
        g_isGeneratedWaveInput = false;
    }
};

$on_mod(Loaded) {
    log::info("Wave Spam Booster 1.0.0 loaded");
}
