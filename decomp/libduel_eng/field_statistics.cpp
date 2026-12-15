/* Native field-statistic accessors; the underlying calculation stays native. */
#include "duel_data.h"

namespace {
using namespace duel_eng;
constexpr const char *MODULE = "libduel_eng";
namespace fn {
constexpr uint32_t ReadCalculatedAttack = offsetOf(0x09F5A204);
constexpr uint32_t ReadCalculatedDefense = offsetOf(0x09F5A244);
constexpr uint32_t CalculateFieldCardStatistics = offsetOf(0x09F56DA8);
}
constexpr uint32_t kOutputInFrame = 0x14;
constexpr uint32_t kAttackInOutput = 0x14;
constexpr uint32_t kDefenseInOutput = 0x18;

/* a0=player, a1=position. Native calculator writes the output buffer.
 * Do not substitute base card statistics or mark this callback path pure. */
uint32_t readCalculatedStat(SwapCtx &x, uint32_t outputOffset) {
    GuestStack frame(x, 0x40);
    const uint32_t output = frame.addr() + kOutputInFrame;
    x.callLocal(fn::CalculateFieldCardStatistics, x.arg(0), x.arg(1), output,
        x.arg(3), x.arg(4), x.arg(5), x.arg(6), x.arg(7));
    return x.at<uint32_t>(output + outputOffset);
}
void swap_ReadCalculatedAttack(SwapCtx &x) { x.ret(readCalculatedStat(x, kAttackInOutput)); }
SwapReg reg_ReadCalculatedAttack({"libduel_eng.ReadCalculatedAttack", MODULE,
    fn::ReadCalculatedAttack, swap_ReadCalculatedAttack});

void swap_ReadCalculatedDefense(SwapCtx &x) { x.ret(readCalculatedStat(x, kDefenseInOutput)); }
SwapReg reg_ReadCalculatedDefense({"libduel_eng.ReadCalculatedDefense", MODULE,
    fn::ReadCalculatedDefense, swap_ReadCalculatedDefense});
} // namespace
