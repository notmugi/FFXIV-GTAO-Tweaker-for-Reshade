// c++ -std=c++17 tests/native_gtao.cpp -o build/check-gtao && build/check-gtao
// /path/to/local/test-fixtures
#include "../src/native_gtao_patch.hpp"
#include <cassert>
#include <fstream>
#include <iterator>
#include <string>
using namespace spell_patch::detail;
static Words code(const Bytes &b) {
  Chunks c;
  assert(chunks(b.data(), b.size(), c));
  Words w(c.code.n / 4);
  memcpy(w.data(), c.code.p, c.code.n);
  assert(w[1] == w.size());
  for (size_t i = 2; i < w.size();) {
    auto n = (w[i] >> 24) & 127;
    assert(n && n <= w.size() - i);
    i += n;
  }
  return w;
}
int main(int argc, char **argv) {
  assert(argc == 2);
  unsigned ids[] = {1, 2, 5, 7, 8, 9, 10, 11, 12}, test = 0;
  for (auto name :
       {"GtaoMainPass", "GtaoMainPass_High", "GtaoTAA", "bg_composite",
        "character-material", "characterlegacy-material", "skin-material",
        "hair-material", "iris-material"}) {
    std::ifstream f(std::string(argv[1]) + "/" + name + ".dxbc",
                    std::ios::binary);
    assert(f);
    Bytes b{std::istreambuf_iterator<char>(f), {}};
    auto a = code(b);
    unsigned id = ids[test++];
    for (unsigned mask = 0; mask < 64; ++mask) {
      native_gtao::Settings s;
      if (mask & 1)
        s.world = 12;
      if (mask & 2)
        s.radius = 1.5f;
      if (mask & 4)
        s.fade = .25f;
      if (mask & 8)
        s.floor = .125f;
      if (mask & 16)
        s.ambient = .5f;
      if (mask & 32)
        s.character = 12;
      auto b2 = native_gtao::variant(b, s, id);
      if (id == 5 ||
          (id >= 7 ? (!s.ambient && (id == 7 ? s.world : s.character) == 1)
                   : !s.main())) {
        assert(b2.empty());
        continue;
      }
      auto w = code(b2);
      // Undo edits individually and require every other token to be stock.
      if (id >= 7) {
        size_t sample[] = {1539, 3071, 930, 2453, 2596, 2906},
               blend[] = {1576, 3122, 957, 2504, 2647, 2957};
        auto i = sample[id - 7] + 11, j = blend[id - 7] + (s.ambient ? 5 : 0);
        if (s.character > 1 && id >= 8 && id <= 12) {
          assert(w[i] == 0x09000032 && w[i + 9] == 0x07000038 &&
                 w[i + 10] == a[i - 8] && w[i + 11] == a[i - 7] &&
                 w[i + 15] == w[i + 2]);
          float k, h;
          memcpy(&k, &w[i + 6], 4);
          memcpy(&h, &w[i + 8], 4);
          assert(k == (id >= 11 ? .4f : .8f) && h == 1 - k);
          float prev = 0;
          for (int n = 1; n <= 255; ++n) {
            float v = n / 255.f, q = v * (k * v + h);
            assert(q - prev > .19f / 255 && q <= v);
            prev = q;
          }
          assert(prev == 1);
          w.erase(w.begin() + i, w.begin() + i + 16);
          float gain;
          memcpy(&gain, &w[j - 3], 4);
          assert(gain == (id >= 11 ? .65f + .35f * .5f : 1.f));
          w[j - 3] = a[blend[id - 7] - 3];
          if (!s.ambient && id < 11) {
            auto extra = native_gtao::variant(
                b, s, 13, unsigned(sample[id - 7]) | unsigned(a[i - 3]) << 16);
            assert(b2 == extra);
          }
        }
        if (id == 7 && s.world != 1) {
          assert(w[i] == 0x0500002f && w[i + 1] == 0x100042 && w[i + 2] == 6 &&
                 w[i + 5] == 0x07000038 && w[i + 11] == 0x41400000 &&
                 w[i + 12] == 0x05000019);
          w.erase(w.begin() + i, w.begin() + i + 17);
        }
        if (s.ambient) {
          assert(w[j] == 0x08000000 && w[j + 8] == 0x09000032 &&
                 w[j + 14] == 0x3f000000 && w[i] == 0x05000036 &&
                 w[i + 2] == w[j + 2]);
          w.erase(w.begin() + j, w.begin() + j + 17);
          w.erase(w.begin() + i, w.begin() + i + 5);
        }
        {
          size_t k = 2;
          while (k < i && w[k] != 0x02000068)
            k += (w[k] >> 24) & 127;
          assert(k < i && w[k + 1] == a[k + 1] + 1);
          --w[k + 1];
        }
        auto other = s;
        if (id == 7)
          other.character = .25f;
        else
          other.world = .25f;
        assert(b2 == native_gtao::variant(b, other, id));
      } else {
        if (mask & 2) {
          assert(w[530] == 0x07000038 && w[536] == 0x3fc00000);
          w.erase(w.begin() + 530, w.begin() + 537);
        }
        if (mask & 4) {
          assert(w[535] == 0x4001 && w[536] == 0x3e800000 &&
                 w[537] == 0x05000036 && w[541] == 0x3f400000);
          w.erase(w.begin() + 530, w.begin() + 542);
          w.insert(w.begin() + 530, a.begin() + 530, a.begin() + 547);
        }
        size_t e = id == 1 ? 3870 : 16686;
        if (mask & 8) {
          assert(w[e + 11] == 0x3e000000);
          w[e + 11] = a[e + 11];
        }
      }
      w[1] = a[1];
      assert(w == a);
    }
    if (id >= 7)
      for (float weak : {0.f, .5f}) {
        native_gtao::Settings s;
        if (id == 7)
          s.world = weak;
        else
          s.character = weak;
        size_t pos[] = {1539, 3071, 930, 2453, 2596, 2906};
        auto i = pos[id - 7] + 11;
        auto w = code(native_gtao::variant(b, s, id));
        float gain, bias;
        memcpy(&gain, &w[i + 6], 4);
        memcpy(&bias, &w[i + 8], 4);
        assert(w[i] == 0x09000032 && gain == weak && bias == 1 - weak &&
               !s.main());
        if (id >= 8 && id <= 10)
          assert(w ==
                 code(native_gtao::variant(
                     b, s, 13, unsigned(i - 11) | unsigned(a[i - 3]) << 16)));
      }
    native_gtao::Settings bad;
    bad.radius = 0;
    bad.ambient = .5f;
    assert(native_gtao::variant(b, bad, id).empty());
  }
}
