/* EU deterministic duel RNG scaling wrapper. The underlying RNG entry
 * stays hookable; do not duplicate the generator or advance its seed twice. */
#include "effect_program.h"

namespace {
using namespace duel_eng;
constexpr const char *kModule = "libduel_eng";
namespace fn {
constexpr uint32_t BoundedDuelRandom = offsetOf(0x09EB30B8);
}
constexpr uint32_t kRandomResultShift = 15;

/* EU +0x478B8: a0=bound; advance the native RNG once and scale its
 * 15-bit result using the low 32 bits of the product. Unsigned wrap
 * reproduces the original multiplication's low word for every bit pattern. */
void swap_BoundedDuelRandom(SwapCtx &x) {
    const uint32_t bound = x.arg(0);
    GuestStack frame(x, 16);
    const uint32_t random = x.callLocal(effect_fn::AdvanceDuelRandomState, bound,
        x.arg(1), x.arg(2), x.arg(3), x.arg(4), x.arg(5), x.arg(6), x.arg(7));
    x.ret((bound * random) >> kRandomResultShift);
}
SwapReg reg_BoundedDuelRandom({"libduel_eng.BoundedDuelRandom", kModule,
    fn::BoundedDuelRandom, swap_BoundedDuelRandom});

} // namespace
