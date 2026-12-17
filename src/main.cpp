#include <Geode/Geode.hpp>
#include <Geode/modify/PlayerObject.hpp>

#include <algorithm>
#include <cmath>

using namespace geode::prelude;

namespace {
    // True only while this mod is forwarding its own synthetic input.
    bool g_internalInput = false;
    constexpr float kPulseInterval = 1.0f / 120.0f;
}

class $modify(SpamHelperPlayer, PlayerObject) {
    struct Fields {
        bool physicalHeld = false;
        bool buttonDown = false;
        int extraTapsLeft = 0;
        float fractionalExtra = 0.0f;
        int stage = 0; // 0 = wait/release, 1 = wait/press, 2 = final release
        float timer = 0.0f;
    };

    bool pushButton(PlayerButton button) {
        const bool result = PlayerObject::pushButton(button);
        if (button != PlayerButton::Jump || g_internalInput)
            return result;

        m_fields->physicalHeld = true;
        m_fields->buttonDown = true;

        if (!Mod::get()->getSettingValue<bool>("enabled") || !m_isDart)
            return result;

        double factor = Mod::get()->getSettingValue<double>("multiplier");
        if (!std::isfinite(factor)) factor = 1.0;
        factor = std::clamp(factor, 1.0, 5.0);
        const float fractional = m_fields->fractionalExtra + static_cast<float>(factor - 1.0);
        m_fields->extraTapsLeft = std::clamp(static_cast<int>(std::floor(fractional)), 0, 4);
        m_fields->fractionalExtra = fractional - static_cast<float>(m_fields->extraTapsLeft);

        // Every real player press contributes to the configured average.
        // Fractional multipliers alternate between adjacent whole tap counts.
        // No physical press, no burst: there is no independent spam loop.
        m_fields->stage = m_fields->extraTapsLeft > 0 ? 0 : 0;
        m_fields->timer = 0.0f;
        return result;
    }

    bool releaseButton(PlayerButton button) {
        const bool result = PlayerObject::releaseButton(button);
        if (button == PlayerButton::Jump && !g_internalInput) {
            m_fields->physicalHeld = false;
            m_fields->buttonDown = false;
            // Let a burst already triggered by the user's press finish, then
            // leave the button released. A release alone never starts a burst.
            if (m_fields->extraTapsLeft > 0)
                m_fields->stage = 0;
        }
        return result;
    }

    void releaseAllButtons() {
        PlayerObject::releaseAllButtons();
        if (!g_internalInput) {
            m_fields->physicalHeld = false;
            m_fields->buttonDown = false;
            m_fields->extraTapsLeft = 0;
            m_fields->fractionalExtra = 0.0f;
            m_fields->stage = 0;
            m_fields->timer = 0.0f;
        }
    }

    void update(float dt) {
        PlayerObject::update(dt);
        if (!std::isfinite(dt) || dt <= 0.0f)
            return;

        if (!Mod::get()->getSettingValue<bool>("enabled") || !m_isDart) {
            m_fields->extraTapsLeft = 0;
            m_fields->stage = 0;
            m_fields->timer = 0.0f;
            return;
        }

        if (m_fields->extraTapsLeft <= 0 && m_fields->stage == 0)
            return;

        m_fields->timer += dt;
        if (m_fields->timer < kPulseInterval)
            return;
        m_fields->timer = 0.0f;

        g_internalInput = true;
        if (m_fields->stage == 0) {
            // Release the current press before generating the next tap.
            if (m_fields->buttonDown) {
                PlayerObject::releaseButton(PlayerButton::Jump);
                m_fields->buttonDown = false;
            }
            m_fields->stage = 1;
        } else if (m_fields->stage == 1) {
            PlayerObject::pushButton(PlayerButton::Jump);
            m_fields->buttonDown = true;
            --m_fields->extraTapsLeft;
            m_fields->stage = m_fields->extraTapsLeft > 0 ? 0 : 2;
        } else {
            // Finish with the actual physical state, so a tap burst cannot
            // leave the player permanently pressing or releasing the button.
            if (m_fields->physicalHeld) {
                if (!m_fields->buttonDown) {
                    PlayerObject::pushButton(PlayerButton::Jump);
                    m_fields->buttonDown = true;
                }
            } else if (m_fields->buttonDown) {
                PlayerObject::releaseButton(PlayerButton::Jump);
                m_fields->buttonDown = false;
            }
            m_fields->stage = 0;
        }
        g_internalInput = false;
    }
};

$on_mod(Loaded) {
    log::info("Spam Helper loaded: manual-input-triggered Wave tap boost");
}
