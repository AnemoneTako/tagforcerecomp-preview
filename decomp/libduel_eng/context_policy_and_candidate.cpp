/* EU context subtype policy and selected-coordinate candidate gate.
 * Names describe the verified contracts, without assigning card effects. */
#include "card_descriptor.h"
#include "next_callbacks.h"
namespace {
using namespace duel_eng;
namespace ctx = duel_eng::next_callbacks;
namespace policy_fn {
constexpr uint32_t GroupAndSubtype = offsetOf(0x09EB5EAC);
constexpr uint32_t SelectedCandidate = offsetOf(0x09EC29A0);
constexpr uint32_t CardSubtype = 0xFC108;
constexpr uint32_t CandidateGate = 0xE80AC;
constexpr uint32_t CandidateReject = 0xE7FD8;
constexpr uint32_t CategoryReturn = offsetOf(0x09EB5EFC);
constexpr uint32_t SubtypeReturn = offsetOf(0x09EB5F14);
constexpr uint32_t GateReturn = offsetOf(0x09EC2A78);
constexpr uint32_t RejectReturn = offsetOf(0x09EC2A94);
} // namespace policy_fn
struct PolicySavedRegisters {
  uint32_t unknown00[2], s0, ra;
};
struct CandidateSavedRegisters {
  uint32_t s0, s1, s2, ra;
};
static_assert(sizeof(PolicySavedRegisters) == 16 &&
              offsetof(PolicySavedRegisters, s0) == 8);
static_assert(sizeof(CandidateSavedRegisters) == 16 &&
              offsetof(CandidateSavedRegisters, ra) == 12);
class PolicyFrame {
  SwapCtx &x_;
  GuestStack frame_;

public:
  explicit PolicyFrame(SwapCtx &x) : x_(x), frame_(x, 16) {
    auto &saved = x.at<PolicySavedRegisters>(frame_.addr());
    saved.s0 = x.c->r[16];
    saved.ra = x.c->r[31];
  }
  ~PolicyFrame() {
    const auto &saved = x_.at<PolicySavedRegisters>(frame_.addr());
    x_.c->r[16] = saved.s0;
    x_.c->r[31] = saved.ra;
  }
};
class CandidateFrame {
  SwapCtx &x_;
  GuestStack frame_;

public:
  explicit CandidateFrame(SwapCtx &x) : x_(x), frame_(x, 16) {
    x.at<CandidateSavedRegisters>(frame_.addr()) = {x.c->r[16], x.c->r[17],
                                                    x.c->r[18], x.c->r[31]};
  }
  ~CandidateFrame() {
    const auto saved = x_.at<CandidateSavedRegisters>(frame_.addr());
    x_.c->r[16] = saved.s0;
    x_.c->r[17] = saved.s1;
    x_.c->r[18] = saved.s2;
    x_.c->r[31] = saved.ra;
  }
};
void passesContextGroupAndSubtypePolicy(SwapCtx &x) {
  const auto context = x.arg(0);
  PolicyFrame frame(x);
  x.c->r[16] = context;
  x.c->r[3] = (ctx::sourceHigh(x, context) >> 4) & 3u;
  if (x.c->r[3] == 2)
    return x.ret(0);
  if (x.at<uint8_t>(context + 4) & 8u)
    return x.ret(1);
  x.ret(0);
  x.c->r[31] = x.addr(policy_fn::CategoryReturn);
  if (ctx::first(x, descriptor_fn::IsMonsterId, ctx::card(x, context)))
    return x.ret(0);
  x.c->r[31] = x.addr(policy_fn::SubtypeReturn);
  const auto subtype =
      ctx::first(x, policy_fn::CardSubtype, ctx::card(x, context));
  x.c->r[3] = 4;
  if (subtype == 4)
    return x.ret(0);
  x.c->r[3] = 3;
  if (subtype == 3)
    return x.ret(0);
  x.c->r[3] = 2;
  if (subtype == 2)
    return x.ret(0);
  const auto id = ctx::card(x, context);
  x.c->r[3] = id;
  switch (id) {
  case 6761:
  case 6680:
  case 6528:
  case 5532:
  case 5396:
  case 4664:
  case 4657:
    return x.ret((x.at<uint8_t>(context + 4) >> 2) & 1u);
  case 6819:
  case 5120:
  case 4354:
  case 4078:
    return x.ret(0);
  default:
    return x.ret(1);
  }
}
void selectedOtherFaceUpCandidate(SwapCtx &x) {
  const auto context = x.arg(0), player = x.arg(1), zone = x.arg(2);
  CandidateFrame frame(x);
  x.c->r[16] = zone;
  x.c->r[17] = player;
  x.c->r[18] = context;
  if (ctx::owner(x, context) == player || static_cast<int32_t>(zone) >= 5)
    return x.ret(0);
  const auto playerOffset = (player & 1u) * kPlayerRecordStride;
  const auto zoneOffset = zone * kFieldCardSlotStride;
  const auto slot = descriptorPlayerRecord(x, player) +
                    (kFieldCardSlots - kDuelPlayerRecords) + zoneOffset;
  x.c->r[3] = playerOffset;
  x.c->r[7] = zoneOffset;
  x.c->hi = 0;
  x.c->lo = playerOffset;
  if (!descriptorCardId(x, slot) || !x.at<uint16_t>(slot + kSlotFaceUp))
    return x.ret(0);
  constexpr uint32_t selectedPlayer = 0x10C5A0, selectedZone = 0x10C5BC;
  if (ctx::word(x, selectedPlayer) != player)
    return x.ret(0);
  const auto selected = ctx::word(x, selectedZone);
  if (selected != zone)
    return x.ret(0);
  x.ret(selected);
  x.c->r[31] = x.addr(policy_fn::GateReturn);
  if (!ctx::call(x, policy_fn::CandidateGate))
    return x.ret(0);
  x.c->r[31] = x.addr(policy_fn::RejectReturn);
  x.ret(ctx::invoke(x, policy_fn::CandidateReject, context, player, zone,
                    x.arg(3)) == 0);
}
SwapReg groupPolicy({"libduel_eng.PassesContextGroupAndSubtypePolicy",
                     "libduel_eng", policy_fn::GroupAndSubtype,
                     passesContextGroupAndSubtypePolicy});
SwapReg candidate({"libduel_eng.SelectedOtherFaceUpCandidate", "libduel_eng",
                   policy_fn::SelectedCandidate, selectedOtherFaceUpCandidate});
} // namespace
