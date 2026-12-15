/* Native packet production and small consumer boundaries. */
#include "native_adapter_helpers.h"
namespace {
using namespace duel_eng;
using namespace duel_eng::native_adapter;
constexpr const char *MODULE = "libduel_eng";
constexpr uint32_t kActivePacket=0x10D0C0,kActiveFlag=0x10D8CC;
constexpr uint32_t kModeBits=0x110444,kResultKind=0x111C9C,kResultSide=0x111CA0,kHostCall=0xF7588;
void swap_Queue2B(SwapCtx &x) {
    const uint32_t cmd=commandFor(0x2B,x.arg(0)); enqueue(x,cmd,uint16_t(x.arg(1)),1,0,cmd);
}
/* Saturation is signed: negative words are not clamped before truncation. */
void swap_Queue26(SwapCtx &x) {
    const uint32_t cmd=commandFor(0x26,x.arg(0)), value=static_cast<int32_t>(x.arg(1))>=65536?65535u:x.arg(1);
    enqueue(x,cmd,uint16_t(value),0,0,cmd);
}
void swap_Queue33(SwapCtx &x) {
    const uint32_t cmd=commandFor(0x33,x.arg(0)), desc=x.arg(1), flag=x.arg(2)!=0;
    const uint32_t key=((x.at<uint16_t>(desc+2)>>6)&255u)*2+((x.at<uint8_t>(desc+1)>>5)&1u);
    enqueue(x,cmd,14,flag,key,key);
}
void swap_RequestHandIndex(SwapCtx &x) {
    GuestStack frame(x,16);
    const uint32_t player=x.arg(0), index=x.arg(1);
    if (static_cast<int32_t>(index)<0) return;
    const uint32_t desc=contextCall(x,0xD761C,player,11,index,x.arg(3));
    x.ret(x.callLocal(0xC31CC,player,desc,0,14,0,1,x.arg(6),x.arg(7)));
}
void swap_ConsumeHost9And24(SwapCtx &x) {
    GuestStack frame(x,16);
    const uint32_t bit=x.at<uint16_t>(x.addr(kActivePacket))&0x8000u;
    x.ret(bit); contextCall(x,kHostCall,9,bit!=0,0,0);
    contextCall(x,kHostCall,0x24,0,0,0); x.at<uint32_t>(x.addr(kActiveFlag))=0;
}
void swap_ConsumeReset42And45(SwapCtx &x) {
    GuestStack frame(x,16);
    contextCall(x,0x42BCC,0,x.arg(1),x.arg(2),x.arg(3));
    contextCall(x,0x45894,0,x.arg(1),x.arg(2),x.arg(3));
    x.at<uint32_t>(x.addr(kActiveFlag))=0;
}
void swap_ConsumeResult6(SwapCtx &x) {
    x.at<uint32_t>(x.addr(kResultKind))=6;
    x.at<uint32_t>(x.addr(kResultSide))=1u-(x.at<uint16_t>(x.addr(kActivePacket+2))&1u);
    x.at<uint32_t>(x.addr(kActiveFlag))=0;
    x.at<uint32_t>(x.addr(kModeBits))|=1u;
}
void swap_ConsumeResult9(SwapCtx &x) {
    GuestStack frame(x,16);
    contextCall(x,0x42BCC,0,x.arg(1),x.arg(2),x.arg(3));
    x.at<uint32_t>(x.addr(kResultKind))=9; x.at<uint32_t>(x.addr(kResultSide))=0;
    x.at<uint32_t>(x.addr(kActiveFlag))=0;
}
void swap_ForwardMode10(SwapCtx &x) { x.ret(contextCall(x,0xC1884,x.arg(0),x.arg(1),x.arg(2),10)); }
void swap_ForwardFlag1(SwapCtx &x) { x.ret(contextCall(x,0xC4250,x.arg(0),x.arg(1),1,x.arg(3))); }
SwapReg reg_Queue2B({"libduel_eng.QueueCommand2BMode1", MODULE, 0xBD28C, swap_Queue2B});
SwapReg reg_Queue26({"libduel_eng.QueueCommand26Saturated", MODULE, 0xBD2B0, swap_Queue26});
SwapReg reg_Queue33({"libduel_eng.QueueCommand33GraveyardKey", MODULE, 0xC40F4, swap_Queue33});
SwapReg reg_RequestHand({"libduel_eng.RequestHandIndexToDestination14", MODULE, 0xC3B18, swap_RequestHandIndex});
SwapReg reg_ConsumeHost9And24({"libduel_eng.ConsumeHost9And24", MODULE, 0xCE2D4, swap_ConsumeHost9And24});
SwapReg reg_ConsumeReset({"libduel_eng.ConsumeReset42And45", MODULE, 0xCEC70, swap_ConsumeReset42And45});
SwapReg reg_ConsumeResult6({"libduel_eng.ConsumeResult6", MODULE, 0xCED80, swap_ConsumeResult6});
SwapReg reg_ConsumeResult9({"libduel_eng.ConsumeResult9", MODULE, 0xCEE44, swap_ConsumeResult9});
SwapReg reg_ForwardMode10({"libduel_eng.ForwardC1884Mode10", MODULE, 0xC187C, swap_ForwardMode10});
SwapReg reg_ForwardFlag1({"libduel_eng.ForwardC4250Flag1", MODULE, 0xC4248, swap_ForwardFlag1});
}
