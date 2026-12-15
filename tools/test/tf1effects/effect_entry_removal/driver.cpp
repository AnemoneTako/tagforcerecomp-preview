#include "common/swap.h"
#include <array>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <random>
#include <vector>
#undef TRC
#undef HOOK
#define TRC(a) ((void)0)
#define HOOK(a) ((void)0)
void libduel_eng_f_09f62e44(CPU *);
#include "removal_originals.inc"
uint8_t *g_mem;
static Swap swap;
void decomp_register(const Swap &s) { swap = s; }
using Trace = std::array<uint32_t, 34>;
static std::vector<Trace> trace;
static std::mt19937 calls;
void psp_call(CPU *c, uint32_t address) {
  if (address != 0x09f65a78)
    std::abort();
  std::memset(mem_ptr(c->r[4]), int(c->r[5]), c->r[6]);
  const auto result = c->r[4];
  for (unsigned j = 2; j <= 15; ++j)
    c->r[j] = calls();
  c->hi = calls();
  c->lo = calls();
  c->r[2] = result;
}
void libduel_eng_f_09f62e44(CPU *c) {
  Trace t{};
  std::memcpy(t.data(), c->r, 128);
  t[32] = c->hi;
  t[33] = c->lo;
  trace.push_back(t);
  originalClear(c);
}
uint32_t SwapCtx::callLocal(uint32_t off, uint32_t a0, uint32_t a1, uint32_t a2,
                            uint32_t a3, uint32_t a4, uint32_t a5, uint32_t a6,
                            uint32_t a7) {
  if (off != 0xf7644)
    std::abort();
  const uint32_t args[] = {a0, a1, a2, a3, a4, a5, a6, a7};
  std::memcpy(c->r + 4, args, sizeof(args));
  libduel_eng_f_09f62e44(c);
  return c->r[2];
}
static void half(uint32_t a, uint16_t v) { std::memcpy(mem_ptr(a), &v, 2); }
int main() {
  constexpr uint32_t table = 0x09f79cec, entries = 0x09f7c458, ids = 0x09f7bc58,
                     special = 0x09f77da0, sp = 0x08810000;
  g_mem = static_cast<uint8_t *>(std::calloc(0x10000000, 1));
  if (!g_mem)
    return 2;
  std::mt19937 rng(13510);
  for (unsigned i = 0; i < 8192; ++i) {
    uint32_t index = i % 515;
    if (index == 512)
      index = 65535;
    else if (index == 513)
      index = 0x40000000;
    else if (index == 514)
      index = UINT32_MAX;
    const auto target = entries + index * 8;
    std::array<uint8_t, 0x4000> before;
    for (auto &b : before)
      b = rng();
    std::memcpy(mem_ptr(table), before.data(), before.size());
    for (unsigned p = 0; p < 2; ++p) {
      for (unsigned z = 0; z < 12; ++z)
        half(table + p * 4012 + 58 + z * 20,
             static_cast<uint16_t>((i + z) % 3 ? index : rng()));
      half(special + 206 + p * 20,
           static_cast<uint16_t>((i + p) & 1 ? index : rng()));
    }
    for (unsigned j = 1; j < 512; ++j) {
      half(ids + j * 4 + 2, static_cast<uint16_t>((i + j) % 3 ? index : rng()));
      half(entries + j * 8 + 6,
           static_cast<uint16_t>((i + j) % 3 ? index : rng()));
    }
    uint8_t targetBefore[8];
    for (auto &b : targetBefore)
      b = rng();
    std::memcpy(mem_ptr(target), targetBefore, 8);
    std::memcpy(before.data(), mem_ptr(table), before.size());
    uint8_t specialBefore[22];
    std::memcpy(specialBefore, mem_ptr(special + 206), 22);
    uint8_t stackBefore[16];
    for (auto &b : stackBefore)
      b = rng();
    std::memcpy(mem_ptr(sp - 16), stackBefore, 16);
    CPU original{};
    original.mem = g_mem;
    for (auto &r : original.r)
      r = rng();
    original.r[0] = 0;
    original.r[4] = index;
    original.r[29] = sp;
    original.hi = rng();
    original.lo = rng();
    CPU actual = original;
    trace.clear();
    calls.seed(i);
    libduel_eng_f_09f442e0(&original);
    const auto expectedTrace = trace;
    std::array<uint8_t, 0x4000> after;
    std::memcpy(after.data(), mem_ptr(table), after.size());
    uint8_t targetAfter[8], specialAfter[22], stackAfter[16];
    std::memcpy(targetAfter, mem_ptr(target), 8);
    std::memcpy(specialAfter, mem_ptr(special + 206), 22);
    std::memcpy(stackAfter, mem_ptr(sp - 16), 16);
    std::memcpy(mem_ptr(table), before.data(), before.size());
    std::memcpy(mem_ptr(target), targetBefore, 8);
    std::memcpy(mem_ptr(special + 206), specialBefore, 22);
    std::memcpy(mem_ptr(sp - 16), stackBefore, 16);
    trace.clear();
    calls.seed(i);
    SwapCtx x{&actual, nullptr, 0x09e6b800};
    Regions regions;
    swap.regions(x, regions);
    swap.fn(x);
    const auto covered = [&](uint32_t address) {
      for (const auto &region : regions)
        if (uint64_t(address) >= region.first &&
            uint64_t(address) < uint64_t(region.first) + region.second)
          return true;
      return false;
    };
    const auto checkWrites = [&](uint32_t address, const uint8_t *old,
                                 size_t count) {
      for (size_t j = 0; j < count; ++j)
        if (old[j] != mem_ptr(address)[j] && !covered(address + uint32_t(j)))
          return false;
      return true;
    };
    if (!checkWrites(table, before.data(), before.size()) ||
        !checkWrites(target, targetBefore, sizeof(targetBefore)) ||
        !checkWrites(special + 206, specialBefore, sizeof(specialBefore)) ||
        !checkWrites(sp - 16, stackBefore, sizeof(stackBefore)))
      return 6;
    if (expectedTrace != trace ||
        std::memcmp(original.r, actual.r, sizeof(actual.r)) ||
        original.hi != actual.hi || original.lo != actual.lo ||
        std::memcmp(after.data(), mem_ptr(table), after.size()) ||
        std::memcmp(targetAfter, mem_ptr(target), 8) ||
        std::memcmp(specialAfter, mem_ptr(special + 206), 22) ||
        std::memcmp(stackAfter, mem_ptr(sp - 16), 16)) {
      std::fprintf(stderr, "case%u index%x\n", i, index);
      for (unsigned j = 0; j < 32; ++j)
        if (original.r[j] != actual.r[j])
          std::fprintf(stderr, "r%u %x %x\n", j, original.r[j], actual.r[j]);
      return 4;
    }
  }
  std::free(g_mem);
  std::puts("8192 differential removal cases, zero differences");
}
