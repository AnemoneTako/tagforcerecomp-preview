/* Physical card identity and descriptor helpers. EU contracts: DECK_STORAGE.md. */
#include "card_descriptor.h"

namespace {
using namespace duel_eng;
constexpr const char *MODULE = "libduel_eng";
namespace descriptor_entry {
constexpr uint32_t Swap = offsetOf(0x09F49E50);
constexpr uint32_t NextSerial = offsetOf(0x09F49E78);
constexpr uint32_t FindByKey = offsetOf(0x09F4A958);
constexpr uint32_t CheckCategoryFlag = offsetOf(0x09F4A994);
}
/* a0/a1 are descriptor addresses. COP1 loads/stores are bit copies,
 * not float operations; both words must be read before either write. */
void swap_SwapDescriptorWords(SwapCtx &x) {
    auto &first = x.at<uint32_t>(x.arg(0));
    auto &second = x.at<uint32_t>(x.arg(1));
    const uint32_t a = first, b = second;
    first = b;
    second = a;
}
SwapReg reg_SwapDescriptorWords({"libduel_eng.SwapDescriptorWords", MODULE,
    descriptor_entry::Swap, swap_SwapDescriptorWords});

/* a0=player (low bit); return old counter. Increment, or restart
 * at the adjacent word plus two if the increment is >=256 unsigned. */
void swap_AdvancePlayerSerialCounter(SwapCtx &x) {
    const uint32_t record = descriptorPlayerRecord(x, x.arg(0));
    auto &counter = x.at<uint32_t>(record + kSerialCounterOffset);
    const uint32_t old = counter;
    ++counter;
    if (counter >= kSerialCounterLimit)
        counter = x.at<uint32_t>(record + kSerialRestartOffset) + 2;
    x.ret(old);
}
SwapReg reg_AdvancePlayerSerialCounter({"libduel_eng.AdvancePlayerSerialCounter", MODULE,
    descriptor_entry::NextSerial, swap_AdvancePlayerSerialCounter});

/* Forward original locator arguments; 0x1000 is the sole miss sentinel.
 * Decode the locator's three coordinate fields and call the native resolver. */
void swap_FindDescriptorByPhysicalKey(SwapCtx &x) {
    GuestStack frame(x, 16);
    const uint32_t location = descriptorCall(x, descriptor_fn::LocatePhysicalKey, x.arg(0));
    if (location == kNoPhysicalCoordinate) {
        x.ret(0);
        return;
    }
    x.ret(x.callLocal(descriptor_fn::ResolveCoordinate, location & 0xFFu,
        (location >> 8) & 0xFFu, location >> 16, x.arg(3),
        x.arg(4), x.arg(5), x.arg(6), x.arg(7)));
}
SwapReg reg_FindDescriptorByPhysicalKey({"libduel_eng.FindDescriptorByPhysicalKey", MODULE,
    descriptor_entry::FindByKey, swap_FindDescriptorByPhysicalKey});

/* a0=descriptor address. A zero classification accepts unconditionally;
 * otherwise return bit14 of the current descriptor. Predicate semantics
 * beyond the imported category gate are not established. */
void swap_CheckDescriptorCategoryFlag(SwapCtx &x) {
    const uint32_t address = x.arg(0);
    GuestStack frame(x, 16);
    const uint32_t category = descriptorCall(x, descriptor_fn::DescriptorCategoryGate,
        descriptorCardId(x, address));
    x.ret(!category || (x.at<uint16_t>(address) & kDescriptorFlag14));
}
SwapReg reg_CheckDescriptorCategoryFlag({"libduel_eng.CheckDescriptorCategoryFlag", MODULE,
    descriptor_entry::CheckCategoryFlag, swap_CheckDescriptorCategoryFlag});
} // namespace
