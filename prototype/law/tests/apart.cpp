// Вместе и порознь – одно и то же. Образцы считаются по очереди, по кругу поиска каждому; сосед не должен менять ничего, до последнего знака.
// Ловит общую память: 31 декабря у всех образцов был один снимок «каким тело было до шага», и неудачный шаг возвращал чужие грани – между улетевшими кусками натягивалось дерево.
// Запуск: apart нарезка [кадров]
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <memory>
#include "../show/rigs.hpp"
namespace law { D power(D x, D y) { return std::pow(x, y); } }
using namespace law;
struct Bench { Large body; Steady run; Cutter cutter; Puller puller; Rig* rig; };
static void set(Bench& b, const Mix& m, bool across, bool pulls, float grain, unsigned dice) {
  b.body.along[0] = across ? V{1, 0, 0} : V{0, 1, 0}; b.rig = pulls ? static_cast<Rig*>(&b.puller) : &b.cutter; b.rig->open(b.body, b.run, m, pulls ? 1.6e-4f : .02f, grain, dice);
}
static bool frame(Bench& b, int& round) { if (b.rig->ended) return false; const bool more = b.rig->step(round ? 0 : D(1) / 60, 1); round = more && round < 60 ? round + 1 : 0; return round; }
int main(int argc, char** argv) {
  const unsigned dice = argc > 1 ? unsigned(atoi(argv[1])) : 92961; const int frames = argc > 2 ? atoi(argv[2]) : 40;
  constexpr int all = 4; const Mix row[all] = {wood, wood, granite, granite}; const bool across[all] = {true, false, false, false}, pulls[all] = {false, false, false, true}; const char* name[all] = {"дерево поперёк", "дерево вдоль", "гранит, нож", "гранит, тянут"};
  auto alone = std::make_unique<Bench[]>(all), among = std::make_unique<Bench[]>(all);
  for (int k = 0; k < all; k++) { set(alone[k], row[k], across[k], pulls[k], pulls[k] ? .01f : .004f, dice); set(among[k], row[k], across[k], pulls[k], pulls[k] ? .01f : .004f, dice); }
  for (int k = 0; k < all; k++) for (int f = 0, r = 0; f < frames; f++) while (frame(alone[k], r)) {}
  int round[all] = {}, done[all] = {};
  for (bool any = true; any;) { any = false; for (int k = 0; k < all; k++) if (done[k] < frames) { any = true; if (!frame(among[k], round[k])) done[k]++; } }  // по кругу каждому
  for (int k = 0; k < all; k++) {
    const Body &a = alone[k].body, &b = among[k].body; int off = 0;
    for (int i = 0; i < a.blocks; i++) off += std::memcmp(&a.block[i].moved, &b.block[i].moved, sizeof(V)) || std::memcmp(&a.block[i].bent, &b.block[i].bent, sizeof(M3));
    printf("%s: блоков разошлось %d из %d, надорвано %d и %d\n", name[k], off, a.blocks, a.opened, b.opened);
  }
}
