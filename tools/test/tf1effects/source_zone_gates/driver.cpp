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
void libduel_eng_f_09f4d840(CPU *);
void libduel_eng_f_09e81394(CPU *);
void libduel_eng_f_09e727f8(CPU *);
void libduel_eng_f_09e81344(CPU *);
void libduel_eng_f_09f4dd80(CPU *);
void libduel_eng_f_09f4dc3c(CPU *);
void libduel_eng_f_09ed2fa4(CPU *);
void libduel_eng_f_09e6ec40(CPU *);
void libduel_eng_f_09f4d758(CPU *);
void libduel_eng_f_09f4db54(CPU *);
void libduel_eng_f_09e715ec(CPU *);
void libduel_eng_f_09e83438(CPU *);
void libduel_eng_f_09e8485c(CPU *);
void libduel_eng_f_09e9d5dc(CPU *);
void libduel_eng_f_09e813e0(CPU *);
void libduel_eng_f_09e848bc(CPU *);
#include "source_zone_originals.inc"
uint8_t *g_mem;
static std::vector<Swap> &registeredSwaps() {
  static std::vector<Swap> values;
  return values;
}
void decomp_register(const Swap &s) { registeredSwaps().push_back(s); }
using Trace = std::array<uint32_t, 35>;
static std::vector<Trace> trace;
static std::mt19937 calls;
static unsigned vectorIndex;
static void invoke(CPU *c, uint32_t fn) {
  Trace t{};
  t[0] = fn;
  std::memcpy(t.data() + 1, c->r, sizeof(c->r));
  t[33] = c->hi;
  t[34] = c->lo;
  trace.push_back(t);
  const uint32_t boundaries[] = {0,          1,           2,          3,
                                 UINT32_MAX, 0x80000000u, 0x7fffffffu};
  unsigned divisor = 1;
  for (unsigned j = 1; j < trace.size(); ++j)
    divisor *= 7;
  const uint32_t result = boundaries[(vectorIndex / divisor) % 7];
  for (unsigned j = 2; j <= 15; ++j)
    c->r[j] = calls();
  c->hi = calls();
  c->lo = calls();
  c->r[2] = result;
  constexpr uint16_t ids[] = {6761, 6680, 6528, 5532, 5396, 4664,
                              4657, 6819, 5120, 4354, 4078, 4172};
  const auto id = ids[calls() % 12];
  SH(0x08801000, id);
  SB(0x08801004, calls());
  SB(0x08801002, calls());
}
void psp_call(CPU *c, uint32_t address) { invoke(c, address - 0x09e6b800); }
void libduel_eng_f_09f4d840(CPU *c) { invoke(c, 0xe2040); }
void libduel_eng_f_09e727f8(CPU *c) { invoke(c, 0x6ff8); }
void libduel_eng_f_09e81344(CPU *c) { invoke(c, 0x15b44); }
void libduel_eng_f_09f4dd80(CPU *c) { invoke(c, 0xe2580); }
void libduel_eng_f_09f4dc3c(CPU *c) { invoke(c, 0xe243c); }
void libduel_eng_f_09ed2fa4(CPU *c) { invoke(c, 0x677a4); }
void libduel_eng_f_09e6ec40(CPU *c) { invoke(c, 0x3440); }
void libduel_eng_f_09f4d758(CPU *c) { invoke(c, 0xe1f58); }
void libduel_eng_f_09e715ec(CPU *c) { invoke(c, 0x5dec); }
void libduel_eng_f_09e83438(CPU *c) { invoke(c, 0x17c38); }
void libduel_eng_f_09e8485c(CPU *c) { invoke(c, 0x1905c); }
void libduel_eng_f_09e9d5dc(CPU *c) { invoke(c, 0x31ddc); }
void libduel_eng_f_09e813e0(CPU *c) { invoke(c, 0x15be0); }
void libduel_eng_f_09e848bc(CPU *c) { invoke(c, 0x190bc); }
[[maybe_unused]] static void record(CPU *c, uint32_t off) {
  Trace t{};
  t[0] = off;
  std::memcpy(t.data() + 1, c->r, sizeof(c->r));
  t[33] = c->hi;
  t[34] = c->lo;
  trace.push_back(t);
}
void libduel_eng_f_09f4db54(CPU *c) {
#ifdef TF_REAL_CALLBACK_DEPENDENCIES
  record(c, 0xe2354);
  originalOccupiedCount(c);
#else
  invoke(c, 0xe2354);
#endif
}
void libduel_eng_f_09e81394(CPU *c) {
#ifdef TF_REAL_CALLBACK_DEPENDENCIES
  record(c, 0x15b94);
  originalZoneGate(c);
#else
  invoke(c, 0x15b94);
#endif
}
uint32_t SwapCtx::callLocal(uint32_t off, uint32_t a0, uint32_t a1, uint32_t a2,
                            uint32_t a3, uint32_t a4, uint32_t a5, uint32_t a6,
                            uint32_t a7) {
  const uint32_t args[] = {a0, a1, a2, a3, a4, a5, a6, a7};
  std::memcpy(c->r + 4, args, sizeof(args));
  if (off == 0xe2354)
    libduel_eng_f_09f4db54(c);
  else if (off == 0x15b94) {
#ifdef TF_REAL_CALLBACK_DEPENDENCIES
    record(c, off);
    bool found = false;
    for (const auto &s : registeredSwaps())
      if (s.offset == off) {
        SwapCtx nested{c, nullptr, this->base};
        s.fn(nested);
        found = true;
        break;
      }
    if (!found)
      std::abort();
#else
    libduel_eng_f_09e81394(c);
#endif
  } else
    invoke(c, off);
  return c->r[2];
}
static void word(uint32_t a, uint32_t v) { std::memcpy(mem_ptr(a), &v, 4); }
int main() {
  g_mem = static_cast<uint8_t *>(std::calloc(0x10000000, 1));
  if (!g_mem)
    return 2;
  std::mt19937 rng(134);
  unsigned total = 0;
  const FnEntry originals[] = {{0x09e81394, originalZoneGate},
                               {0x09e81440, libduel_eng_f_09e81440},
                               {0x09e820d0, libduel_eng_f_09e820d0},
                               {0x09e82210, libduel_eng_f_09e82210},
                               {0x09e82288, libduel_eng_f_09e82288},
                               {0x09e8237c, libduel_eng_f_09e8237c},
                               {0x09e82684, libduel_eng_f_09e82684},
                               {0x09e82b84, libduel_eng_f_09e82b84},
                               {0x09e833a4, libduel_eng_f_09e833a4},
                               {0x09e833ec, libduel_eng_f_09e833ec},
                               {0x09e83558, libduel_eng_f_09e83558},
                               {0x09e848ec, libduel_eng_f_09e848ec},
                               {0x09e84aec, libduel_eng_f_09e84aec},
                               {0x09e852e4, libduel_eng_f_09e852e4},
                               {0x09e854bc, libduel_eng_f_09e854bc}};
  for (auto entry : originals)
    for (unsigned i = 0; i < 4096; ++i) {
      const Swap *swap = nullptr;
      for (auto &s : registeredSwaps())
        if (s.offset + 0x09e6b800 == entry.addr)
          swap = &s;
      if (!swap)
        return 3;
      std::array<uint8_t, 24> context;
      for (auto &b : context)
        b = rng();
      const uint16_t id = static_cast<uint16_t>(i);
      std::memcpy(context.data(), &id, 2);
      context[3] = static_cast<uint8_t>((context[3] & ~48u) | ((i & 3u) << 4));
      context[4] = (i >> 2) & 12u;
      std::memcpy(mem_ptr(0x08801000), context.data(), 24);
      const uint32_t player = (i >> 2) & 3u,
                     zone = (i & 1) ? UINT32_MAX : (i >> 4) % 8;
      const auto slot = 0x09f79d1cu + (player & 1) * 4012 + zone * 20;
      word(slot, (i & 2) ? 4172 : 0);
      word(slot + 8, (i & 4) ? 256 : 0);
      word(0x09f77da0, (i & 8) ? player : player ^ 1u);
      word(0x09f77dbc, (i & 16) ? zone : zone ^ 1u);
      for (unsigned p = 0; p < 2; ++p)
        for (unsigned z = 0; z < 5; ++z)
          word(0x09f79d1c + p * 4012 + z * 20, ((i >> (z + p)) & 1) ? 4172 : 0);
      CPU original{};
      original.mem = g_mem;
      for (auto &r : original.r)
        r = rng();
      const uint32_t phase = (i >> 2) & 7u, turn = (i >> 5) & 3u;
      word(0x09f7d46c, phase);
      word(0x09f7d460, turn);
      original.r[0] = 0;
      original.r[4] = 0x08801000;
      original.r[5] = player;
      original.r[6] = zone;
      original.r[29] = 0x08810000;
      original.hi = rng();
      original.lo = rng();
      CPU actual = original;
      uint8_t before[48];
      for (auto &b : before)
        b = rng();
      std::memcpy(mem_ptr(0x08810000 - 32), before, 48);
      vectorIndex = i;
      calls.seed(i);
      trace.clear();
      entry.fn(&original);
      const auto expectedTrace = trace;
      uint8_t expectedContext[24], expectedStack[48];
      std::memcpy(expectedContext, mem_ptr(0x08801000), 24);
      std::memcpy(expectedStack, mem_ptr(0x08810000 - 32), 48);
      std::memcpy(mem_ptr(0x08801000), context.data(), 24);
      std::memcpy(mem_ptr(0x08810000 - 32), before, 48);
      calls.seed(i);
      trace.clear();
      SwapCtx x{&actual, nullptr, 0x09e6b800};
      swap->fn(x);
      if (expectedTrace != trace ||
          std::memcmp(original.r, actual.r, sizeof(actual.r)) ||
          original.hi != actual.hi || original.lo != actual.lo ||
          std::memcmp(expectedContext, mem_ptr(0x08801000), 24) ||
          std::memcmp(expectedStack, mem_ptr(0x08810000 - 32), 48)) {
        std::fprintf(stderr, "entry %x case %u traces %zu/%zu\n", entry.addr, i,
                     expectedTrace.size(), trace.size());
        for (unsigned k = 0; k < 32; ++k)
          if (original.r[k] != actual.r[k])
            std::fprintf(stderr, "r%u %x %x\n", k, original.r[k], actual.r[k]);
        for (unsigned k = 0; k < expectedTrace.size() && k < trace.size(); ++k)
          for (unsigned j = 0; j < 35; ++j)
            if (expectedTrace[k][j] != trace[k][j]) {
              std::fprintf(stderr, "call%u field%u %x %x\n", k, j,
                           expectedTrace[k][j], trace[k][j]);
              return 4;
            }
        return 4;
      }
      ++total;
    }
  std::free(g_mem);
  std::printf("%u differential cases, zero differences\n", total);
}
