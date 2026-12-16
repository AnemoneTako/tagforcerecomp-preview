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
void libduel_eng_f_09e71c6c(CPU *);
void libduel_eng_f_09f5a204(CPU *);
void libduel_eng_f_09e81394(CPU *);
void libduel_eng_f_09f4c490(CPU *);
void libduel_eng_f_09e715ec(CPU *);
void libduel_eng_f_09f24428(CPU *);
void libduel_eng_f_09eb4918(CPU *);
void libduel_eng_f_09f55bbc(CPU *);
void libduel_eng_f_09e71218(CPU *);
void libduel_eng_f_09eb2b34(CPU *);
void libduel_eng_f_09f46a38(CPU *);
void libduel_eng_f_09e813e0(CPU *);
void libduel_eng_f_09e9d5dc(CPU *);
void libduel_eng_f_09e71864(CPU *);
void libduel_eng_f_09e7232c(CPU *);
void libduel_eng_f_09f4de28(CPU *);
void libduel_eng_f_09eb4c80(CPU *);
void libduel_eng_f_09f4b01c(CPU *);
void libduel_eng_f_09e726f0(CPU *);
void libduel_eng_f_09f4d840(CPU *);
#include "threshold_originals.inc"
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
  if (fn == 0x786fc) {
    constexpr uint32_t adjustments[] = {
        uint32_t(-1000), uint32_t(-999), 0,         1, 1000, 1001,
        0x80000000u,     0x7fffffffu,    UINT32_MAX};
    const uint32_t output = c->r[5];
    const auto left = adjustments[vectorIndex % 9];
    const auto right = adjustments[(vectorIndex / 9) % 9];
    std::memcpy(mem_ptr(output), &left, 4);
    std::memcpy(mem_ptr(output + 4), &right, 4);
  }
  const uint32_t boundaries[] = {
      0,    1,    2,    3,          4,           5,          19,
      20,   499,  500,  501,        999,         1000,       1200,
      1201, 1299, 1300, UINT32_MAX, 0x80000000u, 0x7fffffffu};
  uint32_t result = boundaries[calls() % 20];
  if (fn == 0x47334)
    result = 0x08801200;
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
  constexpr uint32_t mutationValues[] = {
      0,    1,    2,    3,      5,        6,          7,          19,   20,
      999,  1000, 1200, 1201,   1299,     1300,       1999,       2000, 2400,
      2401, 4000, 4001, 0xe000, 1u << 17, UINT32_MAX, 0x80000000u};
  for (unsigned owner = 0; owner < 2; ++owner)
    for (uint32_t offset : {0u, 12u, 16u, 0xf8u, 0x11cu}) {
      const auto value = mutationValues[calls() % 25];
      std::memcpy(mem_ptr(0x09f79cec + owner * 4012 + offset), &value, 4);
    }
}
void psp_call(CPU *c, uint32_t address) { invoke(c, address - 0x09e6b800); }
void libduel_eng_f_09e71c6c(CPU *c) { invoke(c, 0x646c); }
void libduel_eng_f_09f5a204(CPU *c) { invoke(c, 0xeea04); }
void libduel_eng_f_09f4c490(CPU *c) { invoke(c, 0xe0c90); }
void libduel_eng_f_09e715ec(CPU *c) { invoke(c, 0x5dec); }
void libduel_eng_f_09f24428(CPU *c) { invoke(c, 0xb8c28); }
void libduel_eng_f_09eb4918(CPU *c) { invoke(c, 0x49118); }
void libduel_eng_f_09f55bbc(CPU *c) { invoke(c, 0xea3bc); }
void libduel_eng_f_09e71218(CPU *c) { invoke(c, 0x5a18); }
void libduel_eng_f_09eb2b34(CPU *c) { invoke(c, 0x47334); }
void libduel_eng_f_09f46a38(CPU *c) { invoke(c, 0xdb238); }
void libduel_eng_f_09e813e0(CPU *c) { invoke(c, 0x15be0); }
void libduel_eng_f_09e9d5dc(CPU *c) { invoke(c, 0x31ddc); }
void libduel_eng_f_09e71864(CPU *c) { invoke(c, 0x6064); }
void libduel_eng_f_09e7232c(CPU *c) { invoke(c, 0x6b2c); }
void libduel_eng_f_09f4de28(CPU *c) { invoke(c, 0xe2628); }
void libduel_eng_f_09eb4c80(CPU *c) { invoke(c, 0x49480); }
void libduel_eng_f_09f4b01c(CPU *c) { invoke(c, 0xdf81c); }
void libduel_eng_f_09e726f0(CPU *c) { invoke(c, 0x6ef0); }
void libduel_eng_f_09f4d840(CPU *c) { invoke(c, 0xe2040); }
void libduel_eng_f_09f4db54(CPU *c) {
#ifdef TF_REAL_DEPENDENCIES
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
void libduel_eng_f_09e81394(CPU *c) {
#ifdef TF_REAL_DEPENDENCIES
  Trace t{};
  t[0] = 0x15b94;
  std::memcpy(t.data() + 1, c->r, sizeof(c->r));
  t[33] = c->hi;
  t[34] = c->lo;
  trace.push_back(t);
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
  if (off == 0x15b94)
    libduel_eng_f_09e81394(c);
  else if (off == 0xe2354)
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
  const FnEntry originals[] = {{0x09e849e0, libduel_eng_f_09e849e0},
                               {0x09e84b38, libduel_eng_f_09e84b38},
                               {0x09e84e9c, libduel_eng_f_09e84e9c},
                               {0x09e84f0c, libduel_eng_f_09e84f0c},
                               {0x09e84f6c, libduel_eng_f_09e84f6c},
                               {0x09e84fcc, libduel_eng_f_09e84fcc},
                               {0x09e85508, libduel_eng_f_09e85508},
                               {0x09e85a2c, libduel_eng_f_09e85a2c},
                               {0x09e85e04, libduel_eng_f_09e85e04},
                               {0x09e85ec0, libduel_eng_f_09e85ec0},
                               {0x09e86150, libduel_eng_f_09e86150},
                               {0x09e863bc, libduel_eng_f_09e863bc},
                               {0x09e8687c, libduel_eng_f_09e8687c},
                               {0x09e86a74, libduel_eng_f_09e86a74},
                               {0x09e86bc4, libduel_eng_f_09e86bc4}};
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
      constexpr uint32_t life[] = {0,           1,           999,       1000,
                                   1001,        1499,        1500,      2500,
                                   0x7fffffffu, 0x80000000u, UINT32_MAX};
      for (unsigned p = 0; p < 2; ++p) {
        word(0x09f79cec + p * 4012, life[(i / (p ? 11 : 1)) % 11]);
        word(0x09f79cf8 + p * 4012, life[(i / (p ? 11 : 1)) % 11]);
      }
      constexpr uint16_t payloads[] = {0, 1499, 1500, 1501, 65535};
      const auto payload = payloads[(i / 11) % 5];
      std::memcpy(context.data() + 20, &payload, 2);
      std::memcpy(mem_ptr(0x08801000), context.data(), 24);
      const uint32_t values[] = {
          0,    1,    2,    3,          4,           5,          19,
          20,   499,  500,  501,        999,         1000,       1200,
          1201, 1299, 1300, UINT32_MAX, 0x80000000u, 0x7fffffffu};
      for (unsigned p = 0; p < 2; ++p) {
        const auto value = values[(i / (p ? 20 : 1)) % 20];
        word(0x09f79cec + p * 4012, value);
        word(0x09f79cf8 + p * 4012, value);
        word(0x09f79cfc + p * 4012, value);
      }
      const uint16_t serial = static_cast<uint16_t>((i << 6) | (i & 63));
      std::memcpy(context.data() + 4, &serial, 2);
      std::memcpy(mem_ptr(0x08801000), context.data(), 24);
      word(0x08801200, (i & 1) ? 0xffff : 6588);
      CPU original{};
      original.mem = g_mem;
      for (auto &r : original.r)
        r = rng();
      const uint32_t phase = (i >> 2) & 7u, turn = (i >> 5) & 3u;
      word(0x09f7d46c, phase);
      word(0x09f7d460, turn);
      original.r[0] = 0;
      original.r[4] = 0x08801000;
      original.r[5] = (i % 3 == 0) ? 0 : 0x08801100;
      original.r[6] = zone;
      original.r[29] = 0x08810000;
      original.hi = rng();
      original.lo = rng();
      CPU actual = original;
      uint8_t before[48];
      for (auto &b : before)
        b = rng();
      std::memcpy(mem_ptr(0x08810000 - 32), before, 48);
      std::array<uint8_t, 0x5000> initialData{}, expectedData{};
      std::memcpy(initialData.data(), mem_ptr(0x09f79000), initialData.size());
      vectorIndex = i;
      calls.seed(i);
      trace.clear();
      entry.fn(&original);
      const auto expectedTrace = trace;
      std::memcpy(expectedData.data(), mem_ptr(0x09f79000),
                  expectedData.size());
      std::memcpy(mem_ptr(0x09f79000), initialData.data(), initialData.size());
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
          std::memcmp(expectedData.data(), mem_ptr(0x09f79000),
                      expectedData.size()) ||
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
