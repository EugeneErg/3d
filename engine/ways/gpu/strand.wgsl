// Сплошная струя: цепочка кусочков, которые плывут вместе с жидкостью (Эггерс и Дюпон, 1994; García и Castellanos, 1994; Футиками и др., 1998). Каждый тянет вниз своим весом и тем, что висит под ним,
// а держат его тройная вязкость (Трутон) и натяжение. Отсюда само выходит всё: капля копится под носиком, срывается, за ней тянется нить; кран закрыли – нить худеет и рвётся. Модель и сверка: docs/models/drip.py.
// Уравнения решаются неявно и все сразу: за шаг толчок проходит всю цепочку. Способ – циклическая редукция (Hockney, 1965) по ссылкам: каждый круг они вдвое длиннее, и порядок частиц в списке не важен.
@group(0) @binding(2) var<storage, read_write> motion: array<vec4f>;
@group(0) @binding(4) var<storage, read_write> rows: array<vec4f>; // полки по числу мест в списке
@group(0) @binding(6) var<storage, read_write> mixes: array<Mix>;
override task = 0;
const FREE = 1e9; const PI = 3.14159265;
const EQUATION = 0u; // и следующая: уравнение – множители при верхней, своей и нижней скорости, правая часть
const REACHES = 2u;  // и следующая: до кого дотянулось уравнение, вверх и вниз
const LINK = 4u; // место, объём, 3μ·объём, натяжение
const LOAD_ = 5u; // масса, тяжесть, жёсткость связи вверх, сила натяжения в ней
const FORM = 6u; // во сколько раз ýже у круглого конца, рвётся ли, шире чего ей не быть
const NEAR = 7u; // места соседей сверху и снизу, считая с единицы; висит ли на носике; упавшая нижняя – её номер, считая с единицы
const AXIS = 8u; // точка оси рядом с частицей
const DRIFT = 9u; // скорость поперёк
fn shelf(n: u32, k: u32) -> u32 { return n * ROOM + k; }
fn who(k: u32) -> u32 { return atomicLoad(&list[1 + k]); }
fn spent(b: Bead) -> f32 { return clamp(b.age + world.dt, 0f, world.dt); } // сколько из этого шага она снаружи: вышла посреди шага – едет только остаток
fn link(k: u32) -> vec4f { return rows[shelf(LINK, k)]; }
fn near(k: u32) -> vec4f { return rows[shelf(NEAR, k)]; }
fn hung(k: u32) -> bool { return near(k).z > 0; }
fn held(k: u32) -> bool { return near(k).x > 0 || hung(k); } // держится ли за то, что над ней
fn above(k: u32) -> u32 { return u32(near(k).x) - 1; }
fn below(k: u32) -> u32 { return u32(near(k).y) - 1; }
fn linked(k: u32) -> bool { return near(k).y > 0; }
fn fell(k: u32) -> bool { return near(k).w > 0; } // нижний сосед уже лежит: конец не свободен, он в луже
// Над самой верхней – носик: пока кран течёт, там следующая частица; закрыли или это кромка – край, и он держит.
fn open(k: u32) -> bool { let b = beads[who(k)]; return b.speed > 0 && b.age < mixes[who(k)].jet + world.dt; }
fn over(k: u32) -> f32 { if (!hung(k)) { return link(above(k)).x; } let b = beads[who(k)]; return select(0f, -max(mixes[who(k)].jet - b.age, 0f) * b.speed, open(k)); }
fn round_(volume: f32, long: f32) -> f32 { return sqrt(volume / (PI * max(long, 1e-7))); }
fn ball(volume: f32) -> f32 { return pow(0.75 * volume / PI, 1f / 3); }
// Длина куска над частицей. У носика кусок не шире его.
fn span(k: u32) -> f32 { let mouth = beads[who(k)].mouth.w; return max(link(k).x - over(k), select(1e-7, link(k).y / (PI * mouth * mouth), hung(k))); }
fn threadAt(p: u32) -> Thread { return threadOf(motion[p * 3u], motion[p * 3u + 1u], motion[p * 3u + 2u]); }
fn axisOf(p: u32) -> vec3f { return place[p].xyz - threadAt(p).off; }
// Полутолщина у самой частицы: по куску над ней и куску под ней.
fn wide(k: u32) -> f32 {
  var v = 0f; var l = 0f; let f = rows[shelf(FORM, k)]; var most = f.z; if (held(k)) { v += link(k).y; l += span(k); } if (linked(k)) { let j = below(k); v += link(j).y; l += span(j); most = min(most, rows[shelf(FORM, j)].z); }
  return f.x * min(most, select(round_(v, l), ball(link(k).y), v <= 0));
}
// Держит ли частицу p верхняя q. Носик увели в сторону дальше, чем нить шириной и длиной, – это уже другая нить.
fn holds(p: u32, q: u32) -> bool {
  let b = beads[p]; if (b.torn != 0 || b.up != i32(q) + 1 || beads[q].down != i32(p) + 1 || !flies(p) || !flies(q)) { return false; }
  let d = axisOf(p) - axisOf(q); let l = b.s - beads[q].s; return dot(d, d) - l * l <= pow(l + 2 * b.mouth.w, 2f);
}
// Кто в струях. Порядок случаен, но ответ от него не зависит: соседей ищут по ссылкам.
// Последняя под носиком уже в луже, а нить над ней жива, пока её не порвёт натяжение или пока сверху не придёт следующая: тогда нить продолжит та.
fn rests(p: u32) -> bool { return threadAt(p).down < 0; }
fn enlist(p: u32) {
  if (p >= world.count || !flies(p)) { return; } if (rests(p) && (beads[p].up != HUNG || beads[p].torn != 0)) { mixes[p].jet = 0; for (var c = 0u; c < 3u; c++) { motion[p * 3u + c] = vec4f(motion[p * 3u + c].x, 0, 0, 0); } return; }
  let k = atomicAdd(&list[0], 1u); if (k >= ROOM) { mixes[p].jet = 0; return; } beads[p].slot = k; atomicStore(&list[1 + k], p);
}
// Сколько весит, как густа, кто соседи.
fn weigh_(k: u32) {
  let p = who(k); let b = beads[p]; var m = mixes[p]; let t = denseWarmth(&m); let volume = world.size * world.size * world.size / world.rest * m.part;
  rows[shelf(LINK, k)] = vec4f(b.s, volume, 3 * blend(&m, t).viscosity * volume, tensionOf(&m)); rows[shelf(LOAD_, k)] = vec4f(massOf(&m), length(pull(place[p].xyz)), 0, 0); rows[shelf(AXIS, k)] = vec4f(axisOf(p), 0); rows[shelf(DRIFT, k)] = b.side;
  var n = vec4f(0); if (b.up > 0 && holds(p, u32(b.up) - 1)) { n.x = f32(beads[u32(b.up) - 1].slot) + 1; } if (b.up == HUNG && b.torn == 0) { n.z = 1; }
  if (b.down > 0) { let q = u32(b.down) - 1; if (holds(q, p)) { n.y = f32(beads[q].slot) + 1; } else if (!flies(q)) { n.w = f32(b.down); } } rows[shelf(NEAR, k)] = n;
}
fn together(k: u32) -> bool { let l = span(k); return l < PI * round_(link(k).y, l); } // короче ли кусок над k полуокружности
// Сколько нити в обе стороны от куска k на полуокружность: объём, где начинается и кончается, свободны ли концы, дотянулись ли до носика.
struct Reach { volume: f32, lo: f32, hi: f32, half: f32, above: bool, under: bool, hung: bool }
fn reachOf(k: u32) -> Reach {
  let low = link(k).x; var r = Reach(link(k).y, low - span(k), low, 0, false, false, false); let mid = 0.5 * (r.lo + r.hi); var up = k; var down = k;
  loop {
    r.half = PI * min(round_(r.volume, r.hi - r.lo), ball(r.volume)); let was = r.volume;
    if (linked(down) && link(below(down)).x < mid + r.half) { down = below(down); r.hi = max(r.hi, link(down).x); r.volume += link(down).y; }
    if (near(up).x > 0) { let next = above(up); if (held(next) && link(next).x - span(next) > mid - r.half) { up = next; r.lo = min(r.lo, link(up).x - span(up)); r.volume += link(up).y; } }
    if (r.volume == was) { break; }
  }
  r.under = !linked(down) && !fell(down); r.hung = hung(up); r.above = near(up).x > 0 && !held(above(up)); return r;
}
// Чем кусок над k держит – вязкостью и натяжением – и какой формы конец.
fn tighten(k: u32) {
  rows[shelf(FORM, k)] = vec4f(1, 0, FREE, 0); if (!held(k) || spent(beads[who(k)]) <= 0) { return; }
  // Натяжение – по радиусу, среднему на длине окружности: волны короче неё на струе не растут (Плато и Рэлей), а по одному куску они росли бы.
  let a = link(k); let l = span(k); let mid = a.x - 0.5 * l; let r = reachOf(k);
  // Свободный конец стягивается тоже весь разом: на последней полуокружности сила растёт от нуля. Шире шара из того, что там есть, нить не станет, а у носика – шире его самого.
  var pulls = 1f; if (r.under) { pulls = clamp((r.hi - mid) / r.half, 0f, 1f); } if (r.above) { pulls *= clamp((mid - r.lo) / r.half, 0f, 1f); } let most = select(ball(r.volume), beads[who(k)].mouth.w, r.hung);
  let least = max(l, a.y / (PI * most * most)); rows[shelf(LOAD_, k)].z = a.z / (least * least); // и короче, чем при такой ширине, куску не быть: иначе сошедшиеся вплотную сцеплялись бы бесконечно жёстко
  rows[shelf(LOAD_, k)].w = pulls * a.w * PI * min(round_(r.volume, r.hi - r.lo), most);
  // Свободный конец круглый. Полушар занимает столько же, сколько цилиндр в две трети радиуса, на столько его и поднимаем.
  let u = select(0f, clamp((a.x - r.hi) / round_(a.y, l) + 2f / 3, 0f, 1f), r.under); rows[shelf(FORM, k)] = vec4f(sqrt(1 - u * u), 0, most, 0);
}
// Уравнение движения частицы.
fn equate(k: u32) {
  let b = beads[who(k)]; let f = rows[shelf(LOAD_, k)]; let own = spent(b); rows[shelf(REACHES, k)] = vec4f(near(k).xy, 0, 0); if (own <= 0 || rests(who(k))) { rows[shelf(EQUATION, k)] = vec4f(0, 1, 0, select(b.v, 0f, own > 0)); return; }
  var under = vec2f(0); if (linked(k)) { under = rows[shelf(LOAD_, below(k))].zw; } else if (fell(k)) { under.y = f.w; } // лужа держит конец нити так же, как держала бы нить
  var to = vec4f(-f.z, f.x / own + f.z + under.x, -under.x, f.x * (b.v / own + f.y) - f.w + under.y); if (near(k).x <= 0) { if (hung(k)) { to.w += f.z * select(0f, b.speed, open(k)); } to.x = 0; } rows[shelf(EQUATION, k)] = to;
}
// Круг редукции: из уравнения k убираем соседей – остаются те, что вдвое дальше. odd – с какой полки на какую.
fn reduce(k: u32, odd: u32) {
  let r = rows[shelf(EQUATION + odd, k)]; let n = rows[shelf(REACHES + odd, k)]; var to = vec4f(0, r.y, 0, r.w); var next = vec4f(0);
  if (n.x > 0) { let j = u32(n.x) - 1; let a = rows[shelf(EQUATION + odd, j)]; let q = -r.x / a.y; to.x = q * a.x; to.y += q * a.z; to.w += q * a.w; next.x = rows[shelf(REACHES + odd, j)].x; }
  if (n.y > 0) { let j = u32(n.y) - 1; let a = rows[shelf(EQUATION + odd, j)]; let q = -r.z / a.y; to.z = q * a.z; to.y += q * a.x; to.w += q * a.w; next.y = rows[shelf(REACHES + odd, j)].y; }
  rows[shelf(EQUATION + 1 - odd, k)] = to; rows[shelf(REACHES + 1 - odd, k)] = next;
}
// Новая скорость и место вдоль нити.
fn advance(k: u32) {
  let p = who(k); var b = beads[p]; let own = spent(b); if (own > 0) { let r = rows[shelf(EQUATION, k)]; b.v = r.w / r.y; b.s = select(b.s, 0f, b.age < 0) + b.v * own; } else { b.s += b.v * world.dt; }
  b.age += world.dt; if (rests(p)) { b.side = vec4f(0, 0, 0, b.side.w + world.dt); }
  // Поперёк нить на длине окружности едет как целое: соседи короче неё ровняют скорости. Веса у пары одинаковы, и движение не теряется.
  else { let own = rows[shelf(DRIFT, k)].xyz; if (near(k).x > 0 && together(k)) { b.side += vec4f((rows[shelf(DRIFT, above(k))].xyz - own) / 3, 0); } if (linked(k) && together(below(k))) { b.side += vec4f((rows[shelf(DRIFT, below(k))].xyz - own) / 3, 0); } }
  if (b.up != 0 && !held(k)) { b.torn = 1; } beads[p] = b; rows[shelf(LINK, k)].x = b.s;
}
// Сказать частице, куда ехать, а картинке – какова здесь нить.
fn tell(k: u32) {
  let p = who(k); let b = beads[p]; if (b.age < 0) { return; } let was = threadAt(p); let g = pull(place[p].xyz); let down = g / max(length(g), 1e-6); var t = was;
  t.wide = wide(k); t.off = was.off * t.wide / max(was.wide, 1e-9); t.off *= min(1f, t.wide / max(length(t.off), 1e-9)); // частица всегда внутри нити
  t.v = down * select(b.v, b.s / world.dt, b.speed > 0 && b.age < world.dt) + b.side.xyz + (t.off - was.off) / world.dt; t.up = select(0f, max(b.s, 0.0001), hung(k)); t.down = 0; t.next = 1; t.way = down;
  if (linked(k)) {
    let j = below(k); let d = rows[shelf(AXIS, j)].xyz - rows[shelf(AXIS, k)].xyz; let way = d - dot(d, down) * down + max(link(j).x - b.s, 1e-6) * down; t.down = length(way); t.way = way / t.down; t.next = max(wide(j) / t.wide, 0.001);
  } else if (fell(k)) { t.down = max(dot(place[u32(near(k).w) - 1].xyz - place[p].xyz, down), 0.0001); t.next = clamp(round_(link(k).y, t.down) / t.wide, 0.001, 1f); } // до лужи – столько же воды, на сколько бы ни растянулась
  if (was.down < 0) { t.down = RESTS; t.v = vec3f(0); t.wide = max(round_(link(k).y, span(k)) * (1 - b.side.w / lives(k)), 1e-6); t.off = was.off; }
  for (var c = 0u; c < 3u; c++) { motion[p * 3u + c] = threadRow(t, c); }
}
// Осталось жить меньше шага – рвётся. Густую рвёт натяжение против вязкости, жидкую – против массы (Eggers и Villermaux, 2008).
fn lives(k: u32) -> f32 { let a = link(k); let r = round_(a.y, span(k)); return max(a.z / (3 * a.y) * r / (0.0709 * a.w), sqrt(rows[shelf(LOAD_, k)].x / a.y / a.w * pow(r / 0.7, 3f))); }
fn judge(k: u32) { let p = who(k); if (held(k) && beads[p].age >= 0 && lives(k) < world.dt + beads[p].side.w) { beads[p].torn = 1; } }
@compute @workgroup_size(64) fn main(@builtin(global_invocation_id) id: vec3u) {
  let k = id.x; if (task == 0) { if (k == 0) { atomicStore(&list[0], 0u); } return; } if (task == 1) { enlist(k); return; } if (k >= min(atomicLoad(&list[0]), ROOM)) { return; }
  switch (task) { case 2: { weigh_(k); } case 3: { tighten(k); } case 4: { equate(k); } case 5: { reduce(k, 0); } case 6: { reduce(k, 1); } case 7: { advance(k); } case 8: { tell(k); } default: { judge(k); } }
}
