// Тело: блоки, грани между ними и опоры снаружи. Только порядок действий; как отвечает блок, грань и касание, знают они сами.
#pragma once
#include "cells.hpp"
#include "joint.hpp"
#include "mix.hpp"
#include "touch.hpp"
namespace law {
class Body {
 public:
  static constexpr int maxBlocks = Cells::most, maxSeams = maxBlocks * 10, maxJoints = 24000, maxSkins = 60000, maxPatches = maxBlocks * 4, maxTouches = 6000, maxBonds = 2000;  // у самого большого тела
  static constexpr D dense = 0.4;  // м между точками кожи на метр блока. Точность
  static constexpr D grip = 5e9f;  // Па/м, упор не мягче этого: 1 МПа вдавливает не глубже 0,2 мм, иначе мягкое тело видно утоплено в опору. Точность
  Matter m, inlay, glue, steel, sleeve;  // основа; камни в ней; граница между ними; прутья; как они держатся. У однородного всё это – одно
  const Matter& of(int k) const { const int s = block[k].stone; return s > 0 ? inlay : s < 0 ? steel : m; }
  const Matter& of(const Seam& s) const { const int a = block[s.a].stone, b = block[s.b].stone; return a == b ? of(s.a) : a < 0 || b < 0 ? sleeve : glue; }  // чем держится грань
  V along[families] = {{0, 1, 0}, {1, 0, 0}, {0, 0, 1}};  // куда смотрят волокна в покое, единицы: как выпилили кусок
  Block* block; Polyhedron* shape; int blocks = 0;  // shape – в покое, от своей середины
  Seam* seam; int seams = 0;
  Joint* joint; int joints = 0;
  Skin* skin; int skins = 0, outer = 0;  // первые outer – наружные; дальше – скрытые грани, по две на точку грани
  Patch* patch; int patches = 0;
  Obstacle* around[Skin::most_] = {}; int obstacles = 0;
  Touch* touch; int touches = 0; bool touched = false, leaning = false;  // кто прижат сейчас; есть ли среди опор подвижная; есть ли вообще
  Bond bond[maxBonds]; int bonds = 0;  // приклеенное к опорам
  int opened = 0;  // сколько точек надорвано
  bool eased = false;  // досталось ли блокам что-то от разошедшихся граней (Block::settled). У куска остаётся, даже если свои грани целы
  Ledger book;
  D haste = 1;  // во сколько раз быстрее времени едут опоры в прямом шаге, см. snap.hpp
  double time = 0;  // двойной точности: шаг бывает в сто миллионов раз короче опыта
  D dt = 0, calm = 0;  // calm – сколько времени ни одна подвижная опора не касается

  Body(const Body&) = delete; Body& operator=(const Body&) = delete;
  void open(const Mix& mix, Vec3 half, const Grain& grain, unsigned dice, stiff::real waist = 0, const Cage& cage = {}) {
    m = mix.base; inlay = mix.inlay; glue = mix.glue(); steel = cage.rods ? cage.steel : m; sleeve = cage.rods ? welded(m, cage.bond) : m; blocks = seams = joints = skins = patches = obstacles = bonds = opened = 0; eased = false; time = 0; calm = 0; book = {};
    static Cells cells; cells.waist = waist;
    for (int k = 0; k < families; k++) cells.along[k] = {along[k].x, along[k].y, along[k].z}, cells.squeezed[k] = m.strands[k].stiff > 0 ? 1 - 1 / root(1 + m.strands[k].stiff / young(m)) : 0;
    cells.scatter(half, grain, dice, cage, room.blocks);
    static int stone[Cells::most]; cells.strew(mix.share, mix.size, half, dice, stone);
    for (int k = 0; k < cells.count; k++) add(cells.cell(k, half), half.y, stone[k]);
    for (int k = 0; k < blocks; k++) for (int q = 0; q < shape[k].faces; q++) if (shape[k].face[q].neighbour < 0) bare(k, shape[k].face[q]);
    outer = skins;
    for (int k = 0; k < blocks; k++) for (int q = 0; q < shape[k].faces; q++) if (shape[k].face[q].neighbour > k) bind(k, shape[k].face[q], dice);
    pace();
    quiet = 2 * 2 * most(half.x, most(half.y, half.z)) / root(m.shear / m.density);
  }
  // Стать куском другого тела: блоки группы g со всем, что они помнят. Сломанные грани становятся кожей. Шаг берём прежний: у куска связей меньше, дрожит он не быстрее.
  void take(const Body& o, int g) {
    m = o.m; inlay = o.inlay; glue = o.glue; steel = o.steel; sleeve = o.sleeve; for (int k = 0; k < families; k++) along[k] = o.along[k];
    blocks = seams = joints = skins = patches = obstacles = bonds = opened = 0; eased = o.eased; time = 0; calm = 0; book = {}; weight = o.weight; facing = o.facing;
    dt = calmest = o.calmest; quiet = o.quiet;
    static int own[maxBlocks];
    for (int k = 0; k < o.blocks; k++) { own[k] = -1; if (o.block[k].group == g) own[k] = blocks, block[blocks] = o.block[k], block[blocks].group = 0, shape[blocks++] = o.shape[k]; }
    for (int k = 0; k < blocks; k++) for (int q = 0; q < shape[k].faces; q++) {
      stiff::Face& a = shape[k].face[q];
      if (a.neighbour >= 0 && (a.neighbour = own[a.neighbour]) < 0) a.fresh = true;
      if (a.neighbour < 0) bare(k, a);
    }
    outer = skins;
    for (int k = 0; k < o.seams; k++) if (const Seam& was = o.seam[k]; own[was.a] >= 0 && own[was.b] >= 0) {
      Seam& s = seam[seams++]; s = was; s.a = own[was.a]; s.b = own[was.b]; s.first = joints;
      for (int j = was.first; j < was.first + was.count; j++) {
        Joint& t = joint[joints++]; t = o.joint[j]; opened += !t.whole();
        skin[skins++] = cover(s.a, t.at_a, t.area, s.area, s.normal); skin[skins++] = cover(s.b, t.at_b, t.area, s.area, s.normal);
      }
    }
  }
  // Удар кончился: опоры отпустили, и поперечная волна прошла тело туда и обратно – рваться и гнуться больше не с чего.
  bool done() const { return calm > quiet; }
  D quietness() const { return quiet; }
  void meet(Obstacle& o) { for (int k = 0; k < skins; k++) skin[k].sunk[obstacles] = k < outer ? 0 : -1; around[obstacles++] = &o; }
  // Приклеить к захвату наружную кожу, которая смотрит в сторону way: всю или полоску шириной 2·within посередине тела, поперёк line.
  // only – взяться только за этот прут, −1, −2 …
  void clasp(Clutch& o, V way, V line = {}, D within = PLENTY, int only = 0) {
    meet(o);
    for (int k = 0; k < patches; k++) if (!only || block[patch[k].block].stone == only) for (int s = patch[k].first; s < patch[k].first + patch[k].count; s++)
      if (const D far = dot(block[skin[s].block].rest + skin[s].at, line); far * far < within * within && bonds < maxBonds && dot(patch[k].out, way) > D(0.99)) bond[bonds++] = {s, obstacles - 1, &o, block[skin[s].block].shift(skin[s].at)};
  }
  V pulled(int o) const { V f; for (int k = 0; k < bonds; k++) if (bond[k].obstacle == o) f += tug(bond[k]); return f; }  // с какой силой захват держит тело, Н
  double energy() const {
    double e = book.all();
    for (int k = 0; k < obstacles; k++) e += around[k]->energy();
    for (int k = 0; k < blocks; k++) e += block[k].energy(of(k), along);
    return e;
  }
  // Сколько в теле движения и упругости в этот миг, Дж: без тепла и без того, что запасли касания.
  double lively() {
    strain(); double e = 0;
    for (int k = 0; k < blocks; k++) e += block[k].energy(of(k), along);
    for (int k = 0; k < seams; k++) if (const Seam& s = seam[k]; s.whole && !loosed(s)) { const V gap = apart(s, s.at_a, s.at_b); e += s.area * Stay{s.firm, s.eases, s.firm * least(1, of(s).firm / of(s).shear)}.stored(root(dot(gap, gap) + dot(s.tilt * s.spread, s.tilt))); }
    return e;
  }
  // Все силы в этот миг. dt – шаг, за который трётся кожа; 0 – самый крупный, при котором прямой счёт ещё устойчив.
  void forces(D step, bool leans = true) {
    book.springs = 0;
    strain();
    D hurry = 1; const D passed = step > 0 ? step : dt * haste;  // опоры спешат – течёт быстрее, чем в жизни: скорость считаем по их времени
    for (int k = 0; k < blocks; k++) { Block& b = block[k]; book.heat += b.resist(of(k), along, passed); b.force = alone || b.gone ? V{} : weight.at(b.x()) * b.mass; hurry = most(hurry, b.hurry); }
    dt = step > 0 ? step : calmest / hurry;
    for (int k = 0; k < seams; k++) if (loosed(seam[k])) continue; else if (seam[k].whole) hold(seam[k]); else part(seam[k]);
    if (leans) lean();
  }
  // Опоры. Отдельно – когда шаг решает не само тело, а пара: трению нужен он.
  void lean() {
    touched = leaning = false; touches = 0;
    if (alone) return;
    for (int k = 0; k < blocks; k++) {
      const M3 f = block[k].f();
      swell[k] = root(dot(f, f));  // во сколько раз самое большее вытянут блок
      for (int o = 0; o < obstacles; o++) close[k][o] = around[o]->feel(block[k].x()).deep > -block[k].reach * swell[k];
    }
    for (int k = 0; k < bonds; k++) cling(bond[k]);
    for (int k = 0; k < patches; k++) {
      const Patch& p = patch[k];
      for (int o = 0; o < obstacles; o++) if (close[p.block][o] && around[o]->feel(block[p.block].place(p.at)).deep > -p.wide * swell[p.block])
        for (int s = p.first; s < p.first + p.count; s++) touched |= press(skin[s], o);
    }
    if (opened) for (int k = 0; k < seams; k++) if (const Seam& s = seam[k]; !s.whole) for (int o = 0; o < obstacles; o++) if (close[s.a][o] || close[s.b][o])
      for (int j = s.first; j < s.first + s.count; j++) if (joint[j].dead()) touched |= press(skin[outer + 2 * j], o) | press(skin[outer + 2 * j + 1], o);
  }
  void go() { for (int k = 0; k < blocks; k++) block[k].move(dt); time += dt; }
  // Прямой шаг: для ударов, где важна волна.
  void step() {
    forces(0);
    calm = touched ? 0 : calm + dt;
    for (int k = 0; k < blocks; k++) block[k].move(dt);
    for (int k = 0; k < obstacles; k++) around[k]->move(dt * haste);
    time += dt;
  }
  Weight weight;       // притяжение; без него тело невесомо
  bool alone = false;  // ни опор, ни веса: только само вещество
  D facing = 1;        // упор в неподвижное – 1; в такое же подвижное – 2: частота пары k·(1/m + 1/m). Нужна шагу, задавать до open
  // Касается ли подвижной опоры прямо сейчас.
  bool met() const {
    if (bonds) return true;
    for (int k = 0; k < outer; k++) for (int o = 0; o < obstacles; o++) if (around[o]->drives() && around[o]->feel(block[skin[k].block].place(skin[k].at)).deep > 0) return true;
    return false;
  }
// Поставить на опору, которая не едет: сдвинуть так, чтобы коснулась самая глубокая точка. Парящее опускается, только если притяжение тянет к опоре.
  void rest() {
    for (int o = 0; o < obstacles; o++) if (!around[o]->drives()) {
      Near most_{-9, {}};
      for (int k = 0; k < outer; k++) { const Near a = around[o]->feel(block[skin[k].block].place(skin[k].at)); if (a.deep > most_.deep) most_ = a; }
      if (most_.deep > 0 || dot(weight.at(block[0].x()), most_.normal) < 0) for (int k = 0; k < blocks; k++) block[k].moved += most_.normal * most_.deep;
    }
  }
  int feeling() const { return opened ? skins : outer; }  // сколько точек кожи сейчас могут чего-то коснуться: скрытые – только у надорванного
  bool cracked() const { return opened > 0; }  // есть ли надорванные точки
  // Как точка надорванной грани отвечает на расхождение сейчас.
  Joint::Slack slack(const Seam& s, const Joint& j) const { if (loosed(s)) return {}; if (j.whole()) { const D f = sideOf(s).stay.at(len(j.gap)); return {f, f, 0, {}, {}}; } const M3& back = block[s.a].back; const V n = back * s.normal; return j.slack(of(s), s.firm, block[s.a].f(), n * (1 / len(n))); }
  bool loosed(const Seam& s) const { return block[s.a].gone || block[s.b].gone; }  // одна из сторон вышла из счёта: упираться не во что
  bool parted(const Seam& s) const {
    if (s.whole) return false;
    for (int k = s.first; k < s.first + s.count; k++) if (!joint[k].dead()) return false;
    return true;
  }
  // Куски – блоки, которые ещё держатся друг за друга. Возвращает их число; share – доля самого большого.
  // Сечение Вороного оставляет между блоками лоскутки в доли мм². Два куска, которых держит один такой лоскуток, – уже два куска: иначе они разлетались на метры, а числились одним телом.
  // Сетки зёрен чистят от них так же (regularization: Quey, Dawson и Barbe, 2011, по памяти). Точность.
  static constexpr D sliver = 0.02f;  // сторона лоскутка, доля расстояния между блоками
  bool joins(const Seam& s) const { const V far = block[s.b].rest - block[s.a].rest; return !parted(s) && s.area > sliver * sliver * dot(far, far); }
  int pieces(D& share) {
    for (int k = 0; k < blocks; k++) block[k].group = k;
    auto find = [&](int k) { while (block[k].group != k) k = block[k].group = block[block[k].group].group; return k; };
    for (int k = 0; k < seams; k++) if (joins(seam[k])) block[find(seam[k].a)].group = find(seam[k].b);
    static D held[maxBlocks];
    int n = 0; D all = 0, top = 0;
    for (int k = 0; k < blocks; k++) held[k] = 0;
    for (int k = 0; k < blocks; k++) block[k].group = find(k), held[block[k].group] += block[k].volume, all += block[k].volume;
    for (int k = 0; k < blocks; k++) if (held[k] > 0) n++, top = most(top, held[k]);
    share = top / all;
    return n;
  }

  // Трещина пересекла блок насквозь, и держаться ему больше не за что. В первый раз он становится отдельным целым обломком: иначе держал бы сотую долю прочности и тёк под ножом, вытягиваясь в иглу.
  // Во второй раз он мельче всего, что различает закон, и становится крошкой: масса, место и скорость прежние, упора нет. Так раздробленные ячейки делают частицами, а не удаляют (adaptive solid to SPH, LS-DYNA).
  void shed() {
    static bool held[maxBlocks]; for (int k = 0; k < blocks; k++) held[k] = uncut(of(k), block[k].in) > 0;
    for (int k = 0; k < seams; k++) if (!parted(seam[k])) held[seam[k].a] = held[seam[k].b] = true;
    for (int k = 0; k < blocks; k++) if (!held[k]) {
      Block& q = block[k]; if (q.gone) continue;
      if (q.in.loose) { const double flies = q.mass * dot(q.v, q.v) / 2; book.heat += q.energy(of(k), along) - flies; q.leave(flies); continue; }
      const double was = q.moving(); const M3 f = q.f(), s = inverse(q.lazy), now = f * s * flip(f), turns = q.df * s * flip(f);
      M3 i = one() * (now.a[0][0] + now.a[1][1] + now.a[2][2]) - now;
      q.df = spinning(inverse(i) * V{turns.a[2][1] - turns.a[1][2], turns.a[0][2] - turns.a[2][0], turns.a[1][0] - turns.a[0][1]}) * f;
      q.in.pores = 0; q.in.loose = true;
      book.heat += was - q.moving();
    }
  }

  // Улетевшее: кусок, который сейчас не касается ни одной из двух первых опор и отошёл от всех, кто касается, дальше, чем блоки достают. Закону в нём считать нечего, а кувырок в воздухе потребовал бы крошечных шагов на всё тело. Дальше он летит жёстким телом (after.hpp).
  void release() {
    static bool stays[maxBlocks], near_[maxBlocks]; D share; if (pieces(share) < 2) return;
    for (int k = 0; k < blocks; k++) stays[k] = near_[k] = false;
    bool any = false;
    for (int k = 0; k < touches; k++) if (touch[k].obstacle < 2) stays[block[skin[touch[k].skin].block].group] = any = true;
    if (!any) return;
    for (int i = 0; i < blocks; i++) if (const int g = block[i].group; !block[i].gone && !stays[g] && !near_[g]) for (int o = 0; o < blocks; o++) if (stays[block[o].group]) {
      const D far = block[i].reach * len_(block[i].f()) + block[o].reach * len_(block[o].f()); const V d = block[i].x() - block[o].x();
      if (dot(d, d) < far * far) { near_[g] = true; break; }
    }
    const double had = lively(); any = false;
    for (int k = 0; k < blocks; k++) if (Block& q = block[k]; !q.gone && !stays[q.group] && !near_[q.group]) q.leave(q.energy(of(k), along)), any = true;
    if (any) book.heat += had - lively();  // что было запасено в гранях между ушедшими
  }

  // Разошлось ли: первые две опоры – те, между которыми рвут, – держали тело, но ни один кусок не держится сразу за обе. Остальные опоры только направляют.
  bool severed() {
    static int leant[maxBlocks]; int all = 0;
    D share; pieces(share);
    for (int k = 0; k < blocks; k++) leant[k] = 0;
    for (int k = 0; k < blocks; k++) leant[block[k].group] |= block[k].leant & 3, all |= block[k].leant & 3;
    if (all != 3) return false;
    for (int k = 0; k < blocks; k++) if (leant[k] == 3) return false;
    return true;
  }

  // Насколько жёстко блок держит за грань такой площади, Па/м. Расхождение на грани – это растяжение блока на площадь/объём, и держит он своим модулем Юнга;
  // граней у него много, и расходиться могут все сразу, отсюда их число. Меньше – блоки разъезжались бы сами (Bassi и Rebay, 1997; Arnold и др., 2002; по памяти).
  D stiffness(int k, D area, V normal) const { return (young(of(k)) + cut(of(k), along, normal, &Strands::stiff)) * shape[k].faces * area / block[k].volume; }
  D firmOf(int k, D face, V normal) const { return most(stiffness(k, face, normal), grip); }  // упор кожи блока k на его грани, Па/м

 protected:
  static D len_(const M3& f) { return root(dot(f, f)); }  // во сколько раз самое большее вытянут блок
  struct Capacity { int blocks, seams, joints, skins, patches, touches; } room;
  Body() = default;

 private:
  D calmest = 0, quiet = 0;               // шаг для тела в покое; сколько ждать после касания, с
  // Блоки вытянуты вдоль волокон в (жёсткость вдоль / поперёк)^¼ раз (cells.hpp), отсюда и длина.
  static void sized(Block& b, const Matter& m) { b.in.wide = wideOf(b); b.in.run = b.in.wide * power(1 + m.strands[0].stiff / young(m), D(1) / 6); }
  static D wideOf(const Block& b) { return power(b.volume, 1. / 3); }
  V apart(const Seam& s, V at_a, V at_b) const { return block[s.b].shift(at_b) - block[s.a].shift(at_a); }  // в покое – ноль: точка одна
  void strain() {
    for (int k = 0; k < blocks; k++) block[k].whole = eased ? block[k].f() * block[k].settled : block[k].f();
    for (int k = 0; k < seams; k++) {
      Seam& s = seam[k]; Block &a = block[s.a], &b = block[s.b];
      auto stretch = [&](V gap, D area) { a.stretch(a.whole, gap, s.normal, area); b.stretch(b.whole, gap, s.normal, area); };
      if (s.whole) { s.gap = apart(s, s.at_a, s.at_b); s.tilt = b.bent - a.bent; stretch(s.gap, s.area); }
      else for (int i = s.first; i < s.first + s.count; i++) { Joint& j = joint[i]; j.gap = apart(s, j.at_a, j.at_b); if (j.whole()) stretch(j.gap, j.area); }
    }
  }
  struct Side { V n, pulls; Stay stay; Grasp grasp; Bridge bridge; };  // нормаль сейчас; напряжение соседей на грани; упор; сколько грань держит
  Side sideOf(const Seam& s) const {
    const Matter& m = of(s);
    const Block &a = block[s.a], &b = block[s.b];
    V n = a.back * s.normal; const D far = len(n), left = far * det(a.whole);  // left – какая доля площади осталась: силы здесь на исходную, а прочность – на нынешнюю
    n = n * (1 / far);
    const V pulls = (a.load * s.normal + b.load * s.normal) * D(0.5);
    const Bridge bridge = bridged(m, a.slope, n, pulls);
    const D holds = (s.strength + bridge.tears) * left * least(sound(of(s.a), a.in), sound(of(s.b), b.in));
    return {n, pulls, {s.firm, s.eases, s.firm * least(1, m.firm / m.shear)}, {holds, cohesion(m) * (1 + bridge.tears / m.tears) * left * least(sound(of(s.a), a.in), sound(of(s.b), b.in)), m.rubs}, bridge};
  }
  void ease(Seam& s, D far, D area) {
    const Matter& m = of(s);
    const D spare = least(block[s.a].spare, block[s.b].spare);
    const D before = s.drawn; s.drawn = far;  // запас, который теряет ослабший упор, – тот, что был до этого шага
    if (s.firm * far <= spare || spare >= s.eases) return;
    const D slope = s.firm * least(1, m.firm / m.shear);
    book.heat += area * (Stay{s.firm, s.eases, slope}.stored(least(before, far)) - Stay{s.firm, spare, slope}.stored(least(before, far))); s.eases = spare;
  }
  void hold(Seam& s) {
    Block &a = block[s.a], &b = block[s.b];
    { const M3 part = s.tilt * s.spread; ease(s, root(dot(s.gap, s.gap) + dot(part, s.tilt)), s.area); }
    const Side w = sideOf(s);
    const Seam::Pull f = s.hold(w.pulls, w.n, w.stay, w.grasp, book);
    a.push(s.at_a, f.force); b.push(s.at_b, f.force * -1);
    a.pull = a.pull + f.turn; b.pull = b.pull - f.turn;
  }
 public:
  // Внутри блока напряжение одно, а в изогнутом теле оно от края к краю меняется. Уклон – по соседям, наименьшими квадратами (patch recovery, Zienkiewicz и Zhu, 1992); через трещину не смотрим.
  struct Fall { M3 by[3]; V at(V n, V r) const { return (by[0] * r.x + by[1] * r.y + by[2] * r.z) * n; } };  // на сколько меняется load на метр вдоль каждой оси
  void fall(Fall* out) const {
    static M3 spans[maxBlocks];
    for (int k = 0; k < blocks; k++) spans[k] = {}, out[k] = {};
    for (int k = 0; k < seams; k++) if (const Seam& s = seam[k]; s.whole && !loosed(s)) {
      const V d = block[s.b].rest - block[s.a].rest; const D w = s.area / dot(d, d); const M3 more = block[s.b].load - block[s.a].load; const D q[3] = {d.x * w, d.y * w, d.z * w};
      for (int side = 0; side < 2; side++) { const int e = side ? s.b : s.a; law::add(spans[e], d, d, w); for (int i = 0; i < 3; i++) out[e].by[i] = out[e].by[i] + more * q[i]; }
    }
    constexpr D blind = 0.01f;  // куда соседей почти нет, туда уклона не выдумываем. Точность
    for (int k = 0; k < blocks; k++) {
      const M3& s = spans[k]; const D all = s.a[0][0] + s.a[1][1] + s.a[2][2]; if (all <= 0) continue;
      const M3 back = inverse(s + one() * (all * blind)); const Fall was = out[k];
      for (int i = 0; i < 3; i++) out[k].by[i] = was.by[0] * back.a[i][0] + was.by[1] * back.a[i][1] + was.by[2] * back.a[i][2];
    }
  }
  // Насколько грань перегружена: 1 – на пределе. Не в точке – там упор рисует напряжение, которого в веществе нет, – а в среднем по полосе у самого нагруженного края.
  // Шире полосы, чем нужно трещине, чтобы пойти, смотреть незачем; грань уже неё судим целиком (theory of critical distances, line method: Neuber; Taylor, 2007).
  D strained(const Seam& s, const Fall* falls) const {
    if (!s.whole || loosed(s)) return 0;
    const Side w = sideOf(s); if (w.grasp.tears <= 0) return 2;
    const V gap = apart(s, s.at_a, s.at_b), f = w.pulls + gap * w.stay.at(len(gap));
    auto load = [&](V f) { const D t = dot(f, w.n); return w.grasp.load(t, len(f - w.n * t)); };
    const D middle = load(f), strip = critical(of(s), along, s.normal, w.bridge);
    if (2 * s.wide <= strip) return middle;
    const Fall &a = falls[s.a], &b = falls[s.b]; V steep;
    { const V q[3] = {a.by[0] * s.normal + b.by[0] * s.normal, a.by[1] * s.normal + b.by[1] * s.normal, a.by[2] * s.normal + b.by[2] * s.normal}; steep = V{dot(q[0], w.n), dot(q[1], w.n), dot(q[2], w.n)}; }
    steep = steep - s.normal * dot(steep, s.normal); const D g = len(steep); if (g <= 0) return middle; steep = steep * (1 / g);
    D up = 0, down = 0;  // докуда грань тянется вдоль уклона и против
    const Polyhedron& p = shape[s.a];
    for (int q = 0; q < p.faces; q++) if (p.face[q].neighbour == s.b) for (int c = 0; c < p.face[q].count; c++) { const D far = dot(wide(p.vertex[p.loop[p.face[q].first + c]]) - s.at_a, steep); up = most(up, far); down = least(down, far); }
    if (up - down <= strip) return middle;
    // Полоса выведена для трещины, которая раскрывается; сжатый край не раскроется, его судим вместе со всей гранью.
    auto edge = [&](D far) { const V r = steep * far, there = f + (a.at(s.normal, r) + b.at(s.normal, r)) * D(0.5); return dot(there, w.n) > 0 ? load(there) : 0; };
    return most(middle, most(edge(up - strip / 2), edge(down + strip / 2)));
  }
  // Надорвать грань в нынешнем равновесии.
  void tear(Seam& s) {
    const Matter& m = of(s);
    Block &a = block[s.a], &b = block[s.b]; const Side w = sideOf(s); const M3 turn = a.f();
    s.whole = false; eased = true;
    for (int k = s.first; k < s.first + s.count; k++) {
      Joint& j = joint[k]; j.gap = apart(s, j.at_a, j.at_b); j.price = m.price + w.bridge.price; j.tears = m.tears + w.bridge.tears; Ledger one_; j.hold(m, w.pulls, w.n, w.stay, w.grasp, turn, one_, true); opened++;
      a.stretch(a.settled, inverse(a.f()) * j.gap, s.normal, j.area); b.stretch(b.settled, inverse(b.f()) * j.gap, s.normal, j.area);
    }
  }
  // Раскрытые грани запоминают, что с ними стало. Возвращает, у скольких изменилось заметно.
  int learn() {
    int changed = 0; D cracks = 0;
    for (int k = 0; k < seams; k++) if (Seam& s = seam[k]; !s.whole && !loosed(s)) { const Side w = sideOf(s); const M3 turn = block[s.a].f(); for (int i = s.first; i < s.first + s.count; i++) { Joint& j = joint[i]; if (j.whole()) continue; j.gap = apart(s, j.at_a, j.at_b); changed += j.learn(of(s), w.n, s.firm, s.wide, turn, cracks); } if (parted(s)) block[s.a].in.tip = block[s.b].in.tip = true; }
    book.cracks += cracks; return changed;
  }
 private:
  void part(Seam& s) {
    const Matter& m = of(s);
    Block &a = block[s.a], &b = block[s.b];
    { D far = 0, area = 0; for (int k = s.first; k < s.first + s.count; k++) if (joint[k].whole()) far = most(far, len(joint[k].gap)), area += joint[k].area; ease(s, far, area); }
    const Side w = sideOf(s);
    const M3 turn = a.f(); const bool cut = uncut(of(s.a), a.in) <= 0 || uncut(of(s.b), b.in) <= 0;
    for (int k = s.first; k < s.first + s.count; k++) {
      Joint& j = joint[k];
      if (cut) j.sever(m, w.n, s.firm, turn, book);
      const bool was = j.whole(); if (was) j.price = m.price + w.bridge.price, j.tears = m.tears + w.bridge.tears;
      const V f = (was ? j.hold(m, w.pulls, w.n, w.stay, w.grasp, turn, book) : j.open(m, w.n, s.firm, s.wide, turn, book)) * j.area;
      a.push(j.at_a, f); b.push(j.at_b, f * -1);
      if (!was) law::add(a.pull, f, j.shift, -1), law::add(a.pull, j.presses, flip(a.back) * j.off, j.area);
      if (was && !j.whole()) {
        opened++; eased = true;
        a.stretch(a.settled, inverse(a.f()) * j.gap, s.normal, j.area); b.stretch(b.settled, inverse(b.f()) * j.gap, s.normal, j.area);
      }
    }    
    if (!a.in.tip || !b.in.tip) if (parted(s)) a.in.tip = b.in.tip = true;  // трещина дошла до них
  }
  V tug(const Bond& b) const { const Skin& s = skin[b.skin]; return (b.to->moved - (block[s.block].shift(s.at) - b.from)) * s.firm; }
  void cling(const Bond& b) {
    const Skin& s = skin[b.skin]; const V f = tug(b);
    block[s.block].push(s.at, f); book.springs += dot(f, f) / (2 * s.firm); around[b.obstacle]->take(f * -dt); leaning = true;
    block[s.block].leant |= 1 << b.obstacle;
    if (touches < room.touches) touch[touches++] = {b.skin, b.obstacle, f, {0, 1, 0}, {}, 1, s.firm};
  }
  static inline bool close[maxBlocks][Skin::most_]; static inline D swell[maxBlocks];  // нужны только внутри lean
  bool press(Skin& s, int o) {
    if (block[s.block].gone) return false;
    s.soiled = true;
    Block& b = block[s.block];
    Near near = around[o]->feel(b.place(s.at));
    if (s.sunk[o] != 0) { const D in = most(near.deep, 0); s.sunk[o] = s.sunk[o] < 0 ? in : least(s.sunk[o], in); near.deep -= s.sunk[o]; }
    if (near.deep <= 0) { s.bent[o] = {}; return false; }
    leaning = true;
    V along; D holds;
    const D firm = s.firm / (1 + s.firm / (around[o]->firm() * s.area));  // две пружины подряд
    const V f = law::press(least(of(s.block).rubs, around[o]->rubs()), near, s.bent[o], b.speed(s.at) - around[o]->speed() * haste, firm, dt, book, along, holds);
    b.push(s.at, f);
    b.leant |= 1 << o;
    if (touches < room.touches) touch[touches++] = {int(&s - skin), o, f, near.normal, along, holds, firm * least(1, near.deep / rough)};
    around[o]->take(f * -dt);
    return around[o]->drives();
  }
  void add(Polyhedron cell, stiff::real lift, int stone) {
    Block& b = block[blocks++];
    b = Block{}; b.stone = stone; const Matter& m = of(blocks - 1);
    b.firm = worked(m, 0);
    stiff::Moments all; all.add(cell);
    const Vec3 c = all.centre();
    cell.move(c * -1);
    shape[blocks - 1] = cell; b.volume = all.volume; sized(b, m); b.mass = b.volume * m.density;
    b.rest = wide(c) + V{0, lift, 0};
    for (int v = 0; v < cell.vertices; v++) b.reach = most(b.reach, len(wide(cell.vertex[v])));
    stiff::Moments own; own.add(cell);
    // Моменты инерции → моменты второго порядка: ∫xx = (Iyy + Izz – Ixx) / 2, ∫xy = –Ixy.
    M3 i, s;
    for (int a = 0; a < 3; a++) { const Vec3 r = own.inertia() * Vec3{a == 0 ? 1.f : 0, a == 1 ? 1.f : 0, a == 2 ? 1.f : 0}; i.a[0][a] = r.x; i.a[1][a] = r.y; i.a[2][a] = r.z; }
    const D half = (i.a[0][0] + i.a[1][1] + i.a[2][2]) / 2;
    for (int a = 0; a < 3; a++) for (int c_ = 0; c_ < 3; c_++) s.a[a][c_] = ((a == c_ ? half : 0) - i.a[a][c_]) * m.density;
    b.lazy = inverse(s);
  }
  Skin cover(int k, V at, D area, D face, V normal) const { return Skin{k, at, area, firmOf(k, face, normal) * area}; }
  void bare(int k, const stiff::Face& a) {
    if (patches >= room.patches) return;
    Patch& p = patch[patches++];
    p = Patch{k, {}, 0, skins, 0, wide(a.normal)}; const D face = sizeOf(shape[k], a);
    sow(shape[k], a, wideOf(block[k]) * dense, [&](V at, D part) { if (skins < room.skins) skin[skins++] = cover(k, at, part, face, wide(a.normal)), p.at += at, p.count++; });
    p.at = p.at * (1 / most(p.count, 1));
    for (int s = p.first; s < skins; s++) p.wide = most(p.wide, len(skin[s].at - p.at));
  }
  // Случай этого места: один на всю зону, где трещина ещё не набрала работу. Зона мельче грани – свой у каждой грани.
  static D luck(D zone_, V x, unsigned dice) {
    const D z = most(zone_, D(1e-4));
    const int at[3] = {int(__builtin_floorf(x.x / z)), int(__builtin_floorf(x.y / z)), int(__builtin_floorf(x.z / z))};
    for (int i : at) { dice ^= unsigned(i) * 0x9e3779b9u; for (int r = 0; r < 3; r++) dice ^= dice << 13, dice ^= dice >> 17, dice ^= dice << 5; dice *= 0x85ebca6bu; dice ^= dice >> 13; }
    return (D(dice & 0xffffff) + D(0.5)) / 16777216;
  }
  void bind(int k, const stiff::Face& a, unsigned dice) {
    const int o = a.neighbour;
    const D area = sizeOf(shape[k], a), reach = most(len(block[o].rest - block[k].rest), 1e-4);
    if (area < 1e-9 || seams >= room.seams) return;
    const Matter& m = of(Seam{k, o});
    const D strength = strengthOf(m, area * reach, luck(zone(m), (block[k].rest + block[o].rest) * D(0.5), dice));
    const V over = block[k].rest - block[o].rest;
    Seam& s = seam[seams++];
    s = Seam{k, o, {}, {}, wide(a.normal), 0, (stiffness(k, area, wide(a.normal)) + stiffness(o, area, wide(a.normal))) / 4, strength, joints};
    sow(shape[k], a, 1, [&](V p, D part) {
      if (joints >= room.joints || skins + 2 > room.skins) return;
      skin[skins++] = cover(k, p, part, area, wide(a.normal)); skin[skins++] = cover(o, p + over, part, area, wide(a.normal));
      joint[joints] = Joint{}; joint[joints].price = m.price; joint[joints].tears = m.tears; joint[joints].at_a = p; joint[joints].at_b = p + over; joint[joints++].area = part;
      s.count++; s.area += part; s.at_a += p * part;
    });
    s.at_a = s.at_a * (1 / s.area); s.at_b = s.at_a + over;
    for (int j = s.first; j < s.first + s.count; j++) {
      const V r = joint[j].at_a - s.at_a; const D q[3] = {r.x, r.y, r.z};
      s.wide = most(s.wide, len(r));
      for (int u = 0; u < 3; u++) for (int w = 0; w < 3; w++) s.spread.a[u][w] += q[u] * q[w] * joint[j].area / s.area;
    }
  }
  // Шаг по времени – из самой быстрой дрожи тела: степенной метод, как в явных расчётах (Presto). Все упоры считаем прижатыми: жёстче тело не станет.
  // Целое тело и растрескавшееся, где все берега прижаты, дрожат по-разному: берём то, что быстрее.
  void pace() { dt = calmest = least(pace(true), pace(false)); }
  D pace(bool bound) {
    constexpr D tiny = 1e-5, safe = 0.8;  // отход от покоя, доля; запас: сжатое вещество жёстче. Точность
    constexpr int rounds = 30;
    unsigned dice = 1;
    auto chance = [&] { dice ^= dice << 13; dice ^= dice >> 17; dice ^= dice << 5; return D(dice & 0xffff) / 65536 - D(0.5); };
    for (int k = 0; k < blocks; k++) { block[k].v = V{chance(), chance(), chance()}; for (int i = 0; i < 3; i++) for (int j = 0; j < 3; j++) block[k].df.a[i][j] = chance() / block[k].reach; }
    D fast = 0;
    for (int r = 0; r < rounds; r++) {
      D size = 0;
      for (int k = 0; k < blocks; k++) size += 2 * block[k].moving();
      const D scale = tiny * wideOf(block[0]) * root(blocks * block[0].mass) / root(size);
      for (int k = 0; k < blocks; k++) { Block& b = block[k]; b.moved = b.v * scale; b.bent = b.df * scale; }
      if (bound) strain(); else for (int k = 0; k < blocks; k++) block[k].whole = block[k].f();
      for (int k = 0; k < blocks; k++) block[k].resist(of(k), along, PLENTY);
      for (int k = 0; k < seams; k++) {
        const Seam& s = seam[k]; Block &a = block[s.a], &b = block[s.b];
        const V pulls = (a.load * s.normal + b.load * s.normal) * (s.area / 2);
        if (bound) a.push(s.at_a, pulls), b.push(s.at_b, pulls * -1);
        for (int j = s.first; j < s.first + s.count; j++) { const V f = apart(s, joint[j].at_a, joint[j].at_b) * (s.firm * joint[j].area); a.push(joint[j].at_a, f); b.push(joint[j].at_b, f * -1); }
      }
      for (int k = 0; k < outer; k++) { Block& b = block[skin[k].block]; b.push(skin[k].at, b.shift(skin[k].at) * (-facing * skin[k].firm)); }
      for (int k = 0; k < blocks; k++) { Block& b = block[k]; b.v = {}; b.df = {}; b.move(1); }
      D now = 0;
      for (int k = 0; k < blocks; k++) now += 2 * block[k].moving();
      fast = root(now / size) / scale;
    }
    for (int k = 0; k < blocks; k++) { Block& b = block[k]; b.moved = b.v = {}; b.bent = b.df = {}; b.in = {}; sized(b, of(k)); b.firm = worked(of(k), 0); }
    book = {};
    return safe * 2 / root(fast);
  }
};
// Место под тело: сколько чего поместится. Поведение от него не зависит.
template <int blocks_, int seams_, int joints_, int skins_, int patches_, int touches_> class Room : public Body {
 public:
  static constexpr int blocks_most = blocks_;
  Room() { block = b; shape = p; seam = s; joint = j; skin = k; patch = q; touch = t; room = {blocks_, seams_, joints_, skins_, patches_, touches_}; }

 private:
  Block b[blocks_]; Polyhedron p[blocks_]; Seam s[seams_]; Joint j[joints_]; Skin k[skins_]; Patch q[patches_]; Touch t[touches_];
};
using Large = Room<Body::maxBlocks, Body::maxSeams, Body::maxJoints, Body::maxSkins, Body::maxPatches, Body::maxTouches>;
using Small = Room<128, 640, 3600, 8000, 700, 1200>;  // брусок или столб и его куски
}
