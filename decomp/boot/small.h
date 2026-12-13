/* BOOT: small one-line functions from all over the engine (see small.cpp, README.md) */
#pragma once
#include "boot.h"

namespace boot {
namespace fn {
constexpr uint32_t IsTerminal = off(0x088048F0);
constexpr uint32_t MathErrorHandler = off(0x08809BAC);
constexpr uint32_t ScanReadEnd = off(0x08810D14);
constexpr uint32_t Empty08818E64 = off(0x08818E64);
constexpr uint32_t Empty08818E6C = off(0x08818E6C);
constexpr uint32_t FloatAbs = off(0x08819C10);
constexpr uint32_t ScriptCommandNothing = off(0x088231B4);
constexpr uint32_t FileStubStart = off(0x0882AA90);
constexpr uint32_t ModelAnimationIndex = off(0x0882C758);
constexpr uint32_t ModelSetMask = off(0x0882CC94);
constexpr uint32_t ModelGetMask = off(0x0882CC9C);
constexpr uint32_t ScriptGetWord28 = off(0x0882F914);
constexpr uint32_t ScriptAttach = off(0x0882F91C);
constexpr uint32_t ScriptNothing = off(0x088309D0);
constexpr uint32_t SystemSaveSize = off(0x0883D70C);
constexpr uint32_t ScreenStepNothing = off(0x08840374);
constexpr uint32_t ScreenLeaveNothing = off(0x0884037C);
constexpr uint32_t RegionCode = off(0x08840384);
constexpr uint32_t TextAnswerZero = off(0x088416A8);
constexpr uint32_t MovieReaderStop = off(0x0884E748);
constexpr uint32_t MovieReaderState = off(0x0884E750);
constexpr uint32_t MovieSoundCount = off(0x0885023C);
constexpr uint32_t MoviePictureCount = off(0x088513C4);
constexpr uint32_t MoviePictureState = off(0x08851428);
constexpr uint32_t SoundHandleRelease = off(0x0885C10C);
/* batch 09: wrappers that pass the call on (wrappers.cpp) */
constexpr uint32_t TmsFree = off(0x0882C0C8);
constexpr uint32_t ModelMatrixDirty = off(0x0882CDDC);
constexpr uint32_t ModelStencilEnd = off(0x0882CE28);
constexpr uint32_t FileMakePath = off(0x0882EC04);
constexpr uint32_t FileClose = off(0x0882F80C);
constexpr uint32_t ScriptSetFrame = off(0x0882FC8C);
constexpr uint32_t PackFindEntry = off(0x08833530);
constexpr uint32_t PackFindData = off(0x08833538);
constexpr uint32_t GimSetTexture = off(0x08834D34);
constexpr uint32_t MatrixFlush = off(0x08835DD4);
constexpr uint32_t RandomNext = off(0x0883CD5C);
constexpr uint32_t CardIsAttribute9 = off(0x0883DE34);
constexpr uint32_t FontTextToWide = off(0x08843D98);
constexpr uint32_t CardIndexFromId = off(0x0884B434);
constexpr uint32_t MovieReaderFree = off(0x0884E7EC);
constexpr uint32_t ModulesNoneLoading = off(0x0884EF9C);
constexpr uint32_t MoviePlayDefault = off(0x0884F08C);
constexpr uint32_t MovieSeek = off(0x08850838);
constexpr uint32_t MovieSetEvent = off(0x08850BF8);
constexpr uint32_t SystemFrameWait = off(0x08856B08);
constexpr uint32_t SoundSequenceEntry = off(0x0885ECF0);
constexpr uint32_t MusicCommand3 = off(0x0886324C);
constexpr uint32_t EffectPlayAt = off(0x088632A0);
constexpr uint32_t MusicStop = off(0x088632E8);
constexpr uint32_t MusicFadeOut = off(0x088632F0);
constexpr uint32_t SoundCountMusic = off(0x08863370);
constexpr uint32_t SoundCountEffects = off(0x08863378);
constexpr uint32_t MusicSetPan = off(0x08863380);
constexpr uint32_t MusicSetVolume = off(0x08863388);
constexpr uint32_t MusicQuery = off(0x08863390);
constexpr uint32_t MusicStatus = off(0x08863398);
constexpr uint32_t SoundSequenceWord = off(0x088633A0);
constexpr uint32_t SoundBaseId = off(0x088633A8);
constexpr uint32_t NetGetParam = off(0x08867334);
constexpr uint32_t NetSetState = off(0x088674A8);
constexpr uint32_t LocaleInfo = off(0x0880CEC4);
constexpr uint32_t PostEffectGet = off(0x08820E14);
constexpr uint32_t PostEffectSet = off(0x08820E20);
constexpr uint32_t CameraClear = off(0x0882ABD4);
constexpr uint32_t CameraGet = off(0x0882ABE0);
}  // namespace fn

constexpr uint32_t kLocaleInfo = 0x0887179C;   /* the C library's number format details */
constexpr uint32_t kPostEffectParam = 0x088F8880;   /* the screen effect's setting */
constexpr uint32_t kCamera = 0x08901A60;   /* the current camera */
}  // namespace boot
