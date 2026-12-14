# `libduel_draw`: duel presentation

`libduel_draw` is loaded at `0x09A15300` with `libduel_eng` and `libduel_mgr` for a duel. It draws the field, the cards, the effects and the HUD from the rules engine's state. The module has about 3700 functions; this directory covers the first small helpers.

## Current C++ swaps (`helpers.cpp`, names in `draw_data.h`)

| C++ | Original | What it does |
|---|---|---|
| `SetDrawFlags` | `FUN_09a1779c` | Clears (mode 0), sets (mode > 0) or only queries (mode < 0) bits of the drawing-option word; returns the bits that were set before. |
| `FindSortedTableIndex` | `FUN_09a16494` | Binary search of an unsigned key in a table of records sorted by their first word; index or -1. |
| `GetSceneRecord` | `FUN_09a21638` | Address of one slot's scene record (0xB0 bytes) of one player; slots 0xB..0xD live in the player block named by a lookup table. |
| `GetSideWord14`, `GetSideWord1C` | `FUN_09a76514`, `FUN_09a7652c` | The engine's words at +0x14 / +0x1C of the player record behind a screen side (meaning not mapped yet). |
| `IsSideTargetAllowed`, `IsSideActing` | `FUN_09a76808`, `FUN_09a76644` | The engine's target-allowed / can-act answers for the player behind a screen side. |
| `IsViewSide`, `IsSideType0` | `FUN_09a765d0`, `FUN_09a765e8` | View-player and type-0 checks for the player behind a screen side. |
| `FindHandUid`, `CanAttackAny` | `FUN_09a76718`, `FUN_09a76730` | Find a card UID in a hand, and query whether a slot can attack any target. |
| `GetSlotCounter1A90`, `GetSlotCounter1513`, `GetSlotCounter1439` | `FUN_09a767a8`, `FUN_09a767c0`, `FUN_09a767d8` | Forward slot-counter lookups to the rules engine after translating screen side to engine player. |
| `GetZoneCount`, `GetListCardLevel` | `FUN_09a76868`, `FUN_09a76898` | Query a player's zone count and a card level in the current list. |
| `IsDrawStateWordSet` | `FUN_09a7ab70` | Tests a state word for "not zero" (meaning not mapped yet). |
| `GetNeutralTurnCode` | `FUN_09a765a4` | 2 when the engine reports the neutral turn player, else 0. |
| `GetDuelDrawHeapHandle` | `FUN_09a2d8dc` | Reads the shared heap handle from the module's draw-heap global. |
| `DepthEnable`, `BlendEnable` | `FUN_09a37898`, `FUN_09a378e4` | Toggle GE depth/blend state and configure depth writes or the blend equation. |
| `CameraEnd`, `ClearStencil`, `SetDrawOffset` | `FUN_09a37ef0`, `FUN_09a37f90`, `FUN_09a37fd8` | Restore camera matrix stacks and append viewport, clear, and offset commands to a layer's display list. |
| `GetFramebufferAddress`, `MultiplyModelViewProjection` | `FUN_09a38024`, `FUN_09a38248` | Select a framebuffer in EDRAM and combine projection, view, and current model matrices. |
| `RestoreProjection`, `StripMatrixTranslation` | `FUN_09a3844c`, `FUN_09a3849c` | Rebuild perspective projection from saved values and clear translation from a 4x4 matrix. |
| `PushIdentityMatrices`, `PopAllMatrixStacks` | `FUN_09a384f8`, `FUN_09a3856c` | Push identity transforms or pop the projection, view, texture, and model matrix stacks. |
| `SaveCameraMatrices`, `PushSavedCameraMatrices` | `FUN_09a385c0`, `FUN_09a3863c` | Save the active camera matrices and projection parameters, then restore the matrices onto the GE stacks. |
| `MultiplyMatrix3ByRotationX`, `MultiplyMatrix4ByRotationX` | `FUN_09a387e8`, `FUN_09a38848` | Post-multiply 3x3 or 4x4 transforms by an X-axis rotation. |

## Verification

Chosen from `tools/decomp/decomp_cobertura.sh` on the Free Duel session `sessao_20261014_205658` (frames 0..6000): 426 of the module's functions run there; these are the hottest tiny ones. A complete Free Duel played by the CPU on both sides (`python tools/test/tf.py duelo --auto --fim --lento`) ends identically with and without the swaps (frame 28926, J0 = 0 LP, J1 = 800 LP, turn 24). `TF_DECOMP_VERIFY` was not run clean on this module yet: the verify run of the recorded session diverges on a `libtitle.InitTitleList` mismatch before the duel starts, and the duel route of `tf.py` did not finish under verify.

`GetDuelDrawHeapHandle` (`FUN_09a2d8dc`) was verified on `sessao_20261213_172841` through frame 18,000. The replay called it and reported no mismatch with `TF_DECOMP_VERIFY=1 TF_DECOMP_VERIFY_ONLY=libduel_draw.GetDuelDrawHeapHandle`.

The seven render-state and camera helpers above are submitted as a grouped batch. The six display-list/matrix functions call GE helpers with stateful side effects and therefore are not eligible for automatic result comparison. `DepthEnable`, `BlendEnable` and `GetFramebufferAddress` ran in the focused replay of `sessao_20261213_172841` through frame 18,000; `GetFramebufferAddress` had no mismatch. The other four helpers were not reached by that session and remain unverified at runtime.

The nine side-to-player wrappers above were included in a focused verify replay of `sessao_20261213_172841` through frame 18,000. The replay finished without mismatch or crash, but it did not call any of these nine functions, so they remain unverified at runtime.

The eight camera/matrix helpers above are a grouped batch. They call stateful GE matrix routines and are not eligible for `TF_DECOMP_VERIFY` result comparison; the static function-start check and a full build pass, but these eight replacements have not yet been exercised in a replay.
