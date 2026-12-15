/* Standalone host test double for the existing shared contextCall interface. */
#pragma once
#include "duel_data.h"
namespace duel_eng {
inline uint32_t contextCall(SwapCtx &x,uint32_t fn,uint32_t a0,uint32_t a1,uint32_t a2,uint32_t a3){return x.callLocal(fn,a0,a1,a2,a3,x.arg(4),x.arg(5),x.arg(6),x.arg(7));}
}
