#include "runtime/src/stubs/ge/map_bounds.hpp"
#include <psprecomp/patch.hpp>

namespace psprecomp::generated {
bool run_function_0000150c(State &, std::uint32_t);

bool run_function_0004b1d8(State &, std::uint32_t);
bool run_function_00002c38(State &, std::uint32_t);

static bool getField(State &s, FieldBounds &bounds) {
  if (!FieldBounds::enabled() || !s.memory || s.memory_size < 0x445000)
    return false;
  return bounds.calculate(
      s.memory_base + 0x444750, [&](unsigned p) { return load32(s, p); },
      [&](unsigned p, unsigned n) {
        return p >= s.memory_base && n <= s.memory_size &&
               p - s.memory_base <= s.memory_size - n;
      });
}

// The US 1.02 list builder yields at the first active actor (0x4b290).
// Keep its world clip pointer valid across dispatches without changing
// the camera shared by gameplay, UI and sprite positioning.
static bool fieldList(State &s) {
  const auto base = s.memory_base, entrySp = s.gpr[29];
  const bool field = s.gpr[31] == base + 0x4bc48;
  patch::BypassGuard guard(patch::g_active_patch);
  const bool ok = run_function_0004b1d8(s, base + 0x4b1d8);
  const auto sp = s.gpr[29];
  FieldBounds view;
  if (ok && field && s.pc == base + 0x4b290 && getField(s, view) &&
      sp >= base && sp - base <= s.memory_size - 0x470 &&
      entrySp - sp == 0x470 && load32(s, sp + 0x434) == base + 0x44477c) {
    // The first 16 bytes of this frame are unused during both sort passes.
    // The sole intersection helper (0x48654) uses its own stack frame.
    store32(s, sp, view.left);
    store32(s, sp + 4, view.top);
    store32(s, sp + 8, view.left + view.W);
    store32(s, sp + 12, view.top + view.H);
    store32(s, sp + 0x434, sp);
  }
  return ok;
}
RECOMP_PATCH_RAW(0x0884b1d8, fieldList);

// The foreground tile pass computes an inclusive tile range before its
// first draw. Change its loop limits while retaining the PSP origin.
static bool fieldForeground(State &s) {
  const auto base = s.memory_base, sp = s.gpr[29];
  FieldBounds view;
  if (s.gpr[31] == base + 0x4c3f8 && getField(s, view) && sp >= base &&
      sp - base <= s.memory_size - 0x90) {
    s.gpr[16] = view.left / 8;
    s.gpr[23] = view.top / 8;
    s.gpr[17] = (view.top + view.H - 1) / 8;
    store32(s, sp + 0x48, (view.left + view.W - 1) / 8);
  }
  patch::BypassGuard guard(patch::g_active_patch);
  return run_function_00002c38(s, base + 0x2c38);
}
RECOMP_PATCH_RAW(0x08802c38, fieldForeground);

// ULUS10083 1.02 tests actor bounds in world coordinates, then clips
// individual sprite pieces in screen coordinates. Keep the original camera
// for positioning, collision, and updates. The GPU clips at the new edges.
static bool fieldSpriteClip(State &s) {
  const auto base = s.memory_base, camera = base + 0x444750;
  auto valid = [&](unsigned p, unsigned n) {
    return p >= base && n <= s.memory_size && p - base <= s.memory_size - n;
  };
  auto read = [&](unsigned p) { return load32(s, p); };
  const auto rect = s.gpr[4], clip = s.gpr[6], caller = s.gpr[31] - base;
  if (FieldBounds::enabled() && valid(camera, 60) && valid(rect, 16)) {
    const bool world = caller == 0x18650 && clip == camera + 44;
    // Check the saved return addresses of both blit wrappers to exclude
    // interface elements, offscreen surfaces.
    const auto sp = s.gpr[29];
    const bool blit = caller == 0x64f8 && valid(sp, 0xf8) &&
                      (read(sp + 0x80) == base + 0x4c5ec ||
                       (read(sp + 0x80) == base + 0x3ea0 &&
                        read(sp + 0xf4) == base + 0x18018));
    const bool effect = caller == 0x7250 && valid(sp, 0x80) &&
                        read(sp + 0x7c) == base + 0x17fd8;
    const bool piece = (blit || effect) && clip == base + 0x306580 &&
                       !read(clip) && !read(clip + 4) &&
                       read(clip + 8) == 480 && read(clip + 12) == 272;
    FieldBounds bounds;
    if ((world || piece) && bounds.calculate(camera, read, valid)) {
      const int x = world ? bounds.left : -bounds.dx;
      const int y = world ? bounds.top : -bounds.dy;
      const int left = read(rect), top = read(rect + 4);
      const int right = read(rect + 8), bottom = read(rect + 12);
      const bool visible =
          left < x + bounds.W && top < y + bounds.H && right > x && bottom > y;
      s.gpr[2] = visible ? 0 : 1;
      s.pc = s.gpr[31];
      return true;
    }
  }
  patch::BypassGuard guard(patch::g_active_patch);
  return run_function_0000150c(s, base + 0x150c);
}
RECOMP_PATCH_RAW(0x0880150c, fieldSpriteClip);
} // namespace psprecomp::generated
