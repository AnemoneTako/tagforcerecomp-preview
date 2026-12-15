/* EU request-to-context adapter. See docs/tf1effects/ADMISSION_OPERANDS.md. */
#include "duel_data.h"

namespace {
using namespace duel_eng;
constexpr const char *MODULE = "libduel_eng";
namespace fn {
constexpr uint32_t BuildAdmissionContextAndCheck = offsetOf(0x09ED12E0);
constexpr uint32_t EvaluateEffectAdmission = offsetOf(0x09ED0CB0);
}
constexpr uint32_t kContextSize = 24;
constexpr uint32_t kContextInFrame = 0x18;
constexpr uint32_t kSerialMask = 0x1FF;

/* a0=packed request, a1=serial, a2=payload; r2=admission result.
 * The native frame has a 24-byte zero-initialized context. The request's
 * bit 23 is deliberately omitted. The callee owns the admission policy. */
void swap_BuildAdmissionContextAndCheck(SwapCtx &x) {
    const uint32_t request = x.arg(0), serial = x.arg(1), payload = x.arg(2);
    GuestStack frame(x, 0x30);
    const uint32_t context = frame.addr() + kContextInFrame;
    for (uint32_t i = 0; i < kContextSize; ++i)
        x.at<uint8_t>(context + i) = 0;
    const uint32_t side = request >> 31;
    const uint32_t sourceWithoutEvent = side | (((request >> 16) & 31u) << 1)
        | (((request >> 21) & 3u) << 12) | (((request >> 24) & 1u) << 14);
    const uint32_t sourceEvent = sourceWithoutEvent | (((request >> 25) & 63u) << 6);
    x.at<uint16_t>(context) = uint16_t(request);
    x.at<uint16_t>(context + 2) = uint16_t(sourceEvent);
    x.at<uint16_t>(context + 4) = uint16_t((serial & kSerialMask) << 6);
    x.at<uint32_t>(context + 20) = payload;
    // Preserve the incidental a2/a3 values at the original call boundary.
    x.ret(x.callLocal(fn::EvaluateEffectAdmission, context, 0, sourceWithoutEvent,
        side, x.arg(4), x.arg(5), x.arg(6), x.arg(7)));
}
SwapReg reg_BuildAdmissionContextAndCheck({"libduel_eng.BuildAdmissionContextAndCheck", MODULE,
    fn::BuildAdmissionContextAndCheck, swap_BuildAdmissionContextAndCheck});
} // namespace
