/* Duel-view functions that only hand their arguments on to a rules-engine export. */
#include "../common/swap.h"
#include "../common/ehsys.h"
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
constexpr uint32_t UnknownC6a21e9f = 0xC6A21E9F;
constexpr uint32_t UnknownB24bffeb = 0xB24BFFEB;
constexpr uint32_t UnknownDb6e242f = 0xDB6E242F;
constexpr uint32_t Unknown68950ade = 0x68950ADE;
constexpr uint32_t UnknownC86c9ff5 = 0xC86C9FF5;
constexpr uint32_t Unknown9992b977 = 0x9992B977;
constexpr uint32_t UnknownD435b42d = 0xD435B42D;
constexpr uint32_t Unknown4bf558f1 = 0x4BF558F1; /* ehsys, not mapped yet */
}  // namespace engine_export

/* The original is a bare jump to the import stub: r4..r11 reach the engine untouched and its r2 is the result. */
void forward(SwapCtx &x, uint32_t nid) { x.ret(x.callNidKeepRegs(nid)); }
template <uint32_t Nid> void swapForward(SwapCtx &x) { forward(x, Nid); }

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
SwapReg reg_ForwardEngineC6a21e9f({"libduel_draw.ForwardEngineC6a21e9f", MODULE, offsetOf(0x09A76618), swapForward<engine_export::UnknownC6a21e9f>});
SwapReg reg_ForwardEngineB24bffeb({"libduel_draw.ForwardEngineB24bffeb", MODULE, offsetOf(0x09A76620), swapForward<engine_export::UnknownB24bffeb>});
SwapReg reg_ForwardEngineDb6e242f({"libduel_draw.ForwardEngineDb6e242f", MODULE, offsetOf(0x09A766A4), swapForward<engine_export::UnknownDb6e242f>});
SwapReg reg_ForwardEngine68950ade({"libduel_draw.ForwardEngine68950ade", MODULE, offsetOf(0x09A76964), swapForward<engine_export::Unknown68950ade>});
SwapReg reg_ForwardEngineC86c9ff5({"libduel_draw.ForwardEngineC86c9ff5", MODULE, offsetOf(0x09A7696C), swapForward<engine_export::UnknownC86c9ff5>});
SwapReg reg_ForwardEngine9992b977({"libduel_draw.ForwardEngine9992b977", MODULE, offsetOf(0x09A7698C), swapForward<engine_export::Unknown9992b977>});
SwapReg reg_ForwardEngineD435b42d({"libduel_draw.ForwardEngineD435b42d", MODULE, offsetOf(0x09A76A50), swapForward<engine_export::UnknownD435b42d>});
SwapReg reg_ForwardEhsys4bf558f1First({"libduel_draw.ForwardEhsys4bf558f1First", MODULE, offsetOf(0x09A30A84), swapForward<engine_export::Unknown4bf558f1>});
SwapReg reg_ForwardEhsys4bf558f1Second({"libduel_draw.ForwardEhsys4bf558f1Second", MODULE, offsetOf(0x09A30E68), swapForward<engine_export::Unknown4bf558f1>});
SwapReg reg_ForwardSetWideScreenFlag({"libduel_draw.ForwardSetWideScreenFlag", MODULE, offsetOf(0x09A740EC), swapForward<ehsys::nid::SetWideScreenFlag>});
}  // namespace
