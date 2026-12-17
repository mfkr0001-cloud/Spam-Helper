# Wave Spam Booster 1.1.0 — replacement patch

This patch replaces the old synthetic tap-burst implementation with a physical-input timing assist.

## Behavior

- Only real Jump press/release edges from the player are accepted.
- The mod never creates additional taps, never repeats input on a timer, and never changes Wave direction.
- When enabled, optional timing is applied only while `m_isDart` (Wave) is true.
- Duplicate identical states are ignored; queued physical edges retain their order.
- Turning the feature off or leaving Wave clears queued events and reconciles the forwarded state with the physical state.
- The master switch is off by default.

## Settings

- **Spam Multiplier** — scales the precision timing window (responsiveness), not tap count. Higher values reduce the added precision window.
- **Input Precision** — additional edge timing window in milliseconds.
- **Release Control** — applies the same ordered queue to physical releases.
- **Wave Assist** — gates all assistance to Wave mode.
- **Custom Profiles** — Easy / Balanced / Advanced timing presets.
- **Input Delay** — base forwarding delay in milliseconds.
- **Enable Booster** — master enable/disable.

The settings are native Geode settings, so the normal Geode settings screen is used on Android and desktop.

## Apply

Extract this ZIP into the root of `mfkr0001-cloud/Spam-Helper`, replacing the included paths.

## Verification status

The source was reviewed against the Geode 6.1.0 settings schema and the project's existing `PlayerObject::pushButton`, `releaseButton`, `releaseAllButtons`, and `update` hooks. A full SDK compile and an in-game Android touch test are still required before release. Do not treat the patch as build-verified until GitHub Actions completes successfully.
