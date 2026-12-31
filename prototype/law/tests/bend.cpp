// Изгиб: брусок 25×25×410 мм на двух валиках через 356 мм, сверху посередине его держит и опускает планка (малый образец ASTM D143; там давит скруглённый нажим).
// Планка, а не нажим: балка, которая просто лежит, качается на трёх-четырёх точках, и поиск равновесия на этом вязнет.
// Прочность – по формуле упругой балки, 3FL/2bh², как её пишут в справочниках. Запуск: bend какие зерно_м скорость_мм/с подробно зерно_посередине_м кадр_с полпланки_м
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <memory>
#include "../snap.hpp"
#include "../stuffs.hpp"
namespace law { D power(D x, D y) { return std::pow(x, y); } }
using namespace law;
int main(int argc, char** argv) {
  const char* only = argc > 1 ? argv[1] : "wg"; const float grain = argc > 2 ? atof(argv[2]) : .0075f; const D pace = (argc > 3 ? atof(argv[3]) : 1.3) / 1000; const bool loud = argc > 4 && atoi(argv[4]); const float least_ = argc > 5 ? atof(argv[5]) : grain; const D tick = argc > 6 ? atof(argv[6]) : 1 / 60.f; const D pad = argc > 7 ? atof(argv[7]) : .006;
  struct { char key; const char* name; Mix m; D slower, until; } set[] = {{'w', "дерево вдоль", wood, 1, .03}, {'x', "дерево поперёк", wood, 4, .03}, {'m', "раствор", mortar, 30, .01}, {'b', "бетон", concrete, 30, .01}, {'g', "гранит", granite, 30, .01}, {'i', "железо", iron, 1, .03}, {'l', "свинец", lead, 1, .03}, {'r', "резина", rubber, 1, .03}};
  setbuf(stdout, nullptr);
  constexpr float half = .0125f, reach = .205f; const D span = .356f; const double form = 3 * span / (2 * 8 * half * half * half);  // Па на ньютон
  for (auto& s : set) for (unsigned dice : {77123u, 1234577u, 998877u}) {
    if (!strchr(only, s.key)) continue;
    auto b = std::make_unique<Large>(); auto run = std::make_unique<Steady>(); Clutch nose; Roller prop[2];
    if (s.key == 'w') b->along[0] = {1, 0, 0};
    b->open(s.m, {reach, half, half}, {{0, 0, 0}, least_, grain, {1, 0, 0}}, dice);
    nose.pace = {0, -pace / s.slower, 0}; b->clasp(nose, {0, 1, 0}, {1, 0, 0}, pad);
    for (int k = 0; k < 2; k++) prop[k].radius = .0125f, prop[k].at = {(k ? 1 : -1) * span / 2, -prop[k].radius, 0}, b->meet(prop[k]);
    run->open();
    double work = 0, all = 0, worst = 0, top = 0, topAt = 0, next = 0, was = 0, young = 0; int frames = 0, direct = 0, stuck = 0; D share = 1;
    for (; frames < 6000; frames++) {
      const auto t = std::chrono::steady_clock::now(); const D y = nose.moved.y;
      run->go(*b, tick); direct += run->steps; stuck += run->slow.stuck;
      const double ms = std::chrono::duration<double>(std::chrono::steady_clock::now() - t).count() * 1e3; worst = std::max(worst, ms); all += ms;
      const double f = -b->pulled(0).y;
      work += (f + was) / 2 * (y - nose.moved.y); was = f;
      const double sag = -nose.moved.y;
      if (f * form > top) top = f * form, topAt = sag;
      if (frames > 20) young = std::max(young, f * form / sag * span * span / (12 * half));  // E = σL²/6hδ
      if (loud && sag >= next) { double flowed = 0; for (int k = 0; k < b->blocks; k++) flowed = std::max<double>(flowed, b->block[k].in.flowed); printf("  %6.2f мм  %7.1f МПа  утекло %.4f надорвано %d шагов %d\n", sag * 1e3, f * form / 1e6, flowed, b->opened, run->steps); next = sag + (s.key == 'g' ? 2e-5 : 5e-4); }
      if ((b->cracked() && !run->snapping && f * form < top / 5) || sag > s.until || !(f == f)) break;
    }
    // Откуда пошла трещина: где работы ушло больше, у растянутой (низ) или у сжатой стороны.
    double low = 0, up = 0; for (int k = 0; k < b->seams; k++) for (int j = b->seam[k].first; j < b->seam[k].first + b->seam[k].count; j++) if (b->joint[j].dead()) (b->block[b->seam[k].a].rest.y + b->joint[j].at_a.y < half ? low : up) += b->joint[j].area;
    printf("%s блоков %d: прочность %.1f МПа при %.2f мм, жёсткость %.1f ГПа, кончил на %.2f мм%s, разорвано снизу/сверху %.1f/%.1f см², кусков %d; работа %.2f Дж, набралось %.2f (%+.1f %%); мс на кадр %.1f, худший %.0f, кругов %d, застревал %d из %d\n", s.name, b->blocks, top / 1e6, topAt * 1e3, young / 1e9, (-nose.moved.y) * 1e3, b->cracked() ? " сломан" : "", low * 1e4, up * 1e4, b->pieces(share), work, b->energy(), (b->energy() / work - 1) * 100, all / std::max(1, frames), worst, direct, stuck, frames);
  }
}
