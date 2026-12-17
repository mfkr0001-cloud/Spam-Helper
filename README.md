# Spam Helper 1.0.1 — replacement files

This patch changes the previous hold-to-auto-cycle behavior into a manually triggered Wave tap booster.

- A burst starts only after a real Jump press made by the player while in Wave mode.
- The multiplier controls average taps per real press (1x–5x, in 0.5x steps). Half-step values alternate between adjacent whole tap counts to preserve the requested average.
- No physical press means no burst is started.
- Disabling the setting or leaving Wave mode cancels pending extra taps.
- GitHub Actions builds Linux, iOS, macOS, Windows, Android ARM32 and Android ARM64.

## Apply

Extract this ZIP into the root of the existing `Spam-Helper` repository and allow the four paths to be replaced:

- `src/main.cpp`
- `mod.json`
- `.github/workflows/build.yml`
- `README.md`

Then commit and push. The workflow uploads one artifact per target.

## Compatibility note

The workflow target names follow the Geode build action's target naming. This patch has not been compiled against the remote Geode SDK in this environment; check all six Actions jobs before treating the packages as release-ready. The `gd` version declarations for desktop targets may need adjustment if your installed Geode SDK's supported platform metadata differs.
