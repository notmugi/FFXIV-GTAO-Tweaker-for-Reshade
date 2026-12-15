#pragma once
namespace native_gtao {
struct Settings {
  float world = 1, radius = 1, fade = 0, floor = .03f, ambient = 0,
        character = 1;
  float strength(unsigned id) const {
    return id == 7 ? world
                   : ((id == 11 || id == 12) && character > 1
                          ? 1.f + .5f * (character - 1)
                          : character);
  }
  bool consumer(unsigned id) const {
    return id >= 7 && id <= 12 && (ambient > 0 || strength(id) != 1);
  }
  bool track() const { return ambient > 0 || character != 1 || world != 1; }
  bool main() const { return radius != 1 || fade != 0 || floor != .03f; }
};
struct Control {
  float Settings::*field;
  const char *key, *label, *tip;
  float low, high;
};
inline constexpr Control controls[] = {
    {&Settings::world, "NativeGtaoStrength", "World AO strength",
     "Shapes native visibility on supported world lighting only. 0 = no "
     "red-channel AO; 1 = stock.",
     0.f, 12.f},
    {&Settings::character, "NativeGtaoCharacterBoost", "Character AO strength",
     "0 = no sampled AO, 1 = stock. Hair and eyes get half the added strength "
     "above stock.",
     0.f, 12.f},
    {&Settings::radius, "NativeGtaoRadius", "Radius multiplier",
     "Scales both the search radius and distance cutoff; 1 uses the game's "
     "radius.",
     .25f, 3.f},
    {&Settings::fade, "NativeGtaoFalloff",
     "Falloff distance (fraction of radius)",
     "Fraction of the radius over which occlusion fades out. 1 fades over the "
     "entire radius.",
     0.f, 1.f},
    {&Settings::floor, "NativeGtaoFloor", "Minimum visibility",
     "Limits how dark the raw contact term can get before filtering; stock is "
     "0.03.",
     .01f, 1.f},
    {&Settings::ambient, "NativeGtaoAmbient", "Coverage linearity",
     "Blends supported world and character ambient terms toward the same "
     "native visibility. 0 = stock weighting, 1 = equal weighting.",
     0.f, 1.f},
};
inline bool valid(const Settings &s) {
  for (auto &c : controls)
    if (!(s.*c.field >= c.low && s.*c.field <= c.high))
      return false;
  return true;
}
} // namespace native_gtao
