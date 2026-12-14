/* Duel-view functions that only hand their arguments on to a rules-engine export. */
#include "../common/swap.h"
#include "draw_data.h"

#define MODULE "libduel_draw"

namespace {
using namespace duel_draw;

/* Engine exports whose meaning is not mapped yet; the names carry the NID. */
namespace engine_export {
constexpr uint32_t Unknown46cf5933 = 0x46CF5933;
constexpr uint32_t Unknown60bd53ff = 0x60BD53FF;
constexpr uint32_t UnknownFc108c9f = 0xFC108C9F;
constexpr uint32_t Unknown4098e426 = 0x4098E426;
constexpr uint32_t UnknownB90f3b4e = 0xB90F3B4E;
constexpr uint32_t Unknown22f6cbd9 = 0x22F6CBD9;
constexpr uint32_t UnknownE9a64bdf = 0xE9A64BDF;
}  // namespace engine_export

/* The original is a bare jump to the import stub: r4..r11 reach the engine untouched and its r2 is the result. */
void forward(SwapCtx &x, uint32_t nid) { x.ret(x.callNidKeepRegs(nid)); }

void swap_ForwardEngine46cf5933(SwapCtx &x) { forward(x, engine_export::Unknown46cf5933); }
void swap_ForwardEngine60bd53ff(SwapCtx &x) { forward(x, engine_export::Unknown60bd53ff); }
void swap_ForwardEngineFc108c9f(SwapCtx &x) { forward(x, engine_export::UnknownFc108c9f); }
void swap_ForwardEngine4098e426(SwapCtx &x) { forward(x, engine_export::Unknown4098e426); }
void swap_ForwardEngineB90f3b4e(SwapCtx &x) { forward(x, engine_export::UnknownB90f3b4e); }
void swap_ForwardEngine22f6cbd9(SwapCtx &x) { forward(x, engine_export::Unknown22f6cbd9); }
void swap_ForwardEngineE9a64bdf(SwapCtx &x) { forward(x, engine_export::UnknownE9a64bdf); }

SwapReg reg_ForwardEngine46cf5933({"libduel_draw.ForwardEngine46cf5933", MODULE, offsetOf(0x09A76974), swap_ForwardEngine46cf5933});
SwapReg reg_ForwardEngine60bd53ff({"libduel_draw.ForwardEngine60bd53ff", MODULE, offsetOf(0x09A7697C), swap_ForwardEngine60bd53ff});
SwapReg reg_ForwardEngineFc108c9f({"libduel_draw.ForwardEngineFc108c9f", MODULE, offsetOf(0x09A76984), swap_ForwardEngineFc108c9f});
SwapReg reg_ForwardEngine4098e426({"libduel_draw.ForwardEngine4098e426", MODULE, offsetOf(0x09A76994), swap_ForwardEngine4098e426});
SwapReg reg_ForwardEngineB90f3b4e({"libduel_draw.ForwardEngineB90f3b4e", MODULE, offsetOf(0x09A7699C), swap_ForwardEngineB90f3b4e});
SwapReg reg_ForwardEngine22f6cbd9({"libduel_draw.ForwardEngine22f6cbd9", MODULE, offsetOf(0x09A769EC), swap_ForwardEngine22f6cbd9});
SwapReg reg_ForwardEngineE9a64bdf({"libduel_draw.ForwardEngineE9a64bdf", MODULE, offsetOf(0x09A76A48), swap_ForwardEngineE9a64bdf});
}  // namespace
