// Неизвестные: точка (3 числа) и жёсткая форма (6). Их место, скорость и инерция. Почему они движутся – не знает.
#pragma once
#include <vector>
#include "turn.h"
struct Six { V go, spin; };                       // сдвиг и поворот; у точки поворота нет
inline Six operator+(Six a, Six b) { return {a.go + b.go, a.spin + b.spin}; }
inline Six operator*(Six a, D s) { return {a.go * s, a.spin * s}; }
inline D dot(Six a, Six b) { return dot(a.go, b.go) + dot(a.spin, b.spin); }
struct Block { M gg, gs, ss; };                   // жёсткость одного неизвестного: сдвиг–сдвиг, сдвиг–поворот, поворот–поворот
struct Unknown {
  D mass = 0; M inertia; bool stiff = false, held = false; int flock = -1; // stiff – жёсткая форма; flock – с какими точками составляет одно тело; held – ведёт рука: место задано, силы его не двигают
  V at, speed, was; Q turn, before; V spin;                 // место сейчас и в начале шага
  V aim; Q aimTurn; Six pushed; V whirl;                           // куда вынесла бы инерция; упругая сила в конце прошлого шага; вращение (момент импульса) в начале этого
  M about() const { M r = matrix(turn); return mul(mul(r, inertia), turned(r)); }
};
// Шаг времени.
// fine – шаг мельче самого столкновения: упругое меняет ход средней силой начала и конца (Newmark, 1959), волна не гаснет; место идёт за средней скоростью, и работа силы в точности равна убыли хода. Иначе волна и столкновение целиком внутри шага: всё берётся силой его конца (Euler), и место идёт за последней скоростью: тело останавливается, а отскок даёт закон.
// Уравнение шага: масса·heavy·(место – aim) = упругая + late·касания.
struct Clock { D dt; bool fine = false; D heavy() const { return 4 / (dt * dt); } D late() const { return fine ? 2 : 4; } };
inline void launch(Unknown& u, const Clock& c, V fall) {
  u.was = u.at; u.before = u.turn; D dt = c.dt; V go = u.speed * dt, spin = u.spin * dt; u.aim = u.at + go; u.aimTurn = u.turn;
  if (!u.held) { if (!c.fine) u.pushed = {}; u.aim += (u.pushed.go * (1 / u.mass) * 0.25 + fall * (c.late() / 4)) * (dt * dt); if (u.stiff) { // без сил хранится момент импульса, а не скорость вращения: у продолговатого она гуляет
    u.whirl = mul(u.about(), u.spin); Unknown half = u; half.turn = unit(turnBy(spin * 0.5) * u.turn); spin = mul(inverse(half.about()), u.whirl) * dt + mul(inverse(u.about()), u.pushed.spin) * (dt * dt / 4); } }
  u.at = u.held ? u.at + go : u.aim; if (u.stiff) u.aimTurn = unit(turnBy(spin) * u.turn), u.turn = u.aimTurn;
}
// even – упругая сила в конце шага. Силу касаний берём из того, куда тело пришло: сама она в жёстком касании от ошибки в микрон скачет на тысячи ньютонов.
inline void land(Unknown& u, const Clock& c, V fall, Six even) {
  if (u.held) return; D dt = c.dt, heavy = c.heavy(); M about = u.about(), light = inverse(about); V last = ((u.at - u.aim) * (u.mass * heavy) - even.go) * (1 / c.late()); u.speed += ((u.pushed.go + even.go) * 0.5 + last) * (dt / u.mass) + fall * dt;
  if (u.stiff) { V twist = (mul(about, turnOf(u.turn * back(u.aimTurn))) * heavy - even.spin) * (1 / c.late()); u.spin = mul(light, u.whirl + ((u.pushed.spin + even.spin) * 0.5 + twist) * dt); } u.pushed = even;
}
