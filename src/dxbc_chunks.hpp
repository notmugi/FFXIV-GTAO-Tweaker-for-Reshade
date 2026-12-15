#pragma once
#include "spell_dxbc.hpp"
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <vector>

namespace spell_patch {
namespace detail {
using Byte = std::uint8_t;
using Word = std::uint32_t;
using Bytes = std::vector<Byte>;
using Words = std::vector<Word>;

inline Word read(const Byte *p) {
  return Word(p[0]) | Word(p[1]) << 8 | Word(p[2]) << 16 | Word(p[3]) << 24;
}
inline void put(Byte *p, Word x) {
  for (unsigned i = 0; i != 4; ++i)
    p[i] = Byte(x >> (8 * i));
}
struct View {
  const Byte *p = nullptr;
  std::size_t n = 0;
};
struct Chunks {
  View inputs, outputs, code;
};
inline bool chunks(const Byte *p, std::size_t n, Chunks &c) {
  // Largest marker is < 24 KiB. Bound allocations even for bad input.
  if (!p || n < 32 || n > 1024 * 1024 || std::memcmp(p, "DXBC", 4) ||
      read(p + 20) != 1 || read(p + 24) != n)
    return false;
  Word count = read(p + 28);
  if (count > (n - 32) / 4 || count > 64)
    return false;
  std::size_t ends[64]{}, starts[64]{};
  for (Word i = 0; i < count; ++i) {
    std::size_t o = read(p + 32 + 4 * i);
    if ((o & 3) || o < 32 + 4 * count || o > n - 8)
      return false;
    std::size_t len = read(p + o + 4);
    if (len > n - o - 8)
      return false;
    starts[i] = o;
    ends[i] = o + 8 + len;
    for (Word j = 0; j < i; ++j)
      if (o < ends[j] && starts[j] < ends[i])
        return false;
    View *dst = nullptr;
    if (!std::memcmp(p + o, "ISGN", 4))
      dst = &c.inputs;
    if (!std::memcmp(p + o, "OSGN", 4))
      dst = &c.outputs;
    if (!std::memcmp(p + o, "SHEX", 4))
      dst = &c.code;
    if (dst) {
      if (dst->p)
        return false;
      *dst = {p + o + 8, len};
    }
  }
  return c.inputs.p && c.outputs.p && c.code.p;
}
} // namespace detail
} // namespace spell_patch
