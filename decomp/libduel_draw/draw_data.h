/* libduel_draw: the duel's presentation (the field, cards, effects, HUD). This module reads the rules engine's state (libduel_eng) and the
 * duel's scene data; it owns almost no rules. Typed names for what the swaps in this directory touch. */
#pragma once
#include "../common/swap.h"
#include <stddef.h>
#include <stdint.h>

namespace duel_draw {

constexpr uint32_t kModuleBase = 0x09A15300;
constexpr uint32_t offsetOf(uint32_t address) { return address - kModuleBase; }

/* Drawing options kept as bits in one global word; SetDrawFlags changes and queries them. */
constexpr uint32_t kDrawFlagsWord = 0x09E4CAE4;

/* The two screen sides (0 and 1) map to the engine's player index through this table. The viewer's side is not always player 0. */
constexpr uint32_t kSideToDuelPlayer = 0x09E6B6A8;
/* View-side/player mappings used by the duel-view engine accessors. */
struct DuelSideMappings {
    uint32_t duelPlayerByViewSide[2];
    uint32_t viewSideByDuelPlayer[4];
};
static_assert(offsetof(DuelSideMappings, viewSideByDuelPlayer) == 8, "duel side reverse-map offset");
/* A word the drawing code tests for "not zero"; its meaning is not mapped yet. */
constexpr uint32_t kDrawStateWord09E6B6F4 = 0x09E6B6F4;
constexpr uint32_t kDuelDrawHeapHandle = 0x09E67180;
constexpr uint32_t kDuelSpeedOptionTable = 0x09A847A8;
constexpr uint32_t kDuelViewState = 0x09E4CF58;
constexpr uint32_t kSavedCameraMatrices = 0x09E6A4A0;
constexpr uint32_t kSavedProjectionParameters = 0x09E6A5A0;
constexpr uint32_t kProjectionParameters = 0x09E6A48C;

struct Matrix3x3 { float values[9]; };
struct Matrix4x4 { float values[16]; };
struct ProjectionParameters { float fieldOfView, aspect, nearPlane, farPlane; };
static_assert(sizeof(Matrix3x3) == 36, "Matrix3x3 layout");
static_assert(sizeof(Matrix4x4) == 64, "Matrix4x4 layout");
static_assert(sizeof(ProjectionParameters) == 16, "Projection parameter layout");
constexpr uint32_t kHelpIndexData = 0x09E6B2B0;
constexpr uint32_t kHelpTextState = 0x09E6B3B4;
constexpr uint32_t kHelpTextWindowSet = 0x09E6B3C4;
constexpr uint32_t kHelpSceneState = 0x09E6B4A0;
constexpr uint32_t kHelpGuideState = 0x09E6B5C8;
constexpr uint32_t kHelpGuideWindowSet = 0x09E6B5D4;
constexpr uint32_t kLifePointPerspective = 0x09E6AFC8;
constexpr uint32_t kLifePointCounterTexture = 0x09E6AFE0;
constexpr uint32_t kLifePointShowTexture = 0x09E6AFE4;
constexpr uint32_t kLifePointPanelTexture = 0x09E6AFE8;
constexpr uint32_t kLifePointDigitUv = 0x09A80AAC;
constexpr uint32_t kLifePointGlyphUvCompact = 0x09A80AFC;
constexpr uint32_t kLifePointGlyphUvWide = 0x09A80B4C;
constexpr uint32_t kSavedProjectionParameters = 0x09E6A48C;
constexpr uint32_t kSavedDuelMatrices = 0x09E6A4A0;

struct HelpIndexData { uint32_t headingTextTable; };
struct HelpSceneState { uint8_t unknown00[0x1C]; uint32_t inputMode; };
struct ProjectionParameters { float fieldOfView, aspect, nearPlane, farPlane; };
struct LifePointDigit { int32_t nextValue; uint8_t unknown04[12]; };
struct LifePointCounterState {
    uint8_t unknown00[24];
    int32_t screenX, screenY;
    uint8_t unknown20[16];
    LifePointDigit digits[5];
    uint8_t unknown90[12];
    int32_t wide;
};
struct LifePointShowState { uint8_t unknown00[16]; int32_t screenX, screenY; };
struct Matrix4x4 { float row0[4], row1[4], row2[4], row3[4]; };
static_assert(sizeof(Matrix4x4) == 64, "GE matrix snapshot stride");
struct DuelMatrixSnapshot {
    Matrix4x4 projection;
    Matrix4x4 view;
    Matrix4x4 texture;
    Matrix4x4 model;
    float projectionParameters[4];
};
static_assert(offsetof(HelpSceneState, inputMode) == 0x1C, "Help scene input-mode offset");
static_assert(offsetof(LifePointCounterState, digits) == 48, "Life-point digit array offset");
static_assert(offsetof(LifePointCounterState, wide) == 140, "Life-point width-mode offset");
static_assert(offsetof(LifePointShowState, screenX) == 16, "Life-point show position offset");
static_assert(offsetof(DuelMatrixSnapshot, projectionParameters) == 256, "Duel matrix projection-parameter offset");

/* 32-byte state shared by duel-view input and interaction helpers. */
struct DuelViewState {
    uint8_t unknown00[16];
    int32_t interactionMode;
    int32_t x14;
    int32_t idleSide0;
    int32_t idleSide1;
};
static_assert(sizeof(DuelViewState) == 32, "DuelViewState layout");

/* The engine state fields these queries use, followed by 0x18C-byte character records. */
struct DuelCharacterSlot { uint8_t unknown00[0x18C]; };
struct DuelGameState {
    uint8_t unknown000[0x118];
    uint8_t tagDuelMode;
    uint8_t gameFlag119;
    uint8_t unknown11A[0x16];
    DuelCharacterSlot characterSlots[1];
};
static_assert(offsetof(DuelGameState, characterSlots) == 0x130, "DuelGameState character-slot offset");
static_assert(sizeof(DuelCharacterSlot) == 0x18C, "DuelCharacterSlot stride");

/* Series results are stored after a 16-bit duel count. */
struct DuelSeriesResults {
    uint8_t unknown00[0x34];
    uint16_t duelCount;
    uint16_t results[1];
};
static_assert(offsetof(DuelSeriesResults, duelCount) == 0x34, "DuelSeriesResults count offset");
static_assert(offsetof(DuelSeriesResults, results) == 0x36, "DuelSeriesResults values offset");

/* Per-slot scene records: 0xB00 bytes per player, 0xB0 bytes per slot, starting at kSceneRecords + kSceneRecordsFieldOffset. Slots 0xB..0xD
 * are shared "special" records, found through the player's entry in kSpecialSlotPlayerIndex. */
constexpr uint32_t kSceneRecords = 0x09E4D660;
constexpr uint32_t kSceneRecordPlayerStride = 0xB00;
constexpr uint32_t kSceneRecordSlotStride = 0xB0;
constexpr uint32_t kSceneRecordsFieldOffset = 0x13CF0;
constexpr uint32_t kSpecialSlotPlayerIndex = 0x09E63F54;
constexpr uint32_t kSpecialSlotFirst = 0xB, kSpecialSlotLast = 0xD;

/* Duel state that libduel_eng exposes through a getter. */
constexpr uint32_t kNeutralTurnPlayer = 2;   /* the engine's turn-player value when nobody is the turn player (guess) */

/* Exports of libduel_eng that the drawing code calls (by NID; names are what the function returns or does). */
namespace eng_export {
constexpr uint32_t GetDuelViewModeBit = 0xAA91D845;
constexpr uint32_t GetTurnPlayerForView = 0xD476C5C3;
constexpr uint32_t GetDuelPhaseForView = 0x684897F4;
constexpr uint32_t GetDuelTurnForView = 0xE55C82A4;
constexpr uint32_t GetDuelListIdForView = 0x7F9F4CA7;
constexpr uint32_t GetHandCardUidForViewPlayer = 0x24DA30F0;
constexpr uint32_t GetZoneDCardUidForViewPlayer = 0x3B5266EC;
constexpr uint32_t GetZoneCCardUidForViewPlayer = 0xD5A81C05;
constexpr uint32_t GetGraveyardCardUidForViewPlayer = 0x8F8E27C7;
constexpr uint32_t GetZoneFCardUidForViewPlayer = 0x6C1AC035;
constexpr uint32_t IsDuelTargetAllowed = 0x331C6B94;
constexpr uint32_t GetPlayerWord14 = 0x5150628D;       /* word at +0x14 of the player's duel record */
constexpr uint32_t GetPlayerWord1C = 0xC16BC388;       /* word at +0x1C of the player's duel record */
constexpr uint32_t IsPlayerActing = 0xDD6E593F;        /* true while the player can act in the current phase (guess) */
constexpr uint32_t GetTurnPlayer = 0x488D2E16;
constexpr uint32_t IsViewPlayer = 0xA2E0910B;
constexpr uint32_t IsPlayerType0 = 0x46FF14F7;
constexpr uint32_t FindHandUid = 0xABC739C2;
constexpr uint32_t CanAttackAny = 0x43595669;
constexpr uint32_t GetSlotCounter1A90 = 0xB401022D;
constexpr uint32_t GetSlotCounter1513 = 0xE54F14CE;
constexpr uint32_t GetSlotCounter1439 = 0x52550FBD;
constexpr uint32_t GetZoneCount = 0xB4829A57;
constexpr uint32_t GetListCardLevel = 0xC5CE7413;
}

namespace fn {
constexpr uint32_t GetDuelDrawHeapHandle = offsetOf(0x09A2D8DC);
constexpr uint32_t SetDrawFlags = offsetOf(0x09A1779C);
constexpr uint32_t FindSortedTableIndex = offsetOf(0x09A16494);
constexpr uint32_t GetSceneRecord = offsetOf(0x09A21638);
constexpr uint32_t GetSideWord14 = offsetOf(0x09A76514);
constexpr uint32_t GetSideWord1C = offsetOf(0x09A7652C);
constexpr uint32_t IsSideTargetAllowed = offsetOf(0x09A76808);
constexpr uint32_t IsSideActing = offsetOf(0x09A76644);
constexpr uint32_t IsDrawStateWordSet = offsetOf(0x09A7AB70);
constexpr uint32_t GetNeutralTurnCode = offsetOf(0x09A765A4);
constexpr uint32_t IsViewSide = offsetOf(0x09A765D0);
constexpr uint32_t IsSideType0 = offsetOf(0x09A765E8);
constexpr uint32_t FindHandUid = offsetOf(0x09A76718);
constexpr uint32_t CanAttackAny = offsetOf(0x09A76730);
constexpr uint32_t GetSlotCounter1A90 = offsetOf(0x09A767A8);
constexpr uint32_t GetSlotCounter1513 = offsetOf(0x09A767C0);
constexpr uint32_t GetSlotCounter1439 = offsetOf(0x09A767D8);
constexpr uint32_t GetZoneCount = offsetOf(0x09A76868);
constexpr uint32_t GetListCardLevel = offsetOf(0x09A76898);
}

}  // namespace duel_draw
