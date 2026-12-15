#include "common/swap.h"
#include <cstdlib>
#include <cstring>
uint8_t *g_mem;
static std::vector<Swap> &registeredSwaps() {
  static std::vector<Swap> values;
  return values;
}
void decomp_register(const Swap &s) { registeredSwaps().push_back(s); }
extern "C" void init() {
  g_mem = static_cast<uint8_t *>(std::calloc(0x10000000, 1));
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
