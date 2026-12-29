// Как вещество отвечает на изменение формы. Вопрос – удлинения по трём главным осям, логарифмом и без объёма; ответ – напряжение по тем же осям и его наклон.
// О том, кто спрашивает, – тетраэдре, сетке, шаге – закон не знает. Новое вещество – ещё один ответ.
#pragma once
#include <memory>
#include "matter.h"
#include "turn.h"
struct Reply { D energy = 0; V pull; M slope; V kept; D flowed = 0, heat = 0, shear = 0; }; // Дж/м³; Па; Па; удлинение, оставшееся упругим; прибавка течения; ушло в тепло, Дж/м³; чем форма держится сейчас, Па: жёсткость, а у текущего и вытянутого – само напряжение
struct Past { D flowed = 0, press = 0; };                                        // что с веществом уже было: сколько утекло; как его сжимает со всех сторон, Па
struct Law { virtual ~Law() = default; virtual Reply ask(V shape, const Past& past) const = 0; };
// Твёрдое: Гук в логарифмах (Hencky, 1928). Дошло до предела – течёт, напряжение возвращается на предел (Simo, 1992). Где предел, говорит вид вещества.
class Solid : public Law {
 protected:
  const Matter& m; Solid(const Matter& m) : m(m) {}
  virtual bool flows() const = 0; virtual D limit(D flowed, D press) const = 0; virtual D harder(D flowed) const = 0; // предел, Па; как он растёт с течением
 public:
  Reply ask(V e, const Past& past) const override {
    Reply r; const D twice = 2 * m.shear, size = len(e), third = std::sqrt(2. / 3), from = past.flowed; D slip = 0, along = twice; V n = size > 0 ? e * (1 / size) : V{}; auto holds = [&](D f) { return limit(f, past.press); };
    if (flows() && twice * size > third * holds(from)) {
      D lo = 0, hi = size; for (int k = 0; k < 60; k++) { slip = (lo + hi) / 2; (twice * (size - slip) > third * holds(from + third * slip) ? lo : hi) = slip; }
      const D f = from + third * slip, h = 2. / 3 * harder(f); along = twice * h / (twice + h); r.flowed = third * slip; r.heat = (holds(from) + holds(f)) / 2 * r.flowed;
    }
    r.kept = n * (size - slip); r.pull = r.kept * twice; r.energy = m.shear * dot(r.kept, r.kept); const D aside = size > 0 ? twice * (size - slip) / size : twice; r.shear = from + slip > 0 ? std::min(m.shear, holds(from + r.flowed)) : m.shear;
    for (int i = 0; i < 3; i++) for (int j = 0; j < 3; j++) r.slope.a[i][j] = aside * ((i == j) - 1. / 3) + (along - aside) * at(n, i) * at(n, j); return r;
  }
};
// Металл: предел растёт с течением степенным законом, от давления не зависит.
class Metal : public Solid {
  const D from; // течение, при котором степенной закон даёт предел текучести
  bool flows() const override { return true; }
  D limit(D f, D) const override { return m.hardens * std::pow(from + f, m.power); }
  D harder(D f) const override { return limit(f, 0) * m.power / (from + f); }
 public:
  Metal(const Matter& m) : Solid(m), from(std::pow(m.yields / m.hardens, 1 / m.power)) {}
};
// Камень, лёд, стекло: рвутся по границам, а сжатые сильнее, чем держит образец, крошатся внутри части – мельче сетки. Со всех сторон зажатое держит больше: трутся крошки (Coulomb, 1776; в этих осях – Drucker и Prager, 1952).
class Stone : public Solid {
  const D wedge; // во сколько раз растёт предел вдоль, если прибавить давления с боков
  bool flows() const override { return m.crushes < NEVER; }
  D limit(D, D press) const override { return std::max(m.crushes + (wedge - 1) * press, 0.05 * m.crushes) * 3 / (wedge + 2); }
  D harder(D) const override { return 0; }
 public:
  Stone(const Matter& m) : Solid(m), wedge(std::pow(std::sqrt(1 + m.rubs * m.rubs) + m.rubs, 2)) {}
};
// Резина: цепи, которые нельзя вытянуть без конца (Gent, 1996).
class Rubber : public Law {
  const Matter& m;
 public:
  Rubber(const Matter& m) : m(m) {}
  Reply ask(V e, const Past&) const override {
    Reply r; r.kept = e; V b{std::exp(2 * e.x), std::exp(2 * e.y), std::exp(2 * e.z)}; const D sum = b.x + b.y + b.z, left = std::max(m.reach - sum + 3, 1e-3 * m.reach), mu = m.shear * m.reach / left; // у самого предела жёсткость ограничена, иначе на ноль
    r.shear = mu * std::max({b.x, b.y, b.z}); r.energy = -m.shear * m.reach / 2 * std::log(left / m.reach); r.pull = (b - V{1, 1, 1} * (sum / 3)) * mu; M h; for (int i = 0; i < 3; i++) for (int j = 0; j < 3; j++) h.a[i][j] = 2 * mu * ((i == j) * at(b, i) + at(b, i) * at(b, j) / left);
    M q; for (int i = 0; i < 3; i++) for (int j = 0; j < 3; j++) q.a[i][j] = (i == j) - 1. / 3; r.slope = mul(q, mul(h, q)); return r;
  }
};
inline std::unique_ptr<Law> lawOf(const Matter& m) { if (m.reach < NEVER) return std::make_unique<Rubber>(m); if (m.flows()) return std::make_unique<Metal>(m); return std::make_unique<Stone>(m); }
