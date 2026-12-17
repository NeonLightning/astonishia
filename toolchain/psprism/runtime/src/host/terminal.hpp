#include "glove.hpp"
// Included by the SDL frontend. All menu state and textures live on its thread.
namespace terminal {
namespace fs = std::filesystem;
enum class Page {
  Closed,
  Home,
  Graphics,
  Audio,
  Saves,
  Actions,
  Confirm,
  Exit
};
Page page = Page::Closed;
int cursor{}, saveRow{}, actionRow{};
bool waitRelease{}, redraw{};
Uint32 lastPad{};
std::string status;
CpuFrame frozen;
DisplayFilter previewFilter;
using Texture = std::unique_ptr<SDL_Texture, decltype(&SDL_DestroyTexture)>;
Texture picture(nullptr, SDL_DestroyTexture);
Texture shell(nullptr, SDL_DestroyTexture);
Texture logo(nullptr, SDL_DestroyTexture);
bool dropdown = false;
unsigned choice = 0;
struct Entry {
  fs::path path;
  fs::file_time_type time;
  std::string name;
};
std::vector<Entry> saves;
bool active() { return page != Page::Closed; }
bool fullscreen() {
  return SDL_GetWindowFlags(presentation_window) & SDL_WINDOW_FULLSCREEN;
}
std::string timestamp(std::time_t t, const char *format) {
  char buffer[48]{};
  if (auto *date = std::localtime(&t))
    std::strftime(buffer, sizeof buffer, format, date);
  return buffer;
}
void scan() {
  saves.clear();
  for (auto dir : {fs::path("states"), fs::path("states/quicksaves")}) {
    std::error_code ec;
    if (fs::is_symlink(dir, ec))
      continue;
    fs::directory_iterator it(dir, ec), end;
    for (; !ec && it != end; it.increment(ec)) {
      const auto &p = it->path();
      if (p.extension() != ".rgs" || it->is_symlink(ec) ||
          !it->is_regular_file(ec))
        continue;
      auto name = p.stem().string();
      if (dir.has_parent_path()) {
        if (name != "previous" && name != "older")
          continue;
        name += " quicksave";
      } else if (name == "slot1")
        name = "Quicksave";
      auto time = it->last_write_time(ec);
      if (!ec)
        saves.push_back({p, time, name});
    }
  }
  std::sort(saves.begin(), saves.end(),
            [](auto &a, auto &b) { return a.time > b.time; });
}
std::string operation() {
  return actionRow == 0 ? "LOAD" : actionRow == 1 ? "OVERWRITE" : "DELETE";
}
std::vector<std::string> rows() {
  switch (page) {
  case Page::Home:
    return {"Resume",      "Video",     "Audio",
            "Save states", "Quicksave", "Exit game"};
  case Page::Graphics:
    return {"Filter", "Display scaling", "Smoothing",
            "Fullscreen", "Map zoom out"};
  case Page::Audio:
    return {"Game volume", "Mute"};
  case Page::Saves: {
    std::vector<std::string> result{"New save state"};
    for (auto &entry : saves)
      result.push_back(entry.name);
    return result;
  }
  case Page::Actions:
    return {"Load", "Overwrite", "Delete"};
  case Page::Exit:
    return {"Cancel", "Exit game"};
  case Page::Confirm:
    return {"Cancel", "Confirm " + operation()};
  default:
    return {};
  }
}
void show(Page next, int index = 0) {
  page = next;
  dropdown = false;
  cursor = index;
  status.clear();
  redraw = true;
  if (next == Page::Saves) {
    scan();
    cursor = std::min(cursor, int(saves.size()));
  }
}
void clearInput() {
  buttons = 0;
  controller_buttons = 0;
  latched = 0;
  raw_dpad_latched = 0;
  analog_directions = 0;
  controller_x = 0;
  controller_y = 0;
}
void open() {
  if (!pause_for_terminal(true))
    return;
  clearInput();
  lastPad = 0;
  waitRelease = true;
  frozen = {};
  // Read the unfiltered frame once, while the guest and GE are stationary.
  captureForMenu = &frozen;
  render();
  captureForMenu = nullptr;
  show(Page::Home);
  std::fprintf(stderr, "[terminal] paused %ux%u\n", frozen.width,
               frozen.height);
}
void close() {
  if (!active())
    return;
  picture.reset();
  dropdown = false;
  logo.reset();
  shell.reset();
  frozen = {};
  saves.clear();
  show(Page::Closed);
  clearInput();
  waitRelease = true;
  apply_display(display);
  pause_for_terminal(false);
  std::fprintf(stderr, "[terminal] resumed\n");
}
void back() {
  switch (page) {
  case Page::Home:
    close();
    break;
  case Page::Graphics:
    show(Page::Home, 1);
    break;
  case Page::Audio:
    show(Page::Home, 2);
    break;
  case Page::Saves:
    show(Page::Home, 3);
    break;
  case Page::Actions:
    show(Page::Saves, saveRow);
    break;
  case Page::Exit:
    show(Page::Home, 5);
    break;
  case Page::Confirm:
    show(Page::Actions, actionRow);
    break;
  default:
    break;
  }
}
void writeSave(const fs::path &path, bool rotate = false) {
  if (!quicksave(path, rotate)) {
    status = "SAVE FAILED - CHECK LOG";
    return;
  }
  if (!frozen.pixels.empty())
    save_preview(frozen);
  else
    pending_preview.clear();
  if (page != Page::Home)
    show(Page::Saves, 1);
  status = "STATE SAVED";
}
void commit() {
  auto entry = saves.at(saveRow - 1);
  std::error_code ec;
  if (fs::is_symlink(entry.path, ec) ||
      fs::last_write_time(entry.path, ec) != entry.time || ec) {
    show(Page::Saves);
    status = "STATE CHANGED - REFRESHED";
    return;
  }
  if (actionRow == 0) {
    if (Runtime::instance().load_checkpoint(entry.path))
      close();
    else {
      show(Page::Actions);
      status = "LOAD FAILED - CHECK LOG";
    }
  } else if (actionRow == 1) {
    writeSave(entry.path, entry.path.filename() == "slot1.rgs");
  } else {
    if (!fs::remove(entry.path, ec)) {
      status = "DELETE FAILED";
      return;
    }
    auto thumb = entry.path;
    thumb += ".bmp";
    if (fs::is_regular_file(thumb, ec))
      fs::remove(thumb, ec);
    show(Page::Saves, saveRow);
    status = "STATE DELETED";
  }
}
int unmuted = 100;
void adjust(int direction) {
  auto &audio = playback_volume();
  if (page == Page::Audio) {
    int level = audio.load();
    if (cursor == 0)
      level = std::clamp(level + direction * 10, 0, 100);
    else if (level) {
      unmuted = level;
      level = 0;
    } else
      level = unmuted;
    audio.store(level);
    return;
  }
  if (page != Page::Graphics)
    return;
  if (cursor == 1) {
    static const std::string modes[] = {"fit", "integer", "stretch"};
    int mode = display.mode == "fit" ? 0 : display.mode == "integer" ? 1 : 2;
    auto next = modes[(mode + direction + 3) % 3];
    if (save_preference("display-scale.txt", next))
      display.mode = next;
    else
      status = "SETTING NOT SAVED";
  } else if (cursor == 2) {
    int next = std::clamp(smoothingPercent + direction * 10, 0, 100);
    if (save_preference("smoothing-percent.txt", std::to_string(next)))
      smoothingPercent = next;
    else
      status = "SETTING NOT SAVED";
  } else if (cursor == 4) {
    const int next = std::clamp(FieldBounds::percent.load() +
                                direction * FieldBounds::step, 0, FieldBounds::maximum);
    if (save_preference("map-zoom.txt", std::to_string(next)))
      FieldBounds::percent = next;
    else
      status = "SETTING NOT SAVED";
  } else if (SDL_SetWindowFullscreen(
                 presentation_window,
                 fullscreen() ? 0 : SDL_WINDOW_FULLSCREEN_DESKTOP) != 0)
    status = "FULLSCREEN UNAVAILABLE";
}
void input(SDL_Keycode key) {
  redraw = true;
  status.clear();
  if (page == Page::Graphics && cursor == 0) {
    constexpr int count = std::size(filterNames);
    if (dropdown) {
      if (key == SDLK_ESCAPE || key == SDLK_BACKSPACE || key == SDLK_l)
        dropdown = false;
      else if (key == SDLK_UP || key == SDLK_LEFT)
        choice = (choice + count - 1) % count;
      else if (key == SDLK_DOWN || key == SDLK_RIGHT)
        choice = (choice + 1) % count;
      else if (key == SDLK_RETURN || key == SDLK_KP_ENTER || key == SDLK_k) {
        if (save_preference("filter.txt", std::to_string(choice))) {
          filterIndex = choice;
          dropdown = false;
        } else
          status = "Could not save filter";
      }
      return;
    }
    if (key == SDLK_RETURN || key == SDLK_KP_ENTER || key == SDLK_k ||
        key == SDLK_LEFT || key == SDLK_RIGHT) {
      choice = filterIndex;
      dropdown = true;
      return;
    }
  }
  if (key == SDLK_ESCAPE || key == SDLK_l || key == SDLK_BACKSPACE) {
    back();
    return;
  }
  if (key == SDLK_UP || key == SDLK_DOWN) {
    int count = int(rows().size());
    cursor = (cursor + (key == SDLK_UP ? -1 : 1) + count) % count;
    return;
  }
  bool enter = key == SDLK_RETURN || key == SDLK_KP_ENTER || key == SDLK_k;
  if (page == Page::Graphics || page == Page::Audio) {
    if (enter || key == SDLK_LEFT || key == SDLK_RIGHT)
      adjust(key == SDLK_LEFT ? -1 : 1);
    return;
  }
  if (!enter)
    return;
  switch (page) {
  case Page::Home:
    if (cursor == 0)
      close();
    else if (cursor == 1)
      show(Page::Graphics);
    else if (cursor == 2)
      show(Page::Audio);
    else if (cursor == 3)
      show(Page::Saves);
    else if (cursor == 5)
      show(Page::Exit);
    else {
      auto *custom = std::getenv("RGL_STATE_FILE");
      writeSave(custom ? fs::path(custom) : fs::path("states/slot1.rgs"),
                !custom);
    }
    break;
  case Page::Saves:
    if (cursor) {
      saveRow = cursor;
      show(Page::Actions);
    } else {
      auto name = timestamp(std::time(nullptr), "%Y-%m-%d %H-%M-%S");
      fs::path path;
      int i = 0;
      do {
        path = fs::path("states") /
               (name + (i ? "-" + std::to_string(i) : "") + ".rgs");
        ++i;
      } while (fs::exists(fs::symlink_status(path)));
      writeSave(path);
    }
    break;
  case Page::Actions:
    actionRow = cursor;
    show(Page::Confirm);
    break;
  case Page::Exit:
    if (cursor)
      exit_requested.store(true, std::memory_order_relaxed);
    else
      back();
    break;
  case Page::Confirm:
    if (cursor)
      commit();
    else
      back();
    break;
  default:
    break;
  }
}
// Independent of guest resolution, display scaling and post-processing.
// Snap shared edges once, so fractional scaling never leaves a one-pixel gap.
SDL_Rect viewport{};
SDL_Rect screenRect(int x, int y, int w, int h) {
  auto px = [](int u) { return (u * viewport.w + 240) / 480; };
  auto py = [](int v) { return (v * viewport.h + 136) / 272; };
  return {viewport.x + px(x), viewport.y + py(y), px(x + w) - px(x),
          py(y + h) - py(y)};
}
void box(int x, int y, int w, int h, Uint32 c) {
  SDL_SetRenderDrawColor(presentation_renderer, c >> 16, (c >> 8) & 255,
                         c & 255, 255);
  SDL_Rect rect = screenRect(x, y, w, h);
  SDL_RenderFillRect(presentation_renderer, &rect);
}
constexpr Uint32 white = 0xfff9eb, gold = 0xffe239, pale = 0xe2d4ed,
                 dark = 0x211522;
void panel(int x, int y, int w, int h, bool on = false,
           Uint32 fill = 0x44344f) {
  auto cut = [&](int inset, int corner, Uint32 c) {
    box(x + inset, y + inset + corner, w - 2 * inset, h - 2 * (corner + inset),
        c);
    for (int i = 0; i < corner; i++) {
      int a = inset + corner - i;
      box(x + a, y + inset + i, w - 2 * a, 1, c);
      box(x + a, y + h - 1 - inset - i, w - 2 * a, 1, c);
    }
  };
  cut(0, 3, 0x0c0814);
  cut(1, 2, on ? 0xfff9ae : 0xa38b99);
  cut(2, 1, on ? 0xffdf00 : fill);
  box(x + 3, y + h - 3, w - 6, 1, on ? 0xd79714 : 0x2d2038);
  for (int a : {x + 2, x + w - 4})
    for (int b : {y + 2, y + h - 4})
      box(a, b, 2, 2, on ? 0xfff5b0 : 0xe8c894);
}
void handAt(int x, int y) {
  int j = 0;
  for (auto row : story::hand) {
    int i = 0;
    for (; row[i]; ++i)
      if (row[i] != ' ')
        box(x + i, y + j, 1, 1,
            row[i] == '#'   ? 0x100d18
            : row[i] == 's' ? 0xaba0ae
                            : 0xfffdf4);
    j++;
  }
}
void label(int x, int y, int w, std::string s, Uint32 color = white,
           int size = 12, bool center = true) {
  if (s.empty())
    return;
  static auto font = []() {
    if (!TTF_WasInit())
      TTF_Init();
    if (auto *font = TTF_OpenFont("../DejaVuSansCondensed.ttf", 24)) return font;
    return TTF_OpenFont("/usr/share/fonts/TTF/DejaVuSansCondensed.ttf", 24);
  }();
  if (!font)
    return;
  SDL_Color c{Uint8(color >> 16), Uint8(color >> 8), Uint8(color), 255};
  auto surface = TTF_RenderUTF8_Blended(font, s.c_str(), c);
  if (!surface)
    return;
  auto dst = screenRect(x, y, w, size + 2);
  int width = std::min(dst.w, int(float(dst.h) * surface->w / surface->h));
  if (center)
    dst.x += (dst.w - width) / 2;
  dst.w = width;
  Texture t(SDL_CreateTextureFromSurface(presentation_renderer, surface),
            SDL_DestroyTexture);
  SDL_FreeSurface(surface);
  if (!t)
    return;
  SDL_SetTextureScaleMode(t.get(), SDL_ScaleModeLinear);
  if (color != dark) {
    SDL_SetTextureColorMod(t.get(), 22, 11, 26);
    auto shadow = dst;
    shadow.y += std::max(1, viewport.h / 272);
    shadow.x++;
    SDL_RenderCopy(presentation_renderer, t.get(), nullptr, &shadow);
    SDL_SetTextureColorMod(t.get(), 255, 255, 255);
  }
  SDL_RenderCopy(presentation_renderer, t.get(), nullptr, &dst);
}
void art(Texture &image, const char *name, int x, int y, int width, int height,
         bool banner = false) {
  if (!image)
    image.reset(IMG_LoadTexture(presentation_renderer, name));
  if (!image)
    return;
  SDL_SetTextureScaleMode(image.get(), SDL_ScaleModeLinear);
  auto dst = screenRect(x, y, width, height);
  SDL_Rect crop{4, 3, 304, 51};
  SDL_RenderCopy(presentation_renderer, image.get(), banner ? &crop : nullptr,
                 &dst);
}
void framePicture(const CpuFrame &src) {
  if (src.pixels.empty())
    return;
  picture.reset(SDL_CreateTexture(presentation_renderer, SDL_PIXELFORMAT_RGBA32,
                                  SDL_TEXTUREACCESS_STATIC, src.width,
                                  src.height));
  if (picture)
    SDL_UpdateTexture(picture.get(), nullptr, src.pixels.data(), src.width * 4);
}
void scene(int x, int y, int w, int h) {
  picture.reset();
  int index =
      page == Page::Saves
          ? cursor
          : (page == Page::Actions || page == Page::Confirm ? saveRow : 0);
  std::string caption;
  bool detail = false;
  if (index) {
    const auto &entry = saves.at(index - 1);
    picture.reset(IMG_LoadTexture(presentation_renderer,
                                  (entry.path.string() + ".bmp").c_str()));
    caption = timestamp(std::chrono::system_clock::to_time_t(
                            std::chrono::file_clock::to_sys(entry.time)),
                        "%d %b %Y    %H:%M");
  } else if (page == Page::Graphics) {
    unsigned selected = dropdown ? choice : filterIndex;
    caption = filterNames[selected];
    if (cursor == 1)
      caption = "Display mode   /   " + display.mode;
    if (cursor == 2)
      caption += "   /   " + std::to_string(smoothingPercent) + "% smoothing";
    if (cursor == 3)
      caption = fullscreen() ? "Fullscreen" : "Windowed";
    if (cursor == 4)
      caption = "Current view   /   Changes on resume";
    detail = cursor == 0 || cursor == 2;
    if (!frozen.pixels.empty() && SDL_GL_MakeCurrent(window, context) == 0) {
      int scale = detail ? 3 : 2;
      if (previewFilter.draw(nullptr, frozen, 480 * scale, 272 * scale,
                             selected))
        framePicture(previewFilter.frame);
    }
    if (!picture) {
      framePicture(frozen);
      caption = "Filter preview unavailable";
      detail = false;
    }
  } else {
    framePicture(frozen);
    if (page == Page::Saves)
      caption = "New save state";
  }
  if (!caption.empty()) {
    label(x, y, w, caption, gold, 11);
    y += 17;
    h -= 17;
  }
  panel(x, y, w, h, false, 0x180f24);
  if (!picture) {
    label(x, y + h / 2 - 6, w, "No preview", pale);
    return;
  }
  auto dst = screenRect(x + 4, y + 4, w - 8, h - 8);
  int tw, th;
  SDL_QueryTexture(picture.get(), nullptr, nullptr, &tw, &th);
  SDL_Rect crop{0, 0, tw, th};
  if (detail) {
    crop.w = std::min(tw, dst.w);
    crop.h = std::min(th, dst.h);
    crop.x = (tw - crop.w) / 2;
    crop.y = (th - crop.h) / 2;
  } else {
    double s = std::min(double(dst.w) / tw, double(dst.h) / th);
    if (page == Page::Graphics && cursor == 1) {
      int dw = 0, dh = 0;
      SDL_GetRendererOutputSize(presentation_renderer, &dw, &dh);
      if (dw > 0 && dh > 0) {
        const double k = std::min(double(dst.w) / dw, double(dst.h) / dh);
        double fit = std::min(dw / 480., dh / 272.);
        if (display.mode == "integer" && fit >= 1.)
          fit = std::floor(fit);
        int ww = int(k * (display.mode == "stretch" ? dw : 480. * fit));
        int hh = int(k * (display.mode == "stretch" ? dh : 272. * fit));
        dst.x += (dst.w - ww) / 2;
        dst.y += (dst.h - hh) / 2;
        dst.w = ww;
        dst.h = hh;
      }
    } else {
      int ww = int(tw * s), hh = int(th * s);
      dst.x += (dst.w - ww) / 2;
      dst.y += (dst.h - hh) / 2;
      dst.w = ww;
      dst.h = hh;
    }
  }
  SDL_RenderCopy(presentation_renderer, picture.get(), &crop, &dst);
}
void draw() {
  if (!redraw)
    return;
  redraw = false;
  auto r = presentation_renderer;
  SDL_RenderSetLogicalSize(r, 0, 0);
  SDL_RenderSetScale(r, 1, 1);
  SDL_RenderSetViewport(r, nullptr);
  int w = 0, h = 0;
  SDL_GetRendererOutputSize(r, &w, &h);
  if (!w || !h)
    return;
  const double s = std::min(w / 480., h / 272.);
  viewport = {(w - int(480 * s)) / 2, (h - int(272 * s)) / 2, int(480 * s),
              int(272 * s)};
  SDL_SetRenderDrawColor(r, 28, 17, 40, 255);
  SDL_RenderClear(r);
  // Reset the software renderer after SDL exchanges the resized window surface.
  SDL_Rect bounds{0, 0, w, h};
  SDL_RenderSetViewport(r, &bounds);
  SDL_RenderSetClipRect(r, nullptr);
  static int previousW{}, previousH{};
  if (w != previousW || h != previousH) {
    previousW = w;
    previousH = h;
    redraw = true;
  }
  if (!shell)
    shell.reset(IMG_LoadTexture(r, "disc/PSP_GAME/PIC1.PNG"));
  if (shell) {
    SDL_SetTextureColorMod(shell.get(), 138, 129, 156);
    SDL_SetTextureScaleMode(shell.get(), SDL_ScaleModeLinear);
    double cover = std::max(w / 480., h / 272.);
    SDL_Rect bg{(w - int(480 * cover)) / 2, (h - int(272 * cover)) / 2,
                int(480 * cover), int(272 * cover)};
    SDL_RenderCopy(r, shell.get(), nullptr, &bg);
  }
  bool video = page == Page::Graphics, home = page == Page::Home,
       audio = page == Page::Audio;
  std::string title = home                    ? "SYSTEM"
                      : video                 ? "VIDEO"
                      : audio                 ? "AUDIO"
                      : page == Page::Exit    ? "EXIT GAME"
                      : page == Page::Confirm ? "CONFIRM"
                                              : "SAVE STATES";
  panel(14, 11, 452, 28, false, 0x251b31);
  art(logo, "disc/PSP_GAME/PIC0.PNG", 23, 13, 137, 23, true);
  box(173, 24, 118, 1, 0xad9065);
  for (int a : {173, 291}) {
    box(a - 2, 24, 5, 1, 0xffdf9d);
    box(a, 22, 1, 5, 0xffdf9d);
  }
  label(304, 17, 148, title, white, 13);
  auto list = rows();
  int first = std::clamp(cursor - 3, 0, std::max(0, int(list.size()) - 7));
  int left = video ? 188 : 153, rx = 14 + left + 9, rw = 466 - rx;
  int step = home ? 30 : video ? 31 : 26;
  for (int i = first; i < std::min(first + 7, int(list.size())); i++) {
    int y = 47 + (i - first) * step + (home && i == 5 ? 6 : 0);
    bool focus = i == cursor && !dropdown;
    panel(14, y, left, step - 2, focus);
    Uint32 ink = focus ? dark : white;
    if (video || audio) {
      std::string val;
      if (video) {
        if (i == 1)
          val = display.mode;
        if (i == 0)
          val = filterIndex == 2 ? "Sharp + lines" : filterNames[filterIndex];
        if (i == 2)
          val = std::to_string(smoothingPercent) + "%";
        if (i == 3)
          val = fullscreen() ? "On" : "Off";
        if (i == 4) {
          const int zoom = FieldBounds::percent.load();
          val = zoom ? std::to_string(zoom) + "%" : "Off";
        }
      } else
        val = i ? (playback_volume().load() ? "Off" : "On")
                : std::to_string(playback_volume().load()) + "%";
      label(24, y + step / 2 - 8, 77, list[i], ink, 11, false);
      label(101, y + step / 2 - 8, left - 105, val, focus ? dark : pale, 11);
      if (video && i == 0)
        for (int j = 0; j < 4; j++)
          box(left - 3 + j, y + 12 + (dropdown ? 3 - j : j), 7 - 2 * j, 1, ink);
    } else
      label(23, y + step / 2 - 8, left - 18, list[i].substr(0, 24), ink, 12);
    if (focus)
      handAt(left + 4, y + step - 14);
  }
  if (dropdown) {
    panel(14, 76, left, 158);
    for (unsigned i = 0; i < std::size(filterNames); i++) {
      int y = 80 + int(i) * 21;
      if (i == choice) {
        panel(18, y, left - 8, 21, true);
        handAt(left + 2, y + 9);
      }
      label(26, y + 4, left - 25, filterNames[i], i == choice ? dark : white,
            11);
      if (i == filterIndex)
        label(21, y + 4, 14, "◆", i == choice ? dark : gold, 9);
    }
  }
  panel(rx, 47, rw, 186);
  if (home) {
    label(rx + 6, 53, rw - 12, "Game paused", white, 13);
    scene(rx + 12, 73, rw - 24, 135);
    static const char *hints[] = {
        "Return to your adventure", "Adjust the display and filters",
        "Adjust volume and mute",   "Save or restore a moment",
        "Update your quicksave",    "Return to the desktop"};
    label(rx + 8, 212, rw - 16, hints[cursor], pale, 11);
  } else if (video) {
    scene(rx + 7, 53, rw - 14, 151);
    static const char *tips[] = {
        "Confirm to choose a filter", "Left / Right to change scaling",
        "Left / Right to adjust smoothing", "Confirm to toggle fullscreen",
        "Left / Right   •   Limited by map size"};
    label(rx + 7, 210, rw - 14,
          dropdown ? "Preview only   •   ◆ marks the active filter"
                   : tips[cursor],
          pale, 11);
  } else if (audio) {
    label(rx + 8, 64, rw - 16, "Game volume", white, 15);
    for (int i = 0; i < 10; i++)
      box(rx + 24 + i * ((rw - 44) / 10), 99, (rw - 44) / 10 - 3, 10,
          i * 10 < playback_volume().load() ? gold : dark);
    label(rx + 6, 127, rw - 12, "Left / Right to adjust");
    label(rx + 6, 150, rw - 12, "Applies to this session", pale, 11);
  } else if (page == Page::Exit) {
    label(rx + 8, 97, rw - 16, "Exit to the desktop?", white, 16);
    label(rx + 6, 129, rw - 12, "Unsaved progress will be lost.", pale);
  } else {
    scene(rx + 12, 54, rw - 24, 149);
    std::string hint =
        page == Page::Confirm   ? operation() + " this state?"
        : page == Page::Actions ? "Choose an action"
        : cursor ? std::to_string(cursor) + " / " + std::to_string(saves.size())
                 : "Capture the paused scene";
    label(rx + 8, 210, rw - 16, hint);
  }
  panel(14, 240, 452, 23, false, 0x251b31);
  label(21, 244, 438,
        status.empty() ? (dropdown ? "↑ ↓   Preview            Enter / A   "
                                     "Apply            Esc / B   Cancel"
                                   : "↑ ↓   Move            Enter / A   Select "
                                     "           Esc / B   Back")
                       : status,
        status.empty() ? white : gold, 11);
  SDL_RenderPresent(r);
}
} // namespace terminal
