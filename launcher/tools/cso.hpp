#pragma once
#include <QtCore>
#include <zlib.h>

// PSP CISO v1. Only expand a disc of the expected size. The caller must
// still verify the resulting ISO against the supported release's SHA-256.
namespace cso {
inline bool expand(QFile &source, QFile &output) {
  const auto h = source.read(24);
  if (h.size() != 24 || !h.startsWith("CISO") || quint8(h[20]) != 1)
    return false;
  auto word = [&](int i) {
    return qFromLittleEndian<quint32>(h.constData() + i);
  };
  const auto size = qFromLittleEndian<quint64>(h.constData() + 8);
  const auto block = word(16);
  const auto shift = quint8(h[21]);
  // Some early writers leave header_size zero.
  if ((word(4) != 24 && word(4) != 0) || size != 115539968 || shift > 16 ||
      block < 2048 || block > 1024 * 1024 || (block & (block - 1)))
    return false;
  const quint32 count = (size + block - 1) / block;
  const auto index = source.read(4 * (count + 1));
  if (index.size() != 4 * (count + 1))
    return false;
  auto entry = [&](quint32 i) {
    return qFromLittleEndian<quint32>(index.constData() + 4 * i);
  };
  auto offset = [&](quint32 i) {
    return qint64(entry(i) & 0x7fffffffU) << shift;
  };
  if (offset(0) < source.pos() || offset(count) > source.size() ||
      !source.seek(offset(0)))
    return false;

  QByteArray packed(block + (1U << shift) + block / 100 + 64,
                    Qt::Uninitialized);
  QByteArray decoded(block, Qt::Uninitialized);
  z_stream stream{};
  if (inflateInit2(&stream, -MAX_WBITS) != Z_OK)
    return false;
  const auto cleanup = qScopeGuard([&] { inflateEnd(&stream); });
  for (quint32 i = 0; i < count; ++i) {
    const auto span = offset(i + 1) - offset(i);
    const auto length = std::min<quint64>(block, size - quint64(i) * block);
    if (span <= 0 || span > packed.size() ||
        source.read(packed.data(), span) != span)
      return false;
    const char *data = packed.constData();
    if (entry(i) & 0x80000000U) {
      if (quint64(span) < length)
        return false;
    } else {
      if (inflateReset(&stream) != Z_OK)
        return false;
      stream.next_in = reinterpret_cast<Bytef *>(packed.data());
      stream.avail_in = span;
      stream.next_out = reinterpret_cast<Bytef *>(decoded.data());
      stream.avail_out = block;
      if (inflate(&stream, Z_FINISH) != Z_STREAM_END ||
          stream.total_out != length)
        return false;
      data = decoded.constData();
    }
    if (output.write(data, length) != qint64(length))
      return false;
  }
  return output.flush();
}
} // namespace cso
