// Как вещество отвечает на изменение формы. Вопрос – удлинения по трём главным осям, логарифмом и без объёма; ответ – напряжение по тем же осям и его наклон.
// О том, кто спрашивает, – тетраэдре, сетке, шаге – закон не знает. Новое вещество – ещё один ответ.
#pragma once
#include <memory>
#include "matter.h"
#include "turn.h"
struct Reply { D energy = 0; V pull; M slope; V kept; D flowed = 0, heat = 0, shear = 0; }; // Дж/м³; Па; Па; удлинение, оставшееся упругим; прибавка течения; ушло в тепло, Дж/м³; чем форма держится сейчас, Па: жёсткость, а у текущего и вытянутого – само напряжение
struct Law { virtual ~Law() = default; virtual Reply ask(V shape, D flowed) const = 0; };
// Твёрдое: Гук в логарифмах (Hencky, 1928). Дошло до предела – течёт: напряжение возвращается на предел, а он растёт с течением (Simo, 1992).
class Hard : public Law {
  const Matter& m; D from; // from – течение, при котором степенной закон даёт предел текучести
  D limit(D f) const { return m.hardens * std::pow(from + f, m.power); }
 public:
  Hard(const Matter& m) : m(m), from(m.flows() ? std::pow(m.yields / m.hardens, 1 / m.power) : 0) {}
  Reply ask(V e, D flowed) const override {
    Reply r; const D twice = 2 * m.shear, size = len(e), third = std::sqrt(2. / 3); D slip = 0, along = twice; V n = size > 0 ? e * (1 / size) : V{};
    if (m.flows() && twice * size > third * limit(flowed)) {
      D lo = 0, hi = size; for (int k = 0; k < 60; k++) { slip = (lo + hi) / 2; (twice * (size - slip) > third * limit(flowed + third * slip) ? lo : hi) = slip; }
      D f = flowed + third * slip, harder = 2. / 3 * limit(f) * m.power / (from + f); along = twice * harder / (twice + harder); r.flowed = third * slip; r.heat = (limit(flowed) + limit(f)) / 2 * r.flowed;
    }
    r.kept = n * (size - slip); r.pull = r.kept * twice; r.energy = m.shear * dot(r.kept, r.kept); const D aside = size > 0 ? twice * (size - slip) / size : twice; r.shear = flowed + slip > 0 ? limit(flowed + third * slip) : m.shear;
    for (int i = 0; i < 3; i++) for (int j = 0; j < 3; j++) r.slope.a[i][j] = aside * ((i == j) - 1. / 3) + (along - aside) * at(n, i) * at(n, j); return r;
  }
};
// Резина: цепи, которые нельзя вытянуть без конца (Gent, 1996).
class Rubber : public Law {
  const Matter& m;
 public:
  Rubber(const Matter& m) : m(m) {}
  Reply ask(V e, D) const override {
    Reply r; r.kept = e; V b{std::exp(2 * e.x), std::exp(2 * e.y), std::exp(2 * e.z)}; const D sum = b.x + b.y + b.z, left = std::max(m.reach - sum + 3, 1e-3 * m.reach), mu = m.shear * m.reach / left; // у самого предела жёсткость ограничена, иначе на ноль
    r.shear = mu * std::max({b.x, b.y, b.z}); r.energy = -m.shear * m.reach / 2 * std::log(left / m.reach); r.pull = (b - V{1, 1, 1} * (sum / 3)) * mu; M h; for (int i = 0; i < 3; i++) for (int j = 0; j < 3; j++) h.a[i][j] = 2 * mu * ((i == j) * at(b, i) + at(b, i) * at(b, j) / left);
    M q; for (int i = 0; i < 3; i++) for (int j = 0; j < 3; j++) q.a[i][j] = (i == j) - 1. / 3; r.slope = mul(q, mul(h, q)); return r;
  }
};
inline std::unique_ptr<Law> lawOf(const Matter& m) { if (m.reach < NEVER) return std::make_unique<Rubber>(m); return std::make_unique<Hard>(m); }
