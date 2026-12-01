# Pause Menu Studio

Pause Menu Studio is an in-game editor for the Geometry Dash pause menu. Open a level, pause, and press the round green editor button.

## Features

- Move, resize, rotate, reorder, or hide controls. Restore hidden controls from Trash.
- Save, rename, duplicate, apply, and update named layouts. Normal and Platformer layouts are separate, with separate profiles for creator playtests.
- Undo or redo changes, and hide the bottom toolbar without leaving Edit Mode.
- Add optional cards for level details, music, and difficulty.

## Requirements

- Geometry Dash 2.2091 and Geode 6.0.0.
- Node IDs 1.24.0 or newer. This is the only required mod.
- Windows x64 or Android (32-bit or 64-bit).

## Quick start

Download the `.geode` package from the [latest GitHub release](https://github.com/BANANCHIKIREAL/pause-menu-studio/releases/latest), install it in Geode, and restart Geometry Dash. In Edit Mode, select a control and turn on **Move** to drag it, or use its transform controls to change its size. Use **Save** to create or update a profile, **Layouts** to switch profiles, and **Trash** to restore hidden controls.

Drag the grip at the top of the floating transform panel with the mouse or with one finger. Its position is remembered separately from your layouts. Use **Transform panel position → Reset Position** in the mod settings to return to automatic placement near the selected block. Use the small **×** on the bottom toolbar to leave Edit Mode.

## Build from source

Set up the Geode CLI and SDK as described in the [official SDK guide](https://github.com/geode-sdk/docs/blob/main/getting-started/sdk.md). With `GEODE_SDK` pointing to Geode 6.0.0, run `geode build` from the project root. For Android, set up the NDK and use `geode build -p android32` or `geode build -p android64`; see the [Geode build guide](https://github.com/geode-sdk/docs/blob/main/getting-started/create-mod.md). The included GitHub Actions workflow builds and combines all three targets.

See [changelog.md](changelog.md) for release history.
