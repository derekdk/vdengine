# VDE Games

This directory contains larger, multi-file game applications built on the VDE Game API.

Games differ from `examples/` by prioritizing a fuller gameplay loop and a multi-file layout, while still supporting the same scripted smoke-test workflow through `vde.toml` metadata and `.vdescript` scripts.

## Current games

- `fishing_game/` - 2D pond-fishing game showing the recommended `games/` layout
- `level_builder/` - Phase 1 tilemap baseline for the controller-driven level-builder workflow
- `pong/` - Classic one-player Pong showing the lightweight end of the `games/` structure

## Shared game shell

`BaseGameInputHandler` routes keyboard and gamepad callbacks into its `actions()` map
while retaining ESC/F1/F11 handling. Bind keys with `actions().bindKeys(...)`; query held
actions or consume pressed actions for one-shot commands. Input overrides must call the
base callback to preserve action routing. Existing `KeyStateTracker` games remain supported.

Scenes can override one `getGameInfo()` returning `GameInfo` instead of separate name,
summary, goals, and controls methods. Existing metadata overrides remain supported.
For games that need no custom game subclass, call
`runGame<MyInput, MyScene>("My Game", 1280, 720, argc, argv)`; this retains input-script
arguments, standard settings, error reporting, and the regular game lifecycle.

See [the API guide](../docs/API.md) for sprite/text descriptors, JSON definitions,
projectile pools, translation groups, and typed script-state/HUD bindings.