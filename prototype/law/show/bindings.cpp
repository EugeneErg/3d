// Четыре куба для страницы: каждый в своём мире, закон и код одни.
#include "host.hpp"
#include "../ahead.hpp"
#include "../after.hpp"
#include "../measure.hpp"
#include "drawing.hpp"
#include "../stuffs.hpp"
using namespace law;
namespace {
constexpr int most_ = 4;
Large body[most_]; Floor ground; Ball ball[most_];
Ahead ahead[most_]; After after[most_]; Slow slow;
stiff::World world;
// Мир идёт впереди экрана: line – как он стоял на последних шагах, now – то, что показываем.
constexpr int line_ = 12;
Scene line[line_][most_], now[most_];
int kept = 0; double clock_ = 0; float speed_ = 0;  // сколько шагов помним; докуда дошёл мир, с от касания
constexpr double tick = 1. / 60;
constexpr int room = 120000;
Corner corner[room];
Drawing<> whole[most_], half[most_];
struct Round { float at[3], radius, turn[4], stuff, heat; } round_[most_];
V side(int k) { return {0.3f + (k & 1 ? 0.13f : -0.13f), 0, 0.3f + (k & 2 ? 0.13f : -0.13f)}; }
// Для мира жёстких тел: плотность, трение, отскок. Рваться там нечему. Числа – прежней страницы.
stiff::Stuff rigid(float density, float friction, float bounce, float rolling = 0) { stiff::Stuff s; s.density = density; s.friction = friction; s.bounce = bounce; s.rolling = rolling; return s; }
}
EXPORT void open(float speed, float fine, float rough, int dice) {
  const Matter row[most_] = {granite, iron, lead, rubber};
  const float bounce[most_] = {0.25f, 0.2f, 0.05f, 0.7f};
  world.open({0.6f, 0.3f, 0.6f});
  world.gravity.add({0.3f, -6.371e6f, 0.3f}, 3.982e14f);  // Земля: 9,81 м/с²
  for (int k = 0; k < most_; k++) world.addStuff(rigid(row[k].density, row[k].rubs, bounce[k]));
  world.addStuff(rigid(iron.density, 0.4f, 0.35f, 0.012f));
  clock_ = 0; kept = 0; speed_ = speed;
  for (int k = 0; k < most_; k++) {
    Body& b = body[k];
    b.open(row[k], {0.05f, 0.05f, 0.05f}, {{0, 0.05f, 0}, fine, rough}, unsigned(dice));
    ball[k].radius = 0.05f; ball[k].mass = 4.08f; ball[k].start = {0, 0.15f, 0}; ball[k].moved = {}; ball[k].v = {0, -speed, 0};
    b.weight = ball[k].weight = {&world.gravity, {one(), side(k)}};
    b.meet(ground); b.meet(ball[k]);
    ahead[k].open(b, ball[k]); after[k].here = false;
    whole[k].open(b, false); half[k].open(b, true);
  }
}
// Подумать над ударом k ещё steps шагов. Возвращает, готов ли он.
EXPORT int think(int k, int steps) { ahead[k].think(steps); return ahead[k].ready(); }
// Докуда посчитан удар k, с от касания; готовый – сколько угодно вперёд.
EXPORT float known(int k) { return ahead[k].ready() ? 1e9f : float(ahead[k].end()); }
// Мир – ещё на шаг вперёд. Удары должны быть посчитаны дальше этого шага. Возвращает, докуда дошёл.
EXPORT float foresee() {
  // Шаг – в кадр, но мир останавливается там, где очередной удар кончился: с этого мига его куски живут в мире.
  double to = clock_ + tick;
  for (int k = 0; k < most_; k++) if (!after[k].here && ahead[k].ready() && ahead[k].end() < to) to = ahead[k].end();
  const float step_ = float(to - clock_);
  world.step(step_);
  clock_ = to;
  if (kept == line_) { for (int i = 1; i < line_; i++) for (int k = 0; k < most_; k++) line[i - 1][k] = line[i][k]; kept--; }
  for (int k = 0; k < most_; k++) {
    if (!after[k].here && ahead[k].ready() && ahead[k].end() <= clock_) after[k].take(world, body[k], ball[k], side(k), k, most_);
    if (after[k].here) after[k].live(world, slow, step_), after[k].see(world, side(k), clock_, line[kept][k]); else line[kept][k].time = -1;
  }
  kept++;
  return float(clock_);
}
// Показать миг time, с от касания. Мир должен быть уже не раньше.
EXPORT void show(float time) {
  for (int k = 0; k < most_; k++) {
    if (after[k].here && time >= ahead[k].end()) {
      int i = kept - 1;
      while (i > 0 && line[i - 1][k].time >= 0 && line[i][k].time > time) i--;
      between(line[i][k], line[i + 1 < kept ? i + 1 : i][k], body[k].blocks, time, now[k]);
    } else ahead[k].at(time > 0 ? time : 0, now[k]);
    if (time < 0) now[k].ball.y -= time * speed_;  // ещё летит
  }
}
EXPORT int pieces(int k) { D share; return body[k].pieces(share); }
EXPORT float largest(int k) { D share; body[k].pieces(share); return float(share); }
EXPORT float dented(int k) { return float(dent(body[k], {0.05f, 0.05f, 0.05f})); }
EXPORT const Corner* corners() { return corner; }
// only – показать один куб, -1 – все; sliced – разрезать пополам.
EXPORT int drawCorners(int only, int sliced) {
  int c = 0;
  for (int k = 0; k < most_; k++) if (only < 0 || only == k) c += (sliced ? half : whole)[k].draw(body[k], now[k], side(k).x, side(k).z, float(k), 293, corner + c, room - c);
  return c;
}
EXPORT int objects() { int n = most_; for (int k = 0; k < most_; k++) n += pieces(k); return n; }  // куски и шары
EXPORT int particles() { int n = most_; for (int k = 0; k < most_; k++) n += body[k].blocks; return n; }
EXPORT const Round* balls() { return round_; }
EXPORT int drawBalls(int only) {
  int n = 0;
  for (int k = 0; k < most_; k++) if (only < 0 || only == k) { const V x = now[k].ball + side(k); round_[n++] = {{x.x, x.y, x.z}, float(ball[k].radius), {1, 0, 0, 0}, 4, 293}; }
  return n;
}
