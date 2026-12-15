#pragma once
#include "dxbc_chunks.hpp"
#include "native_gtao_settings.hpp"
#include <algorithm>

namespace native_gtao {
// Offsets in DWORDs of the reviewed SHEX payload, not game memory. Caller pins
// the complete DXBC identity. Validate every edit site as well, before emitting
// any code.
inline std::vector<uint8_t> variant(const std::vector<uint8_t> &original,
                                    const Settings &s, unsigned id,
                                    unsigned bodySite = 0) {
  using namespace spell_patch::detail;
  bool extra = id == 13 && bodySite && s.character != 1;
  bool ps = (id >= 7 && id <= 12) || extra, high = id == 2;
  if (!valid(s) || (!ps && id != 1 && !high) ||
      (ps ? (!extra && !s.consumer(id)) : !s.main()))
    return {};
  Chunks c;
  if (!chunks(original.data(), original.size(), c) || c.code.n % 4 ||
      c.code.n < 8 || read(c.code.p) != (ps ? 0x50u : 0x50050u) ||
      read(c.code.p + 4) != c.code.n / 4)
    return {};
  Words w(c.code.n / 4);
  memcpy(w.data(), c.code.p, c.code.n);
  auto at = [&](size_t i, std::initializer_list<Word> words) {
    return i <= w.size() && words.size() <= w.size() - i &&
           std::equal(words.begin(), words.end(), w.begin() + i);
  };
  auto bits = [](float v) {
    Word a;
    memcpy(&a, &v, 4);
    return a;
  };
  if (ps) {
    // Blend the existing factor F toward the actual sampled red V: F+a*(V-F).
    // Keep V alive in a new temp; don't overwrite the vertex/material inputs or
    // lit RGB.
    struct Site {
      unsigned sample, slot, red, reg, blend, dst, dr;
    };
    constexpr Site sites[] = {
        {1539, 1, 2, 6, 1576, 3, 2}, {3071, 13, 3, 0, 3122, 0, 3},
        {930, 10, 1, 0, 957, 2, 0},  {2453, 10, 0, 1, 2504, 1, 1},
        {2596, 8, 1, 0, 2647, 2, 0}, {2906, 9, 0, 1, 2957, 1, 1}};
    auto site =
        extra ? Site{bodySite & 65535, (bodySite >> 16) & 127, 0, 0, 0, 0, 0}
              : sites[id - 7];
    auto i = site.sample, j = site.blend;
    if (i + 11 > w.size())
      return {};
    if (extra) {
      auto mask = w[i + 3];
      if (mask != 0x100012 && mask != 0x100022 && mask != 0x100042 &&
          mask != 0x100082)
        return {};
      site.reg = w[i + 4];
      site.red = mask == 0x100012   ? 0
                 : mask == 0x100022 ? 1
                 : mask == 0x100042 ? 2
                                    : 3;
    }
    if (j + 3 >= w.size() || w[i] != 0x8b000045 || w[i + 4] != site.reg ||
        w[i + 8] != site.slot || !(w[i + 3] & (16u << site.red)) ||
        ((w[i + 7] >> (4 + 2 * site.red)) & 3) != 0)
      return {};
    Word dst = 0x100002 | (16u << site.dst), src = 0x10000a | (site.dst << 4),
         v = 0x10000a | (site.red << 4);
    float amount = s.strength(id);
    bool boost = amount > 1;
    Word reg = 0;
    for (size_t k = 2; k < i;) {
      Word n = (w[k] & 2047) == 53 && k + 1 < i ? w[k + 1] : (w[k] >> 24) & 127;
      if (!n || n > i - k)
        return {};
      if (w[k] == 0x02000068) {
        if (reg || !w[k + 1] || w[k + 1] >= 4096)
          return {};
        reg = w[k + 1]++;
      }
      k += n;
    }
    if (!reg)
      return {};
    const float characterChange = 3.f * (s.character - 1.f);
    float t = std::min(characterChange, 1.f) * ((id == 11 || id == 12) ? .5f : 1.f);
    // These two reviewed patterns consume (V-1), optionally material weighted.
    // Lift the 0.65 response toward unity without touching unrelated light.
    size_t start = i + 11, gain = 0;
    if (boost && id != 7) {
      auto delta = [&](size_t k) {
        return k + 7 <= w.size() && w[k] == 0x07000000 && w[k + 3] == v &&
               w[k + 4] == site.reg && at(k + 5, {0x4001, 0xbf800000});
      };
      if (delta(start))
        gain = start + 7;
      else if (start + 39 <= w.size() && w[start] == 0x08000000 &&
               w[start + 8] == 0x09000032 && delta(start + 17) &&
               w[start + 24] == 0x07000038)
        gain = start + 31;
      if (gain && !(gain + 9 <= w.size() && w[gain] == 0x09000032 &&
                    at(gain + 5, {0x4001, 0x3f266666, 0x4001, 0x3f800000})))
        gain = 0;
    }
    if (!extra && s.ambient > 0) {
      if (w[j - 9] != 0x09000032 || w[j - 8] != dst || w[j - 7] != site.dr ||
          w[j - 1] != 0x3f800000 || (id != 7 && w[j - 3] != 0x3f266666))
        return {};
      if (gain)
        w[gain + 6] = bits(.65f + .35f * t);
      w.insert(w.begin() + j,
               {0x08000000, 0x100012, reg, 0x10000a, reg, src | 0x80000000u,
                0x41, site.dr, 0x09000032, dst, site.dr, 0x10000a, reg, 0x4001,
                bits(s.ambient), src, site.dr});
      w.insert(w.begin() + i + 11, {0x05000036, 0x100012, reg, v, site.reg});
    } else if (gain)
      w[gain + 6] = bits(.65f + .35f * t);
    // Shape only red, immediately after the verified occlusion sample. This
    // feeds all native AO-dependent material terms, not just one ambient
    // coefficient.
    Word dest = 0x100002 | (16u << site.red);
    if (amount < 1)
      w.insert(w.begin() + i + 11,
               {0x09000032, dest, site.reg, v, site.reg, 0x4001, bits(amount),
                0x4001, bits(1 - amount)});
    else if (boost && id == 7)
      w.insert(w.begin() + i + 11,
               {0x0500002f, dest, site.reg, v, site.reg, 0x07000038, dest,
                site.reg, v, site.reg, 0x4001, bits(amount), 0x05000019, dest,
                site.reg, v, site.reg});
    else if (boost) {
      // V / (1 + k*(1-V)): deepen midtones without a hard floor or negative visibility.
      float k = 3.f * characterChange;
      // Interpolate the added darkening, not the nonlinear curve parameter, on eyes/hair.
      bool half = id == 11 || id == 12;
      Words edit = {0x09000032, 0x100012, reg, v, site.reg, 0x4001, bits(-k),
                    0x4001, bits(1.f+k), 0x0700000e, half ? 0x100012u : dest,
                    half ? reg : site.reg, v, site.reg, 0x10000a, reg};
      if (half) edit.insert(edit.end(), {0x07000000, dest, site.reg, v, site.reg, 0x10000a, reg,
                                         0x07000038, dest, site.reg, v, site.reg, 0x4001, bits(.5f)});
      w.insert(w.begin()+i+11, edit.begin(), edit.end());
    }
  } else {
    Word src = high ? 0x10001au : 0x10002au, reg = high ? 1 : 0,
         dst = high ? 0x100022u : 0x100042u;
    size_t exp = high ? 16686 : 3870;
    if (!at(522, {0x08000038, dst, reg, src, reg, 0x20800a, 1, 0}) ||
        !at(530,
            {0x08000038, 0x100082, high ? 3u : 0u, src, reg, 0x20802a, 1, 0}) ||
        !at(538, {0x09000000, high ? 0x100082u : 0x100022u, high ? 4u : 1u,
                  0x8020802a, 0x41, 1, 0, 0x4001, 0x3f800000}) ||
        !at(exp - 8, {0x08000038, 0x100012, 0, 0x10000a, 0, 0x20801a, 1, 4}) ||
        !at(exp, {0x05000019, 0x100012, 0, 0x10000a, 0, 0x07000034, 0x100012, 0,
                  0x10000a, 0, 0x4001, 0x3cf5c28f}))
      return {};
    w[exp + 11] = bits(s.floor);
    if (s.fade >
        0) { // replace BOTH fraction uses: R*f and 1-f (never divide by zero)
      w.erase(w.begin() + 538, w.begin() + 547);
      w.insert(w.begin() + 538, {0x05000036, high ? 0x100082u : 0x100022u,
                                 high ? 4u : 1u, 0x4001, bits(1 - s.fade)});
      w[530] = 0x07000038;
      w[535] = 0x4001;
      w[536] = bits(s.fade);
      w.erase(w.begin() + 537);
    }
    if (s.farRadius != s.radius) {
      // At 530 the native fade multiply overwrites scratch.w; viewZ is the
      // biased linear center depth used to project this same radius to pixels.
      Word viewZ = high ? 4 : 3, scratch = high ? 3 : 0;
      if (!at(399, {0x07000038, 0x100042, viewZ, 0x10001a, 1, 0x4001, 0x3f7fcb92})) return {};
      constexpr float inv = 1.f / 32.f; // hold Min through depth 12; reach Max at 44
      w.insert(w.begin()+530, {
        0x09002032,0x100082,scratch,0x10002a,viewZ,0x4001,bits(inv),0x4001,bits(-12.f*inv),
        0x07000038,0x100082,scratch,0x10003a,scratch,0x10003a,scratch, // quadratic ease-in
        0x09000032,0x100082,scratch,0x10003a,scratch,0x4001,bits(s.farRadius-s.radius),0x4001,bits(s.radius),
        0x07000038,dst,reg,src,reg,0x10003a,scratch});
    } else if (s.radius != 1)
      w.insert(w.begin() + 530,
               {0x07000038, dst, reg, src, reg, 0x4001, bits(s.radius)});
  }
  w[1] = Word(w.size());
  auto p = reinterpret_cast<const Byte *>(w.data());
  return spell_dxbc::assemble({c.inputs.p, c.inputs.p + c.inputs.n},
                              {c.outputs.p, c.outputs.p + c.outputs.n},
                              {p, p + 4 * w.size()});
}
} // namespace native_gtao
