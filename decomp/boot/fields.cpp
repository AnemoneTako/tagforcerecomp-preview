/* BOOT swaps: short functions on the fields of engine objects (movie reader, module, sound data, card list), small vector and
 * float helpers, and engine settings that are swapped or cleared (see small.h, README.md). Each leaves r2/r3 as the game's code does. */
#include "small.h"

#define MODULE "BOOT"
using namespace boot;

namespace {
void regions_first(SwapCtx &x, Regions &out) { out.push_back({x.arg(0), 0x20}); }
uint32_t A(SwapCtx &x, int i) { return x.arg(i); }
uint32_t &W(SwapCtx &x, uint32_t address) { return x.at<uint32_t>(address); }
/* passes the call on to another BOOT function with these arguments (the rest unchanged) */
void pass(SwapCtx &x, uint32_t target, uint32_t a0, uint32_t a1, uint32_t a2, uint32_t a3, uint32_t a4) {
    x.callLocal(target, a0, a1, a2, a3, a4, A(x, 5), A(x, 6), A(x, 7));
}
}  // namespace

#define REG(Name, pure, regions) static SwapReg reg_##Name({"BOOT." #Name, MODULE, fn::Name, swap_##Name, pure, regions});
#define WORDS(...) [](SwapCtx &, Regions &out) { for (uint32_t a : {__VA_ARGS__}) out.push_back({a, 4}); }

/* --- movie --- */
/* 0884E724 (reader, a, b): attaches a buffer to the movie reader (+8, +12); answers 0 */
static void swap_MovieReaderAttach(SwapCtx &x) { W(x, A(x, 0) + 8) = A(x, 1); W(x, A(x, 0) + 12) = A(x, 2); x.ret(0); }
REG(MovieReaderAttach, false, regions_first)
/* 0884E734 (reader, value): starts the movie reader: state (+4) 1, value at +0; answers 0 */
static void swap_MovieReaderStart(SwapCtx &x) { W(x, A(x, 0) + 4) = 1; W(x, A(x, 0)) = A(x, 1); x.ret(0); }
REG(MovieReaderStart, false, regions_first)
/* 0885022C / 088513B4 (movie): free room in the sound (+24 minus +20) or picture (+28 minus +24) queue */
static void swap_MovieSoundFree(SwapCtx &x) { x.c->r[3] = W(x, A(x, 0) + 24); x.ret(x.c->r[3] - W(x, A(x, 0) + 20)); }
REG(MovieSoundFree, true, nullptr)
static void swap_MoviePictureFree(SwapCtx &x) { x.c->r[3] = W(x, A(x, 0) + 28); x.ret(x.c->r[3] - W(x, A(x, 0) + 24)); }
REG(MoviePictureFree, true, nullptr)
/* 0884EFDC (a, b): stores the movie player's memory values */
static void swap_MovieSetMemory(SwapCtx &x) { W(x, kMovieMemoryA) = A(x, 0); W(x, kMovieMemoryB) = A(x, 1); x.c->r[3] = 0x08BF0000; }
REG(MovieSetMemory, false, WORDS(kMovieMemoryA, kMovieMemoryB))
/* 0885091C (video): clears +12, +16 and +20; answers 0 */
static void swap_MovieVideoClear(SwapCtx &x) { W(x, A(x, 0) + 12) = 0; W(x, A(x, 0) + 16) = 0; W(x, A(x, 0) + 20) = 0; x.ret(0); }
REG(MovieVideoClear, false, regions_first)

/* --- cards --- */
/* 08851B08 (picture): -1 when the card picture is loaded (bit 0 of +136), else 0 */
static void swap_CardPictureLoaded(SwapCtx &x) { x.ret((x.at<uint8_t>(A(x, 0) + 136) & 1) ? 0xFFFFFFFFu : 0); }
REG(CardPictureLoaded, true, nullptr)
/* 088522E0 (picture): the address of its table (the object + 172 + the offset at +200) */
static void swap_CardPictureTable(SwapCtx &x) { x.ret(W(x, A(x, 0) + 200) + A(x, 0) + 172); }
REG(CardPictureTable, true, nullptr)
/* 08852668 (a, b): draws the card list: passes on to 08852678 with b moved to the fourth argument and two zeros */
static void swap_CardListDraw(SwapCtx &x) { pass(x, off(0x08852678), A(x, 0), 0, 0, A(x, 1), A(x, 4)); }
REG(CardListDraw, false, nullptr)
/* 088529A4 (a, b, c): draws a pair of card lists: passes on to 088529B8 with b and c moved two places and two zeros */
static void swap_CardListDrawPair(SwapCtx &x) { pass(x, off(0x088529B8), A(x, 0), 0, 0, A(x, 1), A(x, 2)); }
REG(CardListDrawPair, false, nullptr)
/* 08852654: clears the card list state (68 bytes) through 0880E140 */
static void swap_CardListClear(SwapCtx &x) { pass(x, off(0x0880E140), kCardList, 0, 68, A(x, 3), A(x, 4)); }
REG(CardListClear, false, nullptr)
/* 0884BA50: how many cards are in the top list (the first halfword of the list) */
static void swap_CardTopCount(SwapCtx &x) { x.ret(x.at<uint16_t>(W(x, W(x, kCardTopList) + 40))); }
REG(CardTopCount, true, nullptr)
/* 088589D8: whether the card information screen is shown (its mode is 2) */
static void swap_CardInfoIsActive(SwapCtx &x) { x.ret((x.at<uint16_t>(kCardInfoMode) ^ 2) == 0); }
REG(CardInfoIsActive, true, nullptr)

/* --- modules --- */
/* 088572BC (a, b): compares two modules by their first words (b - a, for sorting) */
static void swap_ModuleCompare(SwapCtx &x) { x.c->r[3] = W(x, A(x, 1)); x.ret(x.c->r[3] - W(x, A(x, 0))); }
REG(ModuleCompare, true, nullptr)
/* 088572CC / 088572DC (module): adds or removes one user (+16) */
static void swap_ModuleAddRef(SwapCtx &x) { x.c->r[3] = W(x, A(x, 0) + 16) + 1; W(x, A(x, 0) + 16) = x.c->r[3]; }
REG(ModuleAddRef, false, regions_first)
static void swap_ModuleRelease(SwapCtx &x) { x.c->r[3] = W(x, A(x, 0) + 16) - 1; W(x, A(x, 0) + 16) = x.c->r[3]; }
REG(ModuleRelease, false, regions_first)

/* --- sound --- */
/* 08862F50 / 08862F60 (size or block): reserve or free sound memory in the sound heap (088372CC / 08837404) */
static void swap_SoundHeapAlloc(SwapCtx &x) { x.c->r[2] = 0x08C20000; pass(x, off(0x088372CC), W(x, kSoundHeap), A(x, 0), A(x, 2), A(x, 3), A(x, 4)); }
REG(SoundHeapAlloc, false, nullptr)
static void swap_SoundHeapFree(SwapCtx &x) { x.c->r[2] = 0x08C20000; pass(x, off(0x08837404), W(x, kSoundHeap), A(x, 0), A(x, 2), A(x, 3), A(x, 4)); }
REG(SoundHeapFree, false, nullptr)
/* 0886323C (time): fades the music: passes on to 0885F61C with (time, 0, time, 0) */
static void swap_MusicFade(SwapCtx &x) { pass(x, off(0x0885F61C), A(x, 0), 0, A(x, 0), 0, A(x, 4)); }
REG(MusicFade, false, nullptr)
/* 0886326C (track): plays a music track: passes on to 0885DFEC with (track, track, 0, -1, 0) */
static void swap_MusicPlay(SwapCtx &x) { pass(x, off(0x0885DFEC), A(x, 0), A(x, 0), 0, 0xFFFFFFFFu, 0); }
REG(MusicPlay, false, nullptr)
/* 0885BF00 / 0885BF14 (data, entry): the address of an entry's data (data + its offset at +24 or +16 + the entry's offset) */
static void swap_SoundDataPointer18(SwapCtx &x) { x.c->r[3] = A(x, 0) + W(x, A(x, 0) + 24); x.ret(x.c->r[3] + W(x, A(x, 1) + 4)); }
REG(SoundDataPointer18, true, nullptr)
static void swap_SoundDataPointer10(SwapCtx &x) { x.c->r[3] = A(x, 0) + W(x, A(x, 0) + 16); x.ret(x.c->r[3] + W(x, A(x, 1))); }
REG(SoundDataPointer10, true, nullptr)
/* 0885C114 (list, id): starts an empty sound list with this id */
static void swap_SoundListInit(SwapCtx &x) {
    W(x, A(x, 0)) = 0; W(x, A(x, 0) + 4) = 0; x.at<uint16_t>(A(x, 0) + 8) = 0; x.at<uint16_t>(A(x, 0) + 10) = (uint16_t)A(x, 1);
}
REG(SoundListInit, false, regions_first)
/* 08860874 (seed): seeds the sound random numbers (both copies) */
static void swap_SoundRandomSeed(SwapCtx &x) { W(x, kSoundRandomB) = A(x, 0); W(x, kSoundRandomA) = A(x, 0); x.c->r[3] = 0x08C20000; }
REG(SoundRandomSeed, false, WORDS(kSoundRandomA, kSoundRandomB))
/* 08863228: whether the sound is muted (bit 0 of the sound flags) */
static void swap_SoundIsMuted(SwapCtx &x) { x.ret((W(x, kSoundFlags) & 1) != 0); }
REG(SoundIsMuted, true, nullptr)

/* --- vectors and floats --- */
/* 08809F38 (a float): its absolute value, in f0 (r2 holds its bits) */
static void swap_FloatAbsBits(SwapCtx &x) { x.ret(x.c->f[12].u & 0x7FFFFFFF); x.c->f[0].u = x.c->r[2]; }
REG(FloatAbsBits, true, nullptr)
/* 0880A028 (a float): 1 when it is "not a number" (r3 holds its bits without the sign) */
static void swap_FloatIsNan(SwapCtx &x) { x.c->r[3] = x.c->f[12].u & 0x7FFFFFFF; x.ret((int32_t)0x7F800000 < (int32_t)x.c->r[3]); }
REG(FloatIsNan, true, nullptr)
/* 0881A5C8 (vector): sets a 2D vector to minus zero (r5 left holding its bits); answers the vector */
static void swap_Vec2NegZero(SwapCtx &x) { x.c->r[5] = 0x80000000; x.ret(A(x, 0)); W(x, A(x, 0) + 4) = 0x80000000; W(x, A(x, 0)) = 0x80000000; }
REG(Vec2NegZero, false, regions_first)
/* 0881AB1C / 0881B25C / 0881D2E0 (vector): sets x, y, z (or red, green, blue) from f12, f13, f14; answers the vector */
#define SET3(Name)                                                                                                       \
    static void swap_##Name(SwapCtx &x) {                                                                                \
        x.ret(A(x, 0)); W(x, A(x, 0)) = x.c->f[12].u; W(x, A(x, 0) + 4) = x.c->f[13].u; W(x, A(x, 0) + 8) = x.c->f[14].u;  \
    }                                                                                                                    \
    REG(Name, false, regions_first)
SET3(Vec3Set)
SET3(Vec4SetXyz)
SET3(ColorSetRgb)
/* 0881AB50 (vector): sets a 3D vector to zero; answers the vector */
static void swap_Vec3Zero(SwapCtx &x) { x.ret(A(x, 0)); W(x, A(x, 0)) = 0; W(x, A(x, 0) + 4) = 0; W(x, A(x, 0) + 8) = 0; }
REG(Vec3Zero, false, regions_first)

/* --- settings swapped or cleared --- */
/* 0882BD08 / 0882BD1C / 08834C6C (hook): install a texture set hook or the screen-swap hook; answer the previous one */
#define SWAPWORD(Name, address)                                                                                          \
    static void swap_##Name(SwapCtx &x) { x.ret(W(x, address)); x.c->r[3] = 0x08900000; W(x, address) = A(x, 0); }      \
    REG(Name, false, WORDS(address))
SWAPWORD(TextureHookASwap, kTextureHookA)
SWAPWORD(TextureHookBSwap, kTextureHookB)
SWAPWORD(GraphicsFlipHookSwap, kGraphicsFlipHook)
/* 088355F8: frees all video memory: the next free address goes back to the start (r4 left holding it) */
static void swap_VideoMemoryReset(SwapCtx &x) { x.c->r[3] = 0x08900000; x.c->r[4] = W(x, kVideoMemoryStart); W(x, kVideoMemoryNext) = x.c->r[4]; }
REG(VideoMemoryReset, false, WORDS(kVideoMemoryNext))
/* 08840238: clears the 96 request flags through 0880E140 */
static void swap_RequestFlagsClear(SwapCtx &x) { pass(x, off(0x0880E140), kRequestFlags, 0, 96, A(x, 3), A(x, 4)); }
REG(RequestFlagsClear, false, nullptr)
/* 08840264 (number): one request flag (a byte) */
static void swap_RequestFlag(SwapCtx &x) { x.ret(x.at<uint8_t>(kRequestFlags + A(x, 0))); }
REG(RequestFlag, true, nullptr)
