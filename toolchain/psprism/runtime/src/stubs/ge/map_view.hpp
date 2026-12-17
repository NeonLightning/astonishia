#include "map_bounds.hpp"
// Experimental US 1.02 map camera. Only read guest data during synchronous GE
// submission.
struct MapView : ::FieldBounds {
  void apply(psprecomp::State &cpu, const std::array<std::uint8_t, 1024> &clut,
             std::vector<host::GeometryVertex> &verts, ge::DecodedTexture &tex,
             host::GeometryState &rs, std::uint32_t &prim) {
    if (!enabled() || !cpu.memory || cpu.memory_size < 0x445000 ||
        verts.empty())
      return;
    const auto valid = [&](std::uint32_t p, std::uint32_t size) {
      return p >= cpu.memory_base && size <= cpu.memory_size &&
             p - cpu.memory_base <= cpu.memory_size - size;
    };
    auto read = [&](std::uint32_t p) {
      std::uint32_t value = 0;
      if (valid(p, 4))
        std::memcpy(&value, cpu.memory + (p - cpu.memory_base), 4);
      return value;
    };
    const auto camera = cpu.memory_base + 0x444750;
    const auto cache = read(cpu.memory_base + 0x444f40);
    if (tex.width == 512 && tex.height == 512 && valid(cache, 28) &&
        tex.address == read(cache + 24) && tex.pixels &&
        tex.pixels->size() == 512 * 512 * 4) {
      if (!calculate(camera, read, valid))
        return;
      const auto m = read(camera);
      const int cols = read(m + 0x224), rows = read(m + 0x228),
                layers = read(m + 0x238);
      const auto ids = read(m + 0x240), desc = read(m + 0x248);
      rs.map_x = dx;
      rs.map_y = dy;
      rs.map_width = W;
      rs.map_height = H;
      auto img = std::make_shared<std::vector<std::uint8_t>>(W * H * 4);
      auto ptr = [&](unsigned p) { return cpu.memory + (p - cpu.memory_base); };
      for (int j = top / 8; j * 8 < top + H; j++)
        for (int i = left / 8; i * 8 < left + W; i++) {
          std::uint8_t tile[64];
          std::memset(tile, 79, 64);
          for (int layer = 0; layer < layers; layer++) {
            unsigned id =
                read(ids + 2 * ((layer * rows + j) * cols + i)) & 65535;
            if (id < 4 || !valid(desc, id * 4 + 4))
              continue;
            auto spec = ptr(desc + id * 4);
            if (spec[0] >= 8)
              continue;
            auto sheet = read(m + 0x64 + 48 * spec[0]),
                 lut = read(m + 0x6c + 48 * spec[0]);
            if (!valid(sheet, 28) ||
                !valid(lut, 2 * (40 * spec[2] + spec[1]) + 2))
              continue;
            unsigned slot = read(lut + 2 * (40 * spec[2] + spec[1])) & 65535;
            auto data = read(sheet + 24);
            unsigned off = (slot / 64) * 4096 + (slot % 64) * 8;
            if (read(sheet) != 512 || slot / 64 * 8 + 8 > read(sheet + 4) ||
                !valid(data, off + 3592))
              continue;
            for (int v = 0; v < 8; v++)
              for (int u = 0; u < 8; u++) {
                auto val = ptr(data + off)[512 * v + u];
                if (val)
                  tile[8 * v + u] = val;
              }
          }
          for (int v = 0; v < 8; v++)
            for (int u = 0; u < 8; u++) {
              int a = 8 * i + u - left, b = 8 * j + v - top;
              if (a >= 0 && a < W && b >= 0 && b < H)
                std::memcpy(img->data() + 4 * (b * W + a),
                            clut.data() + 4 * tile[8 * v + u], 4);
            }
        }
      auto vertex = [&](float u, float v) {
        auto z = verts.front();
        z.position[0] = (u * 2 - 1) * z.position[3];
        z.position[1] = (1 - v * 2) * z.position[3];
        z.texture[0] = u;
        z.texture[1] = v;
        z.texture[2] = 1;
        return z;
      };
      verts = {vertex(0, 0), vertex(1, 0), vertex(0, 1),
               vertex(0, 1), vertex(1, 0), vertex(1, 1)};
      prim = 3;
      rs.cull_face = false;
      tex.pixels = img;
      tex.width = W;
      tex.height = H;
      rs.texture_content_hash = ge::content_hash(std::span(*img));
    }
  }
};
