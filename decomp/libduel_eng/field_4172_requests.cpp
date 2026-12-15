/* EU +B97F4. Enumerate active ID-4172 field slots and submit group-1
 * requests, excluding the exact supplied player/zone pair. */
#include "card_descriptor.h"
#include "next_callbacks.h"
namespace {
using namespace duel_eng;
namespace ctx = duel_eng::next_callbacks;
namespace request_fn {
constexpr uint32_t Enumerate = offsetOf(0x09F24FF4);
constexpr uint32_t Admit = offsetOf(0x09EB5640);
constexpr uint32_t EligibilityReturn = offsetOf(0x09F25084);
constexpr uint32_t AdmissionReturn = offsetOf(0x09F250DC);
}
constexpr uint32_t kRequestedCard = 4172;
constexpr uint32_t kRequestGroup1 = 1u << 21;
struct SavedEnumerationRegisters {
    uint32_t s0, s1, s2, s3, s4, s5, s6, ra;
};
static_assert(sizeof(SavedEnumerationRegisters) == 32);
static_assert(offsetof(SavedEnumerationRegisters, ra) == 28);

// The original save area is guest-visible to both callees. Restore from it
// after enumeration, preserving the original stack writes as well.
class EnumerationFrame {
    SwapCtx &x_;
    GuestStack stack_;
public:
    explicit EnumerationFrame(SwapCtx &x) : x_(x), stack_(x, 32) {
        auto &saved=x.at<SavedEnumerationRegisters>(stack_.addr());
        saved={x.c->r[16],x.c->r[17],x.c->r[18],x.c->r[19],
               x.c->r[20],x.c->r[21],x.c->r[22],x.c->r[31]};
    }
    ~EnumerationFrame() {
        const auto saved=x_.at<SavedEnumerationRegisters>(stack_.addr());
        x_.c->r[16]=saved.s0; x_.c->r[17]=saved.s1;
        x_.c->r[18]=saved.s2; x_.c->r[19]=saved.s3;
        x_.c->r[20]=saved.s4; x_.c->r[21]=saved.s5;
        x_.c->r[22]=saved.s6; x_.c->r[31]=saved.ra;
    }
};
void enqueueField4172Requests(SwapCtx &x) {
    const auto excludedPlayer=x.arg(0), excludedZone=x.arg(1);
    EnumerationFrame frame(x);
    x.c->r[21]=excludedPlayer; x.c->r[20]=excludedZone;
    for(uint32_t relativeSide=0;relativeSide<2;++relativeSide) {
        // Admission can change the turn player. Reload for the second side.
        const auto player=ctx::word(x,ctx::kTurnPlayer)^relativeSide;
        const auto offset=(player&1u)*kPlayerRecordStride;
        const auto record=descriptorPlayerRecord(x,player);
        const auto requestHeader=((player&1u)<<31)|kRequestGroup1;
        x.c->r[17]=relativeSide; x.c->r[18]=0;
        x.c->r[19]=player; x.c->r[16]=record; x.c->r[22]=requestHeader;
        x.c->hi=0; x.c->lo=offset;
        x.c->r[5]=offset; x.c->r[4]=(player&1u)<<31;
        x.c->r[3]=kRequestGroup1;
        for(uint32_t zone=0;zone<5;++zone) {
            x.c->r[18]=zone;
            if(player==excludedPlayer && zone==excludedZone) {
                x.c->r[3]=zone+1<5;
                continue;
            }
            x.c->r[31]=x.addr(request_fn::EligibilityReturn);
            if(!ctx::invoke(x,fn::IsActiveFieldCardWithId,player,zone,kRequestedCard,x.arg(3))) {
                x.c->r[3]=zone+1<5;
                continue;
            }
            const auto slotRecord=record+zone*kFieldCardSlotStride;
            const auto request=requestHeader|(zone<<16)|kRequestedCard;
            const auto key=descriptorPhysicalKey(x,slotRecord+(kFieldCardSlots-kDuelPlayerRecords));
            x.c->r[2]=key; x.c->r[3]=key&1u;
            x.c->r[31]=x.addr(request_fn::AdmissionReturn);
            ctx::invoke(x,request_fn::Admit,request,key,0,x.arg(3));
            x.c->r[3]=zone+1<5;
        }
        x.c->r[18]=5;
    }
    x.c->r[3]=0;
}
SwapReg registration({"libduel_eng.EnqueueField4172Requests","libduel_eng",request_fn::Enumerate,enqueueField4172Requests});
}
