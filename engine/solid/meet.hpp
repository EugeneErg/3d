// Касание двух тел: точки кожи одного против блоков другого, и наоборот. Сила одна на двоих, поэтому движение сохраняется само.
#pragma once
#include "body.hpp"
namespace law {
// Точка блока a (в его теле) упёрлась в точку блока b. Силы и направления – в осях тела a.
struct Grip { int body, a, b; V at_a, at_b, force, normal, along; D holds, firm, side; };  // firm, side – жёсткость упора и сдвига, Н/м

class Meeting {
 public:
  static constexpr int most_ = 6000;
  Body* body[2]; Grip grip[most_]; int grips = 0;
  M3 turn[2]; V shift[2];  // из осей тела e в оси другого: x → turn·x + shift
  void open(Body& a, const Place& pa, Body& b, const Place& pb) {
    body[0] = &a; body[1] = &b;
    turn[0] = flip(pb.turn) * pa.turn; shift[0] = pb.in(pa.at);
    turn[1] = flip(pa.turn) * pb.turn; shift[1] = pa.in(pb.at);
    for (int e = 0; e < 2; e++) for (int k = 0; k < body[e]->outer; k++) body[e]->skin[k].met = {};
  }
  // Силы касания при нынешних местах. Скорости блоков нужны трению.
  void press(D dt) {
    grips = 0;
    for (int e = 0; e < 2; e++) shell(e);
    for (int e = 0; e < 2; e++) probe(e, dt);
  }
  // Насколько тела можно сдвинуть, чтобы они ещё не коснулись, м: оценка снизу. При перекрытии – меньше нуля.
  D apart() {
    D low = 9;
    for (int e = 0; e < 2; e++) shell(e);
    each([&](int, V x, const Bump& c, const Polyhedron& p) {
      if (len(x - c.x) - c.wide >= low) return;
      const V y = c.back * (x - c.x); D far = -9;
      for (int f = 0; f < p.faces; f++) far = most(far, (dot(wide(p.face[f].normal), y) - p.face[f].distance) * c.least);
      low = least(low, far);
    }, [&] { return low; });
    return low;
  }
  // Первое касание, если тело 0 движется относительно тела 1 со скоростью v + w×x (оси тела 1): через сколько секунд и с какой скоростью сближаются точки.
  // Какая грань ближе, не важно: у ребра ближней бывает боковая. Важно, в какую точка войдёт. Быстрее fast ни одна точка не движется, дальше reach метров не ищем. Звать после apart: места те же.
  struct Strike { D after, into; };
  Strike strike(V v, V w, D fast, D reach) const {
    Strike first{reach / fast, 0};
    each([&](int e, V x, const Bump& c, const Polyhedron& p) {
      const V here = e ? turn[0] * x + shift[0] : x; V go = v + cross(w, here);
      if (e) go = turn[1] * go * -1;  // точка второго тела летит навстречу первому
      const D speed = len(go);
      if (len(x - c.x) - c.wide > speed * first.after) return;
      const V y = c.back * (x - c.x), slide = c.back * go;
      D in = -1e9f, out = first.after; int face = -1;
      for (int f = 0; f < p.faces; f++) {
        const V n = wide(p.face[f].normal); const D far = dot(n, y) - p.face[f].distance, rate = -dot(n, slide);
        if (rate > 0) { if (far / rate > in) in = far / rate, face = f; } else if (far > 0) return; else if (rate < 0) out = least(out, far / rate);
      }
      if (face < 0 || in >= out || out < 0) return;
      const V n = flip(c.back) * wide(p.face[face].normal);
      first = {most(in, 0), -dot(n, go) / len(n)};
    }, [&] { return fast * first.after; });
    return first;
  }

 private:
  // Блоки с наружной гранью: только в них можно упереться.
  struct Bump { int block; V x; M3 back; D wide, least; };  // back – из осей тела в покой блока; least – во сколько раз сильнее всего сжат
  struct Shell { Bump bump[Body::maxBlocks]; int count; V middle; D wide; } hull[2];
  void shell(int e) {
    Body& b = *body[e]; Shell& s = hull[e];
    s.count = 0; s.middle = {}; s.wide = 0;
    int last = -1;
    for (int k = 0; k < b.patches; k++) if (b.patch[k].block != last) {
      last = b.patch[k].block;
      const Block& q = b.block[last]; const M3 f = q.f(), back = inverse(f);
      s.bump[s.count++] = {last, q.x(), back, q.reach * root(dot(f, f)), 1 / root(dot(back, back))};
      s.middle += q.x();
    }
    s.middle = s.middle * (D(1) / s.count);
    for (int i = 0; i < s.count; i++) s.wide = most(s.wide, len(s.bump[i].x - s.middle) + s.bump[i].wide);
  }
  // Каждая точка кожи одного тела против каждого наружного блока другого, кроме тех, что дальше reach(): их отсекаем целыми гранями. x – точка в осях того, чей блок.
  template <class Do, class Reach> void each(Do&& go, Reach&& reach) const {
    static short close[Body::maxBlocks];
    for (int e = 0; e < 2; e++) {
      const Body& a = *body[e]; const Shell& s = hull[1 - e];
      for (int k = 0; k < a.patches; k++) {
        const Patch& p = a.patch[k]; const Block& q = a.block[p.block];
        const V mid = turn[e] * q.place(p.at) + shift[e]; const M3 f = q.f(); const D wide_ = p.wide * root(dot(f, f)) + reach();
        if (len(mid - s.middle) > s.wide + wide_) continue;
        int count = 0;
        for (int i = 0; i < s.count; i++) if (len(mid - s.bump[i].x) < s.bump[i].wide + wide_) close[count++] = short(i);
        if (count) for (int j = p.first; j < p.first + p.count; j++) {
          const V x = turn[e] * q.place(a.skin[j].at) + shift[e];
          for (int i = 0; i < count; i++) go(e, x, s.bump[close[i]], body[1 - e]->shape[s.bump[close[i]].block]);
        }
      }
    }
  }
  // Насколько точка y блока c за его гранью f и куда та выталкивает, в осях тела.
  static Near plane(const Bump& c, const Polyhedron& p, int f, V y) {
    const V n = wide(p.face[f].normal), up = flip(c.back) * n; const D size = len(up);
    return {(p.face[f].distance - dot(n, y)) / size, up * (1 / size)};
  }
  void probe(int e, D dt) {
    Body &a = *body[e], &b = *body[1 - e]; const Shell& s = hull[1 - e];
    const D rubs = least(a.m.rubs, b.m.rubs);
    for (int k = 0; k < a.patches; k++) {
      const Patch& p = a.patch[k]; const Block& q = a.block[p.block];
      const D wide_ = p.wide * 2;
      const V mid = turn[e] * q.place(p.at) + shift[e];
      const bool near = len(mid - s.middle) < s.wide + wide_;
      for (int j = p.first; j < p.first + p.count; j++) {
        Skin& t = a.skin[j]; t.soiled = true;
        if (!near) { t.met = {}; continue; }
        const V x = turn[e] * q.place(t.at) + shift[e];
        if (!touch(e, a, b, s, t, x, rubs, dt)) t.met = {};
      }
    }
  }
  bool touch(int e, Body& a, Body& b, const Shell& s, Skin& t, V x, D rubs, D dt) {
    for (int i = 0; i < s.count; i++) {
      const Bump& c = s.bump[i];
      const V r = x - c.x;
      if (dot(r, r) > c.wide * c.wide) continue;
      const V y = c.back * r; const Polyhedron& p = b.shape[c.block];
      bool in = true;
      for (int f = 0; f < p.faces && in; f++) in = dot(wide(p.face[f].normal), y) - p.face[f].distance < (p.face[f].neighbour < 0 ? 0 : D(3e-4));  // щель между блоками – ошибка счёта, не дыра
      if (!in) continue;
      Block &q = a.block[t.block], &o = b.block[c.block];
      const V rush = turn[e] * q.speed(t.at) - o.speed(y), slide = c.back * rush;
      // Какую грань прошла точка: ту же, что раньше, или смотрящую туда же; при первом касании – которую прошла последней.
      Skin::Met& m = t.met;
      D best = -1e30f; Near hit; int face = -1;
      for (int f = 0; f < p.faces; f++) if (p.face[f].neighbour < 0) {
        const Near now = plane(c, p, f, y); const D slope = -dot(wide(p.face[f].normal), slide);
        const D fits = m.block >= 0 ? dot(now.normal, m.out) : -now.deep / most(slope, D(1e-6));
        if (fits > best) best = fits, hit = now, face = f;
      }
      if (face < 0) return false;
      if (m.block < 0) m.skew = -hit.deep;
      else if (m.block != c.block || m.face != face) for (int k = 0; k < s.count; k++) if (s.bump[k].block == m.block) m.skew += plane(s.bump[k], b.shape[m.block], m.face, s.bump[k].back * (x - s.bump[k].x)).deep - hit.deep;
      m.block = c.block; m.face = face; m.out = hit.normal;
      const V foot = y + c.back * (hit.normal * hit.deep);  // место на самой грани, под точкой
      hit.deep += m.skew;
      if (hit.deep <= 0) { m.bent = {}; return true; }
      const D fa = t.firm, fb = b.firmOf(c.block, sizeOf(p, p.face[face]), wide(p.face[face].normal)) * t.area, firm = fa * fb / (fa + fb);
      V along; D holds;
      const V f = law::press(rubs, hit, m.bent, rush, firm, dt, a.book, along, holds);  // в осях b
      // Упор давит на грань, трение – там, где точка. Глубина меняется со скоростью именно грани: приложи упор к точке внутри, и растяжение блока между ними давало бы работу из ничего.
      const V up = hit.normal * dot(f, hit.normal);
      o.push(foot, up * -1); o.push(y, up - f);
      const M3 home = flip(turn[e]);
      const V g = home * f;
      q.push(t.at, g);
      if (grips < most_) grip[grips++] = {e, t.block, c.block, t.at, y, g, home * hit.normal, home * along, holds, firm * least(1, hit.deep / rough), firm * holds};
      return true;
    }
    return false;
  }
};
}
