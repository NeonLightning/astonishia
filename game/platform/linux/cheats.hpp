#pragma once

namespace astonishia {
enum Cheat { Health, Magic, Gelder, Attack, Lunchbox, Potion, Count };
struct Choice {
  const char *key;
  const char *label;
};
inline constexpr Choice cheats[]{{"health", "Keep Lloyd’s HP full"},
                                 {"magic", "Keep Lloyd’s MP full"},
                                 {"gelder", "Keep 99,999 Gelder"},
                                 {"attack", "Lloyd’s attack at 999"},
                                 {"lunchbox", "Keep 99 King’s Lunchboxes"},
                                 {"potion", "Keep 99 Super Ultra Potions"}};
static_assert(sizeof(cheats) / sizeof(Choice) == Count);
} // namespace astonishia
