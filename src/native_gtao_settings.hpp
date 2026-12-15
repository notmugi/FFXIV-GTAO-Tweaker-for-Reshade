#pragma once
namespace native_gtao {
struct Settings {
  float world = 1, radius = 1, fade = 0, floor = .03f, ambient = 0,
        character = 1, farRadius = 1, depthRange = 20;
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
  bool main() const { return radius != 1 || farRadius != radius || fade != 0 || floor != .03f; }
};
struct Control {
  float Settings::*field;
  const char *key, *label, *tip;
  float low, high;
};
inline constexpr Control controls[] = {
    {&Settings::world, "NativeGtaoStrength", "World AO strength",
     "Strengthens overall world AO, Characters exclusive.", 0.0f, 4.0f},
    {&Settings::character, "NativeGtaoCharacterBoost", "Character AO strength",
     "Strengthens overall Character AO, World exclusive. Hair and eyes recieve 50% AO strength", 0.0f, 4.0f},
    {&Settings::radius, "NativeGtaoRadius", "Min radius",
     "AO radius multiplier close to the camera.", 0.25f, 3.0f},
    {&Settings::farRadius, "NativeGtaoMaxRadius", "Max radius",
     "AO radius multiplier in the distance. Match Min radius for a constant multiplier.", 0.25f, 3.0f},
    {&Settings::depthRange, "NativeGtaoRadiusDepth", "Radius falloff distance",
     "Camera-depth span over which Min radius grows to Max radius. Higher = slower growth.", 1.0f, 100.0f},
    {&Settings::fade, "NativeGtaoFalloff", "Contact falloff",
     "How much of the local AO radius fades at the edge. 0 uses the game setting.", 0.0f, 1.0f},
    {&Settings::floor, "NativeGtaoFloor", "Minimum visibility",
     "Lower bound filtering. Increase to filter out darker AO areas", 0.01f, 1.0f},
    {&Settings::ambient, "NativeGtaoAmbient", "Coverage linearity",
     "Moves the mid-point so that AO is more consistent across dark & light areas. Higher values = more linear distribution", 0.0f, 1.0f},

};
inline bool valid(const Settings &s) {
  for (auto &c : controls)
    if (!(s.*c.field >= c.low && s.*c.field <= c.high))
      return false;
  return s.farRadius >= s.radius;
}
} // namespace native_gtao
