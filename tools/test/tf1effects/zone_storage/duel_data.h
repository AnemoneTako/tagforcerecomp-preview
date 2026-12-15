#pragma once
#include <cstdint>
#include <cstring>
#include <string>
#include <vector>
#include <map>
#include <array>
#include <cassert>
struct CPU { uint32_t r[32]{}; };
struct SwapCtx {
    CPU *c;
    uint32_t base;
    std::vector<uint8_t> *memory;
    uint32_t arg(int i) const { return c->r[4+i]; }
    void ret(uint32_t v) { c->r[2]=v; }
    uint32_t addr(uint32_t off) const { return base+off; }
    uint32_t moved(uint32_t a, uint32_t b) const { return a-b+base; }
    template<class T> T &at(uint32_t a) const { assert(uint64_t(a)+sizeof(T)<=memory->size()); return *reinterpret_cast<T*>(memory->data()+a); }
    uint32_t callLocal(uint32_t fn, uint32_t a0=0, uint32_t a1=0, uint32_t a2=0, uint32_t a3=0,
                       uint32_t a4=0, uint32_t a5=0, uint32_t a6=0, uint32_t a7=0);
};
class GuestStack {
    CPU *c; uint32_t size;
public:
    GuestStack(SwapCtx &x,uint32_t n):c(x.c),size(n){c->r[29]-=n;}
    ~GuestStack(){c->r[29]+=size;}
    uint32_t addr() const{return c->r[29];}
};
struct Swap { const char *name,*module;uint32_t offset;void(*fn)(SwapCtx&); };
inline std::map<uint32_t,void(*)(SwapCtx&)> &registry(){static std::map<uint32_t,void(*)(SwapCtx&)> m;return m;}
struct SwapReg { SwapReg(const Swap &s){assert(registry().emplace(s.offset,s.fn).second);} };
namespace duel_eng {
constexpr uint32_t kModuleBase=0x09E6B800;
constexpr uint32_t offsetOf(uint32_t a){return a-kModuleBase;}
constexpr uint32_t kFieldCardSlots=0x09F79D1C,kDuelPlayerRecords=0x09F79CEC,kLocalPlayer=0x09F77884;
constexpr uint32_t kPlayerRecordStride=0xFAC,kFieldCardSlotStride=20;
constexpr uint32_t kFieldZoneCount=11,kZoneHand=11;
constexpr int32_t kSpellTrapZoneFirst=5,kFieldSpellZone=10;
constexpr uint32_t kRecordHandCount=0xC,kRecordDeckCount=0x10,kRecordGraveyardCount=0x14,kRecordExtraDeckCount=0x18,kRecordCount1C=0x1C;
constexpr uint32_t kRecordHandUidEntries=0x120,kRecordDeckUidEntries=0x3A0,kRecordExtraDeckUidEntries=0x620,kRecordGraveyardUidEntries=0x710,kRecordZoneFUidEntries=0xA80;
struct DuelCardUidEntry { uint8_t unknown00,uidLowSource; uint16_t uidHighSource; };
static_assert(sizeof(DuelCardUidEntry)==4);
inline uint32_t decodeDuelCardUid(const DuelCardUidEntry &e) {return ((uint32_t(e.uidHighSource)>>6)&0xFFu)*2+((e.uidLowSource>>5)&1u);}
struct FieldCardSlot {uint16_t cardIdAndFlags,unknown02,unknown04,unknown06,unknown08,effectListHead;uint32_t unknown0C,stateFlags;};
static_assert(sizeof(FieldCardSlot)==20);
}
