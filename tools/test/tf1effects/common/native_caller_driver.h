/* Shared test-only bridge. Include once per standalone host shared library.
 * It records caller state through a controlled callee callback; no game code
 * or game bytes are compiled into this adapter. Each test links its own swaps. */
#pragma once
#include "common/swap.h"
#include <cstdlib>
#include <cstring>
uint8_t *g_mem;
static std::vector<Swap> &registeredSwaps() {
  static std::vector<Swap> values;
  return values;
}
static void (*callback)(uint32_t, uint32_t *, uint32_t *, uint32_t *);
void decomp_register(const Swap &s) { registeredSwaps().push_back(s); }
uint32_t SwapCtx::callLocal(uint32_t off, uint32_t a0, uint32_t a1, uint32_t a2,
                            uint32_t a3, uint32_t a4, uint32_t a5, uint32_t a6,
                            uint32_t a7) {
  const uint32_t args[] = {a0, a1, a2, a3, a4, a5, a6, a7};
  std::memcpy(c->r + 4, args, sizeof(args));
  callback(off, c->r, &c->hi, &c->lo);
  return c->r[2];
}
extern "C" void init(void (*cb)(uint32_t, uint32_t *, uint32_t *, uint32_t *)) {
  g_mem = static_cast<uint8_t *>(std::calloc(0x10000000, 1));
  callback = cb;
}
extern "C" int run(uint32_t offset, uint32_t base, uint32_t *registers) {
  for (const auto &s : registeredSwaps())
    if (s.offset == offset) {
      CPU c{};
      c.mem = g_mem;
      std::memcpy(c.r, registers, 128);
      c.hi = registers[32];
      c.lo = registers[33];
      SwapCtx x{&c, nullptr, base};
      s.fn(x);
      std::memcpy(registers, c.r, 128);
      registers[32] = c.hi;
      registers[33] = c.lo;
      return 0;
    }
  return -1;
}
