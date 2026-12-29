// Мир: шаг и счёт энергии. Законы – в связях, касания – в Contacts, поиск формы – в Settler.
#pragma once
#include <memory>
#include "contacts.h"
#include "settle.h"
struct Ledger { D moving = 0, lying = 0, bent = 0, rubbed = 0; D all() const { return moving + lying + bent + rubbed; } }; // движение, тяжесть, упругое, трение, Дж
constexpr D LOOSE = 3; // число схемы: во сколько раз хуже заданного ещё годится
class World {
 public:
  std::vector<Unknown> u; std::vector<Shape> shapes; std::vector<std::unique_ptr<Link>> springs; Contacts contacts; V fall{0, -9.81, 0}; Effort effort; D rubbed = 0;
  // Жёсткая форма: выпуклая или шар. Опорная точка hull – его середина.
  int stand(const Matter& m, Hull h, V at, Q turn = {}, bool held = false, D round = 0) {
    Unknown k; k.stiff = true; k.held = held; k.at = at; k.turn = turn; D v = 0; M s;
    if (round > 0) { v = 4 * M_PI / 3 * round * round * round; s = one(v * round * round / 5); }
    else for (auto& f : h.faces) for (size_t i = 2; i < f.size(); i++) { V a = h.corners[f[0]], b = h.corners[f[i - 1]], c = h.corners[f[i]], d = a + b + c; D w = dot(a, cross(b, c)) / 6; v += w; s = s + scaled(outer(a, a) + outer(b, b) + outer(c, c) + outer(d, d), w / 20); }
    k.mass = m.density * v; k.inertia = scaled(one(s.a[0][0] + s.a[1][1] + s.a[2][2]) + scaled(s, -1), m.density); u.push_back(k);
    Shape o; o.m = &m; o.hull = h; o.round = round; o.size = std::cbrt(v); o.who.stiff = true; o.who.many = 1; o.who.who[0] = (int)u.size() - 1; o.who.share[0] = 1; shapes.push_back(o); return (int)shapes.size() - 1;
  }
  // fine – шаг выбран так, чтобы разглядеть само столкновение.
  void step(D dt, bool fine = false, D close = 1e-3, int halved = 0) {
    std::vector<Unknown> was = u; Contacts before = contacts;
    contacts.find(u, shapes, dt, fall); Clock c{dt, fine}; for (auto& t : contacts.all) t.begin(u); for (auto& k : u) launch(k, c, fall);
    std::vector<Link*> all; for (auto& s : springs) all.push_back(s.get()); for (auto& t : contacts.all) all.push_back(&t);
    Effort e = settler.settle(u, all, c, close); effort.looks += e.looks; effort.rounds += e.rounds;
    if (e.left > LOOSE * close && halved < 6) { u = std::move(was); contacts = std::move(before); for (int k = 0; k < 2; k++) step(dt / 2, fine, close, halved + 1); return; } // не нашёл равновесия – ответу верить нельзя: шагнуть вдвое мельче
    effort.left = std::max(effort.left, e.left);
    for (Link* l : all) l->keep(u, dt); for (size_t i = 0; i < u.size(); i++) land(u[i], c, fall, settler.even[i]); for (auto& t : contacts.all) rubbed += t.lost;
  }
  // Связи сменились между шагами: убрать отслужившие и заново собрать, чем тело тянет себя сейчас.
  void renew() { std::erase_if(springs, [](auto& s) { return s->over; }); std::vector<Six> f(u.size()); for (auto& s : springs) s->look(u), s->force(f); for (size_t i = 0; i < u.size(); i++) u[i].pushed = f[i]; }
  Ledger count(D dt, bool fine = false) const {
    Ledger l; l.rubbed = rubbed; for (auto& s : springs) l.bent += s->energy(); for (auto& t : contacts.all) l.bent += t.energy();
    for (auto& k : u) if (!k.held) l.moving += k.mass * dot(k.speed, k.speed) / 2 + (k.stiff ? dot(k.spin, mul(k.about(), k.spin)) / 2 : 0), l.lying -= k.mass * dot(fall, k.at - k.speed * (fine ? 0 : dt / 2)); // при крупном шаге место ушло от скорости на полшага
    return l;
  }
  // С какой силой мир давит на тело: для ведомого рукой – чего ей стоит его вести, Н.
  V load(int unknown) const { return settler.even[unknown].go + settler.last[unknown].go; }
 private:
  Settler settler;
};
