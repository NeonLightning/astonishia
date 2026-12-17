#pragma once
#include <algorithm>
#include <atomic>

// US 1.02 field bounds shared by sprite submission and terrain rendering.
struct FieldBounds {
  static constexpr int step = 5, maximum = 50;
  static inline std::atomic<int> percent{0};
  static int validated(int value) {
    return value >= 0 && value <= maximum && value % step == 0 ? value : 0;
  }
  static bool enabled() { return percent.load() != 0; }

  int W{}, H{}, left{}, top{}, dx{}, dy{};
  template <class Read, class Valid>
  bool calculate(unsigned camera, Read read, Valid valid) {
    const auto m = read(camera);
    if (!valid(m, 0x250))
      return false;
    const int cols = read(m + 0x224), rows = read(m + 0x228),
              layers = read(m + 0x238);
    const int x = read(camera + 44), y = read(camera + 48);
    const auto ids = read(m + 0x240), desc = read(m + 0x248);
    if (cols < 60 || rows < 34 || cols > 2048 || rows > 2048 ||
        layers < 1 || layers > 8 || read(m + 0x234) != unsigned(cols * rows) ||
        !valid(ids, cols * rows * layers * 2) || !valid(desc, 4) || x < 0 ||
        y < 0 || x > cols * 8 - 480 || y > rows * 8 - 272 ||
        read(camera + 52) != unsigned(x + 480) ||
        read(camera + 56) != unsigned(y + 272))
      return false;
    // Preserve the requested preference across smaller rooms.
    for (int zoom = percent.load(); ; zoom -= step) {
      if (zoom <= 0)
        return false;
      W = 480 + 480 * zoom / 100;
      H = 272 + (272 * zoom + 50) / 100;
      if (W <= cols * 8 && H <= rows * 8)
        break;
    }
    left = std::clamp(x - (W - 480) / 2, 0, cols * 8 - W);
    top = std::clamp(y - (H - 272) / 2, 0, rows * 8 - H);
    dx = x - left;
    dy = y - top;
    return true;
  }
};
