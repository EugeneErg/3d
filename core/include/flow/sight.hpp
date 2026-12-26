// What of the gas can be seen: how much mist and soot stop light, how it glows, and how much light comes to each cell.
#pragma once
#include "gas.hpp"

namespace flow {

class Sight {
 public:
  static constexpr real mistStops = 150, sootStops = 8700;  // m2/kg: droplets of 10 micrometres; soot (Mulholland and Croarkin 2000)
  unsigned char picture[Grid::most * 4];  // four bytes a cell: mist, soot, warmth, light
  int number = 0;
  bool any = false;

  // `light`: the way to the sun, or the place of a lamp.
  void draw(const Grid& g, const Gas& gas, int substances, Vec3 light, bool lamp) {
    const int X = g.n[0], Y = g.n[1], Z = g.n[2];
    const real one = 1 / (g.h * g.h * g.h);
    any = false;
    for (int j = Y - 1; j >= 0; j--) for (int k = 0; k < Z; k++) for (int i = 0; i < X; i++) {
      const int e = g.at(i, j, k), to = i + X * (j + Y * k);
      real fog = 0;
      for (int q = 0; q < substances; q++) fog += gas.mist[q][e];
      const real white = fog * one * mistStops, black = (gas.soot[e] + gas.lit[e]) * one * sootStops, stops = white * real(0.15) + black;
      any |= white + black > real(0.05);
      const Vec3 d = lamp ? light - Vec3{i + real(0.5), j + real(0.5), k + real(0.5)} * g.h : light;
      real before = 1, way = g.h;
      if (d.y > real(0.05) && j + 1 < Y) {
        const real x = clamp(i + d.x / d.y, 0, X - real(1.001)), z = clamp(k + d.z / d.y, 0, Z - real(1.001));
        const int a = int(x), c = int(z);
        const real s = x - a, t = z - c;
        auto at = [&](int p, int q) { return kept[(p < X ? p : X - 1) + X * (j + 1 + Y * (q < Z ? q : Z - 1))]; };
        way = g.h * length(d) / d.y;
        before = (at(a, c) * (1 - s) + at(a + 1, c) * s) * (1 - t) + (at(a, c + 1) * (1 - s) + at(a + 1, c + 1) * s) * t;
      }
      kept[to] = before * exp(-min(stops * way, 20));
      // a flame is thinner than a cell and hotter than the mean of it
      const real t = gas.warmth[e], burns = min(gas.flame[e] / real(2e6), 1), t4 = t * t * t * t, seen = burns > 0 && t < 1600 ? sqrt(sqrt(t4 + (real(6.55e12) - t4) * burns)) : t;
      auto byte = [](real v) { return (unsigned char)(clamp(v, 0, 1) * 255 + real(0.5)); };
      picture[to * 4] = byte(1 - exp(-min(white * real(0.05), 20)));
      picture[to * 4 + 1] = byte(1 - exp(-min(black * real(0.05), 20)));
      picture[to * 4 + 2] = byte((seen - 300) / 2200);
      picture[to * 4 + 3] = byte((before + kept[to]) / 2);
    }
    number++;
  }

 private:
  real kept[Grid::most];
};

}  // namespace flow
