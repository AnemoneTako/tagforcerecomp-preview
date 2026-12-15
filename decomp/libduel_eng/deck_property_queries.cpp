/* Deck and Extra Deck property queries; imported comparison stays native. */
#include "card_descriptor.h"

namespace {
using namespace duel_eng;
constexpr const char *MODULE = "libduel_eng";
namespace deck_query_entry {
constexpr uint32_t FindDeck = offsetOf(0x09F4B01C);
constexpr uint32_t FindExtra = offsetOf(0x09F4B0A8);
}
/* Pass the full property argument, including high bits; return the first
 * matching index or the native all-ones sentinel. Zero IDs are not skipped. */
void swap_FindDeckProperty(SwapCtx &x) { x.ret(findImportedProperty(x, kDeckStorage)); }
void swap_FindExtraDeckProperty(SwapCtx &x) { x.ret(findImportedProperty(x, kExtraDeckStorage)); }
SwapReg reg_FindDeckProperty({"libduel_eng.FindDeckImportedProperty", MODULE,
    deck_query_entry::FindDeck, swap_FindDeckProperty});
SwapReg reg_FindExtraDeckProperty({"libduel_eng.FindExtraDeckImportedProperty", MODULE,
    deck_query_entry::FindExtra, swap_FindExtraDeckProperty});
} // namespace
