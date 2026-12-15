/* Deck and Extra Deck storage: preserve native helper boundaries and order. */
#include "card_descriptor.h"

namespace {
using namespace duel_eng;
constexpr const char *MODULE = "libduel_eng";
namespace deck_entry {
constexpr uint32_t PushFront = offsetOf(0x09F4AE24);
constexpr uint32_t AppendDeck = offsetOf(0x09F4AECC);
constexpr uint32_t AppendExtra = offsetOf(0x09F4AF30);
constexpr uint32_t Shuffle = offsetOf(0x09F4AF94);
}
/* a0=player, a1=source descriptor pointer. Shift from the tail first;
 * native code increments count before copying the final descriptor. */
void swap_PushDeckDescriptorToFront(SwapCtx &x) {
    const uint32_t record = descriptorPlayerRecord(x, x.arg(0)), source = x.arg(1);
    GuestStack frame(x, 32);
    auto &count = zoneCount(x, record, kDeckStorage);
    for (uint32_t i = count; static_cast<int32_t>(i) > 0; --i) {
        copyDescriptor(x, descriptorAddress(record, kDeckStorage, i),
            descriptorAddress(record, kDeckStorage, i-1), record + (i-1)*4);
    }
    ++count;
    copyDescriptor(x, descriptorAddress(record, kDeckStorage, 0), source, count);
}
SwapReg reg_PushDeckDescriptorToFront({"libduel_eng.PushDeckDescriptorToFront", MODULE,
    deck_entry::PushFront, swap_PushDeckDescriptorToFront});

/* Both append routines write at the counted end, then reload/increment
 * count. No capacity check and no independent success return. */
void appendDescriptor(SwapCtx &x, ZoneStorage zone) {
    const uint32_t record = descriptorPlayerRecord(x, x.arg(0)), source = x.arg(1);
    GuestStack frame(x, 16);
    auto &count = zoneCount(x, record, zone);
    copyDescriptor(x, descriptorAddress(record, zone, count), source, record + count*4);
    ++count;
}
void swap_AppendDeckDescriptor(SwapCtx &x) { appendDescriptor(x, kDeckStorage); }
void swap_AppendExtraDeckDescriptor(SwapCtx &x) { appendDescriptor(x, kExtraDeckStorage); }
SwapReg reg_AppendDeckDescriptor({"libduel_eng.AppendDeckDescriptor", MODULE,
    deck_entry::AppendDeck, swap_AppendDeckDescriptor});
SwapReg reg_AppendExtraDeckDescriptor({"libduel_eng.AppendExtraDeckDescriptor", MODULE,
    deck_entry::AppendExtra, swap_AppendExtraDeckDescriptor});

/* Descending shuffle, including the final index-zero draw/swap. Use the
 * native bounded RNG and swap so their hooks and state changes remain. */
void swap_PermuteDeckDescriptors(SwapCtx &x) {
    const uint32_t record = descriptorPlayerRecord(x, x.arg(0));
    const uint32_t playerStride = (x.arg(0) & 1u) * kPlayerRecordStride;
    GuestStack frame(x, 16);
    x.c->r[5] = playerStride; // initial residual a1 at the RNG entry
    for (uint32_t i = zoneCount(x, record, kDeckStorage)-1; static_cast<int32_t>(i) >= 0; --i) {
        const uint32_t selected = descriptorCall(x, descriptor_fn::BoundedRandom, i+1);
        swapDescriptor(x, descriptorAddress(record, kDeckStorage, i),
            descriptorAddress(record, kDeckStorage, selected), record + selected*4);
    }
}
SwapReg reg_PermuteDeckDescriptors({"libduel_eng.PermuteDeckDescriptors", MODULE,
    deck_entry::Shuffle, swap_PermuteDeckDescriptors});
} // namespace
