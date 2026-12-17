# Wave Spam Booster 1.0.0

Geode mod source for Geometry Dash **2.2091**, Geode SDK **v6.1.0**, Android **ARM64**.

## What it does

While the player physically holds the Jump input in Wave form, the mod alternates generated press/release input transitions. It stops when the touch is released, the mod is disabled, or the player leaves Wave form. If a generated release was active when automation stops, the mod restores the held state.

The multiplier is based on a fixed reference frequency:

| Setting | Complete cycles per second |
|---:|---:|
| 1.0x | 6 |
| 1.5x | 9 |
| 2.0x | 12 |
| 2.5x | 15 |
| 3.0x | 18 |
| 3.5x | 21 |
| 4.0x | 24 |
| 4.5x | 27 |
| 5.0x | 30 |

A complete cycle contains one press and one release. The default state is disabled.

## Settings

Open Geode's mod settings for **Wave Spam Booster**. Enable the mod and choose a multiplier from 1.0x to 5.0x in 0.5x steps.

## Build

The included GitHub Actions workflow builds Android ARM64 with Geode SDK v6.1.0 and NDK 29.0.14206865. Push the project to a GitHub repository, then run the **Build Wave Spam Booster** workflow. The `.geode` package is uploaded as the `WaveSpamBooster-android64` artifact.

## Notes

- This archive contains source code and build configuration, not a prebuilt `.geode` binary.
- The source and metadata were statically checked in this workspace. A full compile against the Geode SDK/Android NDK and an in-game test were not available here, so a successful first build and bug-free gameplay cannot honestly be guaranteed until the GitHub Actions build and device test pass.
