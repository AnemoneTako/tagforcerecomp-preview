/* EU native setup-key storage and update helpers.
 * These are numeric engine keys, not a fully mapped gameplay settings API.
 * See docs/tf1effects/SETUP_KEYS.md for the ABI and boundary cases. */
#include "duel_data.h"

namespace {
using namespace duel_eng;
// The progress scanner recognizes MODULE in SwapReg declarations.
constexpr const char *MODULE = "libduel_eng";

namespace setup_fn {
constexpr uint32_t ReadNativeSetupKey = offsetOf(0x09EB3D08);
constexpr uint32_t WriteNativeSetupKey = offsetOf(0x09EB3D74);
constexpr uint32_t RaiseNativeSetupKey = offsetOf(0x09EB3E40);
constexpr uint32_t AddNativeSetupKey = offsetOf(0x09EB3E88);
}

constexpr uint32_t kSetupWordOffset = 0x10C2AC;
constexpr uint32_t kSetupBitWordOffset = 0x10C380;
constexpr uint32_t kFirstPackedKey = 53;
constexpr uint32_t kPackedBitZeroKey = 54;
constexpr uint32_t kBitsPerWord = 32;
constexpr uint32_t kSignBit = 0x80000000u;

/* MIPS signed comparisons on raw register words, without relying on an
 * implementation-defined unsigned-to-signed conversion. */
bool signedLess(uint32_t left, uint32_t right) {
    return (left ^ kSignBit) < (right ^ kSignBit);
}

struct SetupKeyLocation {
    uint32_t address;
    uint32_t bitMask; // zero denotes an ordinary full-width word
};

/* The original separates keys with a signed comparison against 53.
 * In the packed path, word division truncates toward zero: key 53
 * becomes -1, selects word zero, and uses bit 31 (MIPS shift masking).
 * Key 54 starts at bit zero. Do not shift this boundary to 54.
 *
 * The original does not validate arbitrary keys. Address arithmetic is
 * intentionally 32-bit; callers establish the valid storage domain. */
SetupKeyLocation locateSetupKey(SwapCtx &x, uint32_t key) {
    if (signedLess(key, kFirstPackedKey))
        return {x.addr(kSetupWordOffset + key * 4u), 0};

    const uint32_t packedIndex = key - kPackedBitZeroKey;
    const uint32_t wordIndex = key == kFirstPackedKey ? 0 : packedIndex / kBitsPerWord;
    const uint32_t bitIndex = packedIndex & (kBitsPerWord - 1);
    return {x.addr(kSetupBitWordOffset + wordIndex * 4u), 1u << bitIndex};
}

/* EU +0x48508: a0=key; r2=full word or Boolean bit. No writes. */
void swap_ReadNativeSetupKey(SwapCtx &x) {
    const auto location = locateSetupKey(x, x.arg(0));
    const uint32_t value = x.at<uint32_t>(location.address);
    x.ret(location.bitMask ? uint32_t((value & location.bitMask) != 0) : value);
}
SwapReg reg_ReadNativeSetupKey({"libduel_eng.ReadNativeSetupKey", MODULE,
    setup_fn::ReadNativeSetupKey, swap_ReadNativeSetupKey, true});

/* EU +0x48574: a0=key, a1=value. A word accepts all 32 bits; a packed
 * key sets its bit for any nonzero value and clears it for zero.
 * The native body leaves r2 untouched. Do not synthesize a return. */
void swap_WriteNativeSetupKey(SwapCtx &x) {
    const auto location = locateSetupKey(x, x.arg(0));
    const uint32_t value = x.arg(1);
    auto &word = x.at<uint32_t>(location.address);
    if (!location.bitMask)
        word = value;
    else if (value)
        word |= location.bitMask;
    else
        word &= ~location.bitMask;
}
SwapReg reg_WriteNativeSetupKey({"libduel_eng.WriteNativeSetupKey", MODULE,
    setup_fn::WriteNativeSetupKey, swap_WriteNativeSetupKey, false,
    [](SwapCtx &x, Regions &out) {
        out.push_back({locateSetupKey(x, x.arg(0)).address, sizeof(uint32_t)});
    }});

/* Keep both native call boundaries: plugins can intercept key reads or
 * writes. Pass the untouched argument registers through to those calls. */
uint32_t readSetupKey(SwapCtx &x, uint32_t key) {
    return x.callLocal(setup_fn::ReadNativeSetupKey, key,
        x.arg(1), x.arg(2), x.arg(3), x.arg(4), x.arg(5), x.arg(6), x.arg(7));
}

uint32_t writeSetupKey(SwapCtx &x, uint32_t key, uint32_t value) {
    return x.callLocal(setup_fn::WriteNativeSetupKey, key, value,
        x.arg(2), x.arg(3), x.arg(4), x.arg(5), x.arg(6), x.arg(7));
}

/* EU +0x48640: read key; write only when its signed value is below the
 * requested minimum. This is not an unsigned max or a packed-bit OR.
 * The observed leaf leaves the old value in r2, even after a write. */
void swap_RaiseNativeSetupKey(SwapCtx &x) {
    const uint32_t key = x.arg(0), minimum = x.arg(1);
    GuestStack frame(x, 16);
    const uint32_t current = readSetupKey(x, key);
    x.ret(signedLess(current, minimum) ? writeSetupKey(x, key, minimum) : current);
}
SwapReg reg_RaiseNativeSetupKey({"libduel_eng.RaiseNativeSetupKey", MODULE,
    setup_fn::RaiseNativeSetupKey, swap_RaiseNativeSetupKey});

/* EU +0x48688: read, add modulo 2^32, write through the native setter.
 * Packed keys still use the setter's nonzero test, not integer storage.
 * Return the native call result; the original leaves the old value in r2. */
void swap_AddNativeSetupKey(SwapCtx &x) {
    const uint32_t key = x.arg(0), delta = x.arg(1);
    GuestStack frame(x, 16);
    const uint32_t current = readSetupKey(x, key);
    x.ret(writeSetupKey(x, key, current + delta));
}
SwapReg reg_AddNativeSetupKey({"libduel_eng.AddNativeSetupKey", MODULE,
    setup_fn::AddNativeSetupKey, swap_AddNativeSetupKey});

} // namespace
