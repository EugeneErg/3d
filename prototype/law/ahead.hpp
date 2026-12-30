// Удар, посчитанный наперёд. Пока шар летит, уже известно, куда он попадёт, поэтому считать можно понемногу в каждом кадре, а к касанию ответ готов.
// Время здесь – от касания. О том, сколько мс дают на кадр, не знает: это решает тот, кто зовёт.
#pragma once
#include "pose.hpp"
namespace law {
class Ahead {
 public:
  Body* body = nullptr; Ball* ball = nullptr;
  void open(Body& b, Ball& a) { body = &b; ball = &a; taken = 0; since = 0; keep(); }
  bool ready() const { return body->done(); }
  double end() const { return take[taken - 1].time; }  // докуда посчитано, с
  void think(int steps) {
    while (steps-- > 0 && !body->done()) {
      body->step();
      if (++since == every || body->done()) keep(), since = 0;
    }
  }
  // Как всё стояло в миг time, не позже посчитанного.
  void at(double time, Scene& out) const {
    int k = 1;
    while (k < taken - 1 && take[k].time < time) k++;
    between(take[taken > 1 ? k - 1 : 0], take[taken > 1 ? k : 0], body->blocks, time, out);
  }

 private:
  static constexpr int most_ = 96;
  int every = 16, since = 0, taken = 0;  // через сколько шагов запоминаем
  Scene take[most_];
  void keep() {
    if (taken == 0) every = 16;
    if (taken == most_) { for (int k = 0; k < most_ / 2; k++) take[k] = take[2 * k + 1]; taken = most_ / 2; every *= 2; }  // удар длиннее, чем думали: запоминаем вдвое реже
    Scene& s = take[taken++];
    for (int k = 0; k < body->blocks; k++) s.block[k] = {body->block[k].x(), body->block[k].f()};
    s.ball = ball->x(); s.time = body->time;
  }
};
}
