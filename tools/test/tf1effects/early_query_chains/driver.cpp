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
void libduel_eng_f_09f4db54(CPU *);
void libduel_eng_f_09e715ec(CPU *);
void libduel_eng_f_09e6ec40(CPU *);
void libduel_eng_f_09f55c44(CPU *);
void libduel_eng_f_09e76edc(CPU *);
void libduel_eng_f_09e727f8(CPU *);
void libduel_eng_f_09e7232c(CPU *);
void libduel_eng_f_09f465c0(CPU *);
void libduel_eng_f_09e715ec(CPU *c);
void libduel_eng_f_09eb49c8(CPU *c);
void libduel_eng_f_09e76edc(CPU *c);
void libduel_eng_f_09f4f91c(CPU *c);
void libduel_eng_f_09eb47d8(CPU *c);
void libduel_eng_f_09e7cf14(CPU *c);
void libduel_eng_f_09e6f15c(CPU *c);
void libduel_eng_f_09e727f8(CPU *c);
void libduel_eng_f_09eb4c80(CPU *c);
void libduel_eng_f_09e6ec80(CPU *c);
void libduel_eng_f_09f5a204(CPU *c);
void libduel_eng_f_09f4dd80(CPU *c);
#include "query_chains_originals.inc"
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
void libduel_eng_f_09f4db54(CPU *c) {
#ifdef TF_REAL_OCCUPIED_COUNT
  Trace t{};
  t[0] = 0xe2354;
  std::memcpy(t.data() + 1, c->r, sizeof(c->r));
  t[33] = c->hi;
  t[34] = c->lo;
  trace.push_back(t);
  originalOccupiedCount(c);
#else
  invoke(c, 0xe2354);
#endif
}
void libduel_eng_f_09e715ec(CPU *c) { invoke(c, 0x5dec); }
void libduel_eng_f_09eb49c8(CPU *c) { invoke(c, 0x491c8); }
void libduel_eng_f_09e76edc(CPU *c) { invoke(c, 0xb6dc); }
void libduel_eng_f_09f4f91c(CPU *c) { invoke(c, 0xe411c); }
void libduel_eng_f_09eb47d8(CPU *c) { invoke(c, 0x48fd8); }
void libduel_eng_f_09e7cf14(CPU *c) { invoke(c, 0x11714); }
void libduel_eng_f_09e6f15c(CPU *c) { invoke(c, 0x395c); }
void libduel_eng_f_09e727f8(CPU *c) { invoke(c, 0x6ff8); }
void libduel_eng_f_09eb4c80(CPU *c) { invoke(c, 0x49480); }
void libduel_eng_f_09e6ec80(CPU *c) { invoke(c, 0x3480); }
void libduel_eng_f_09f5a204(CPU *c) { invoke(c, 0xeea04); }
void libduel_eng_f_09f4dd80(CPU *c) { invoke(c, 0xe2580); }
uint32_t SwapCtx::callLocal(uint32_t off, uint32_t a0, uint32_t a1, uint32_t a2,
                            uint32_t a3, uint32_t a4, uint32_t a5, uint32_t a6,
                            uint32_t a7) {
  const uint32_t args[] = {a0, a1, a2, a3, a4, a5, a6, a7};
  std::memcpy(c->r + 4, args, sizeof(args));
  if (off == 0xe2354)
    libduel_eng_f_09f4db54(c);
  else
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
  const FnEntry originals[] = {{0x09e774d0, libduel_eng_f_09e774d0},
                               {0x09e77704, libduel_eng_f_09e77704},
                               {0x09e77ab4, libduel_eng_f_09e77ab4},
                               {0x09e77c40, libduel_eng_f_09e77c40},
                               {0x09e78920, libduel_eng_f_09e78920},
                               {0x09e78cb4, libduel_eng_f_09e78cb4}};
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
      uint8_t before[16];
      for (auto &b : before)
        b = rng();
      std::memcpy(mem_ptr(0x08810000 - 16), before, 16);
      vectorIndex = i;
      calls.seed(i);
      trace.clear();
      entry.fn(&original);
      const auto expectedTrace = trace;
      uint8_t expectedContext[24], expectedStack[16];
      std::memcpy(expectedContext, mem_ptr(0x08801000), 24);
      std::memcpy(expectedStack, mem_ptr(0x08810000 - 16), 16);
      std::memcpy(mem_ptr(0x08801000), context.data(), 24);
      std::memcpy(mem_ptr(0x08810000 - 16), before, 16);
      calls.seed(i);
      trace.clear();
      SwapCtx x{&actual, nullptr, 0x09e6b800};
      swap->fn(x);
      if (expectedTrace != trace ||
          std::memcmp(original.r, actual.r, sizeof(actual.r)) ||
          original.hi != actual.hi || original.lo != actual.lo ||
          std::memcmp(expectedContext, mem_ptr(0x08801000), 24) ||
          std::memcmp(expectedStack, mem_ptr(0x08810000 - 16), 16)) {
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
