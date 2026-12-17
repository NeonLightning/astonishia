#include "cheats.hpp"
#include <cstdlib>
#include <psprecomp/patch.hpp>

namespace psprecomp::generated {
bool run_function_000097b4(State &, std::uint32_t);

// ULUS10083 v1.02. The native image starts 0x4000 below the usual PSP
// module load address. See README for the inventory and stat references.
// Run on the guest thread at the game's input poll, including after restore.
static bool pollInput(State &s) {
  using namespace astonishia;
  static const unsigned flags = [] {
    const char *value = std::getenv("AST_CHEATS");
    return value ? std::strtoul(value, nullptr, 10) : 0UL;
  }();
  auto enabled = [](Cheat id) { return (flags & (1U << id)) != 0; };
  auto base = s.memory_base;
  if (flags && s.memory_size >= 0x42c2bc &&
      load32(s, base + 0x42c2b4) == 0xccc0ceb7 &&
      load32(s, base + 0x42c2b8) == 0xe5b5) {
    auto refill = [&](unsigned target, unsigned maximum) {
      auto amount = load32(s, base + maximum);
      if (amount && amount <= 9999)
        store32(s, base + target, amount);
    };
    if (enabled(Health))
      refill(0x42c29c, 0x42bc30);
    if (enabled(Magic))
      refill(0x42c2a0, 0x42bc34);
    if (enabled(Gelder))
      store32(s, base + 0x42bc00, 99999);
    if (enabled(Attack))
      store32(s, base + 0x42bc38, 999);
    if (enabled(Lunchbox))
      store32(s, base + 0x42b810, 99);
    if (enabled(Potion))
      store32(s, base + 0x42b8ec, 99);
  }
  patch::BypassGuard guard(patch::g_active_patch);
  return run_function_000097b4(s, base + 0x97b4);
}
RECOMP_PATCH_RAW(0x088097b4, pollInput);
} // namespace psprecomp::generated
