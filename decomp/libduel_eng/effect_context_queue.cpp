/* EU request admission, context insertion and pending-to-active promotion.
 * See docs/tf1effects/CONTEXT_SCHEDULER.md. */
#include "effect_context.h"

namespace {
using namespace duel_eng;
constexpr const char *MODULE = "libduel_eng";
namespace queue_fn {
constexpr uint32_t AdmitAndQueue = offsetOf(0x09EB5640);
constexpr uint32_t Promote = offsetOf(0x09EB9654);
constexpr uint32_t SubmitCommand = 0xEFA80;
constexpr uint32_t MarkSourceSlot = 0xC0B88;
}
constexpr uint32_t kDeferredGate = 0x111C7C;
constexpr uint32_t kDeferredPlayer = 0x111C60;
constexpr uint32_t kControllerTable = 0x10C088;
constexpr uint32_t kDeferredController = 2;
constexpr uint32_t kInsertCommand = 0x14;
constexpr uint32_t kSchedulerHasActive = 0x10CF78;
constexpr uint32_t kSchedulerCursor = 0x10CF7C;

struct DeferredContextRequest {
    uint16_t mode, requestLow, requestHigh, payloadLow, payloadHigh, serial;
};
static_assert(sizeof(DeferredContextRequest) == 12, "command 0x14 payload size");

/* EU +0x49E40: packed request, serial, opaque payload. Returns admission,
 * not a receipt for queue materialization. The insertion can defer work. */
void swap_AdmitAndQueueEffectRequest(SwapCtx &x) {
    const uint32_t request = x.arg(0), serial = x.arg(1), payload = x.arg(2);
    GuestStack frame(x, 16);
    const uint32_t normalized = normalizeEffectSerial(x, request, serial);
    if (!contextCall(x, context_fn::CheckRequest, request, normalized, payload, x.arg(3))) {
        x.ret(0);
        return;
    }
    contextCall(x, context_fn::Insert, 0, request, normalized, payload);
    x.ret(1);
}
SwapReg reg_AdmitAndQueueEffectRequest({"libduel_eng.AdmitAndQueueEffectRequest", MODULE,
    queue_fn::AdmitAndQueue, swap_AdmitAndQueueEffectRequest});

/* EU +0x49BB0: mode, request, serial, payload. Zero mode appends pending;
 * nonzero mode appends active. Preserve command transport and native lack
 * of a capacity check. The returned r2 is incidental, not a queue handle. */
void swap_InsertEffectContext(SwapCtx &x) {
    const uint32_t mode = x.arg(0), request = x.arg(1), serial = x.arg(2), payload = x.arg(3);
    GuestStack frame(x, 48);
    const uint32_t normalized = normalizeEffectSerial(x, request, serial);
    if (!(request & 0xFFFFu))
        return;
    if (x.at<uint32_t>(x.addr(kDeferredGate)) &&
        x.at<uint32_t>(x.addr(kControllerTable) + 4 * x.at<uint32_t>(x.addr(kDeferredPlayer))) == kDeferredController) {
        const uint32_t packet = frame.addr() + 36;
        x.at<DeferredContextRequest>(packet) = {uint16_t(mode), uint16_t(request),
            uint16_t(request >> 16), uint16_t(payload), uint16_t(payload >> 16), uint16_t(normalized)};
        x.ret(contextCall(x, queue_fn::SubmitCommand, kInsertCommand, 0xFFFFFFFFu, packet,
                          sizeof(DeferredContextRequest)));
        return;
    }
    auto &count = x.at<uint32_t>(x.addr(mode ? kActiveCountOffset : kPendingCountOffset));
    const uint32_t entryAddress = contextAddress(x, mode ? kActiveContextOffset : kPendingContextOffset, count);
    const uint32_t clearResult = contextCall(x, context_fn::ClearBytes, entryAddress, sizeof(EffectContext), x.arg(2), x.arg(3));
    auto &entry = x.at<EffectContext>(entryAddress);
    entry.cardId = uint16_t(request);
    entry.source = uint16_t((entry.source & 0x8000u) | (request >> 31)
        | (((request >> 16) & 31u) << 1) | (((request >> 25) & 63u) << 6)
        | (((request >> 21) & 3u) << 12) | (((request >> 24) & 1u) << 14));
    entry.serialAndFlags = uint16_t((entry.serialAndFlags & 0x803Fu) | ((normalized & kContextSerialMask) << 6));
    entry.payload = payload;
    ++count; // reload after the native clear, as the original does
    if (sourceZone(entry) < kFieldZoneCount && !sourceGroup(entry)) {
        x.ret(contextCall(x, queue_fn::MarkSourceSlot, sourceOwner(entry), sourceZone(entry), 1, 1));
    } else {
        x.ret(clearResult);
    }
}
SwapReg reg_InsertEffectContext({"libduel_eng.InsertEffectContext", MODULE,
    context_fn::Insert, swap_InsertEffectContext});

/* EU +0x4DE54: reset active count, copy pending records, compact the tail.
 * At the 16-record boundary native code does not advance the
 * consumed index. Index 15 is copied to active AND retained in pending. */
void swap_PromotePendingEffectContexts(SwapCtx &x) {
    GuestStack frame(x, 16);
    auto &activeCount = x.at<uint32_t>(x.addr(kActiveCountOffset));
    auto &pendingCount = x.at<uint32_t>(x.addr(kPendingCountOffset));
    activeCount = 0;
    uint32_t consumed = 0;
    while (consumed < pendingCount) {
        contextCall(x, context_fn::CopyBytes, contextAddress(x, kActiveContextOffset, consumed),
            contextAddress(x, kPendingContextOffset, consumed), sizeof(EffectContext), x.arg(3));
        ++activeCount;
        if (static_cast<int32_t>(activeCount) >= static_cast<int32_t>(kActiveContextLimit))
            break;
        ++consumed;
    }
    if (consumed < pendingCount) {
        for (uint32_t i = 0; i < pendingCount - consumed; ++i) {
            contextCall(x, context_fn::CopyBytes, contextAddress(x, kPendingContextOffset, i),
                contextAddress(x, kPendingContextOffset, consumed + i), sizeof(EffectContext), x.arg(3));
        }
    }
    pendingCount -= consumed;
    x.at<uint32_t>(x.addr(kSchedulerCursor)) = 0;
    x.at<uint32_t>(x.addr(kSchedulerHasActive)) = static_cast<int32_t>(activeCount) > 0;
    x.ret(1);
}
SwapReg reg_PromotePendingEffectContexts({"libduel_eng.PromotePendingEffectContexts", MODULE,
    queue_fn::Promote, swap_PromotePendingEffectContexts});
} // namespace
