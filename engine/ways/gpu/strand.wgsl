// Сплошная струя: цепочка кусочков, которые плывут вместе с жидкостью (Эггерс и Дюпон, 1994; García и Castellanos, 1994; Футиками и др., 1998). Каждый тянет вниз своим весом и тем, что висит под ним,
// а держат его тройная вязкость (Трутон) и натяжение. Отсюда само выходит всё: капля копится под краном, срывается, за ней тянется нить; кран закрыли – нить худеет и рвётся. Модель и сверка: docs/models/drip.py.
// Уравнения всей цепочки решаются разом, неявно: за шаг толчок проходит её всю. Способ – циклическая редукция (Hockney, 1965), пачка одна.
struct Bead { who: u32, s: f32, v: f32, age: f32 } // частица и порвана ли нить над ней; сколько ниже крана, м; скорость вниз, м/с; сколько секунд назад вышла, меньше нуля – ещё в кране
struct Line { first: u32, last: u32, speed: f32, blank: f32, beads: array<Bead> } // по кругу, от старых к новым; speed – с какой скоростью течёт кран
@group(0) @binding(2) var<storage, read_write> motion: array<vec4f>;
@group(0) @binding(3) var<storage, read_write> line: Line;
@group(0) @binding(4) var<storage, read_write> rows: array<vec4f>; // пять полок по числу мест в цепочке, см. ниже
@group(0) @binding(6) var<storage, read_write> mixes: array<Mix>;
const CUT = 0x80000000u; const CREW = 256u; const PI = 3.14159265;
const LINK = 2u; // место, объём (ноль – упала), 3μ·объём, натяжение
const LOAD_ = 3u; // масса, тяжесть, жёсткость связи вверх, сила натяжения в ней
const FORM = 4u; // во сколько раз ýже у круглого конца, рвётся ли, шире чего ей не быть
var<workgroup> many_: u32; var<workgroup> last_: u32; var<workgroup> deep: atomic<u32>;
var<private> many: u32; var<private> last: u32; var<private> room_: u32; // сколько сейчас в цепочке; за последней; сколько в ней мест
fn slot(k: u32) -> u32 { return (last - 1 - k) % room_; } // k – счёт от крана вниз
fn shelf(n: u32, k: u32) -> u32 { return n * room_ + k; }
fn spent(b: Bead) -> f32 { return clamp(b.age + world.dt, 0f, world.dt); } // сколько из этого шага она снаружи: вышла посреди шага – едет только остаток
fn link(k: u32) -> vec4f { return rows[shelf(LINK, k)]; }
fn cut(k: u32) -> bool { return (line.beads[slot(k)].who & CUT) != 0; }
fn held(k: u32) -> bool { if (k >= many || link(k).y <= 0 || cut(k)) { return false; } return k == 0 || link(k - 1).y > 0; } // держится ли за то, что над ней
fn fell(k: u32) -> bool { return k < many && link(k).y <= 0 && !cut(k); } // нижний сосед уже лежит: конец не свободен, он в луже
// Над самой верхней – кран: пока течёт, там следующая частица, закрыли – край носика, и он держит.
fn open() -> bool { let b = line.beads[slot(0)]; return b.age < mixes[b.who & ~CUT].jet + world.dt; }
fn over(k: u32) -> f32 { if (k > 0) { return link(k - 1).x; } let b = line.beads[slot(0)]; return select(0f, -max(mixes[b.who & ~CUT].jet - b.age, 0f) * line.speed, open()); }
fn round_(volume: f32, long: f32) -> f32 { return sqrt(volume / (PI * max(long, 1e-7))); }
fn ball(volume: f32) -> f32 { return pow(0.75 * volume / PI, 1f / 3); }
// Полутолщина у самой частицы: по куску над ней и куску под ней.
fn wide(k: u32) -> f32 {
  var v = 0f; var l = 0f; if (held(k)) { v += link(k).y; l += link(k).x - over(k); } if (held(k + 1)) { v += link(k + 1).y; l += link(k + 1).x - link(k).x; }
  let f = rows[shelf(FORM, k)]; var most = f.z; if (held(k + 1)) { most = min(most, rows[shelf(FORM, k + 1)].z); } return f.x * min(most, select(round_(v, l), ball(link(k).y), v <= 0));
}
@compute @workgroup_size(CREW) fn main(@builtin(local_invocation_index) me: u32) {
  room_ = arrayLength(&line.beads); if (me == 0) { last_ = line.last; many_ = min(line.last - line.first, room_); } workgroupBarrier(); let all_ = workgroupUniformLoad(&many_); many = all_; last = workgroupUniformLoad(&last_); if (all_ == 0) { return; }
  for (var k = me; k < many; k += CREW) {
    let b = line.beads[slot(k)]; let p = b.who & ~CUT; if (k + CREW >= room_) { mixes[p].jet = 0; } // места в цепочке вышли: самые старые летят сами
    var m = mixes[p]; var to = vec4f(b.s, 0, 0, 0); var load = vec4f(0);
    if (m.jet > 0 && !left_(place[p])) {
      let t = denseWarmth(&m); let all = blend(&m, t); let volume = world.size * world.size * world.size / world.rest * m.part; to = vec4f(b.s, volume, 3 * all.viscosity * volume, tensionOf(&m)); load = vec4f(massOf(&m), length(pull(place[p].xyz)), 0, 0);
      // Кран увели в сторону дальше, чем нить шириной и длиной: это уже другая нить.
      if (k > 0) { let above = line.beads[slot(k - 1)]; let q = above.who & ~CUT; let d = place[p].xyz - motion[p * 3u].yzw - place[q].xyz + motion[q * 3u].yzw; let l = b.s - above.s; if (dot(d, d) - l * l > pow(l + 2 * round_(volume, l), 2f)) { line.beads[slot(k)].who |= CUT; } }
    }
    rows[shelf(LINK, k)] = to; rows[shelf(LOAD_, k)] = load;
  }
  storageBarrier();
  for (var k = me; k < many; k += CREW) {
    var narrow = 1f; var most = 1e9; let a = link(k);
    if (held(k) && spent(line.beads[slot(k)]) > 0) {
      // Натяжение – по радиусу, среднему на длине окружности: волны короче неё на струе не растут (Плато и Рэлей), а по одному куску они росли бы.
      var lo = over(k); var hi = a.x; let l = max(hi - lo, 1e-7); let r = round_(a.y, l); let mid = 0.5 * (lo + hi); var v = a.y; var up = k; var down = k + 1; var half = 0f;
      loop {
        half = PI * min(round_(v, hi - lo), ball(v)); let was = v;
        if (held(down) && link(down).x < mid + half) { hi = max(hi, link(down).x); v += link(down).y; down++; }
        if (up > 0 && held(up - 1) && over(up - 1) > mid - half) { up--; lo = min(lo, over(up)); v += link(up).y; }
        if (v == was) { break; }
      }
      // Свободный конец стягивается тоже весь разом: на последней полуокружности сила растёт от нуля. И шире шара из того, что там есть, ему не стать.
      let under = !held(down) && !fell(down); let above = up > 0 && !held(up - 1); var pulls = 1f; if (under) { pulls = clamp((hi - mid) / half, 0f, 1f); } if (above) { pulls *= clamp((mid - lo) / half, 0f, 1f); } if (above || up > 0) { most = ball(v); } // у самого крана её держит носик
      rows[shelf(LOAD_, k)].z = a.z / (l * l); rows[shelf(LOAD_, k)].w = pulls * a.w * PI * min(round_(v, hi - lo), most);
      // Свободный конец круглый. Полушар занимает столько же, сколько цилиндр в две трети радиуса, на столько его и поднимаем.
      if (under) { let u = clamp((a.x - hi) / r + 2f / 3, 0f, 1f); narrow = sqrt(1 - u * u); }
    }
    rows[shelf(FORM, k)] = vec4f(narrow, 0, most, 0);
  }
  storageBarrier();
  for (var k = me; k < many; k += CREW) {
    let b = line.beads[slot(k)]; let f = rows[shelf(LOAD_, k)]; let own = spent(b); if (link(k).y <= 0 || own <= 0) { rows[k] = vec4f(0, 1, 0, b.v); continue; }
    var under = vec2f(0); if (held(k + 1)) { under = rows[shelf(LOAD_, k + 1)].zw; } else if (fell(k + 1)) { under.y = f.w; } // лужа держит конец нити так же, как держала бы нить
    var to = vec4f(-f.z, f.x / own + f.z + under.x, -under.x, f.x * (b.v / own + f.y) - f.w + under.y); if (k == 0) { to.w += f.z * select(0f, line.speed, open()); to.x = 0; } rows[k] = to;
  }
  storageBarrier(); var from_ = 0u;
  for (var far = 1u; far < all_; far *= 2) {
    for (var k = me; k < many; k += CREW) {
      let r = rows[shelf(from_, k)]; var to = vec4f(0, r.y, 0, r.w);
      if (k >= far) { let a = rows[shelf(from_, k - far)]; let q = -r.x / a.y; to.x = q * a.x; to.y += q * a.z; to.w += q * a.w; }
      if (k + far < many) { let a = rows[shelf(from_, k + far)]; let q = -r.z / a.y; to.z = q * a.z; to.y += q * a.x; to.w += q * a.w; }
      rows[shelf(1 - from_, k)] = to;
    }
    storageBarrier(); from_ = 1 - from_;
  }
  for (var k = me; k < many; k += CREW) {
    var b = line.beads[slot(k)]; if (link(k).y <= 0) { continue; } let own = spent(b);
    if (own > 0) { let r = rows[shelf(from_, k)]; b.v = r.w / r.y; b.s = max(b.s, 0f) + b.v * own; } else { b.s += b.v * world.dt; }
    b.age += world.dt; line.beads[slot(k)] = b;
  }
  storageBarrier();
  for (var k = me; k < many; k += CREW) { if (link(k).y > 0) { rows[shelf(LINK, k)].x = line.beads[slot(k)].s; atomicMax(&deep, k + 1); } }
  storageBarrier(); workgroupBarrier();
  for (var k = me; k < many; k += CREW) {
    let b = line.beads[slot(k)]; let a = link(k); if (a.y <= 0 || b.age < 0) { continue; } let p = b.who & ~CUT; let i = p * 3u; let g = pull(place[p].xyz); let down = g / max(length(g), 1e-6);
    let r = wide(k); let off = motion[i].yzw; let thinner = off * r / max(motion[i + 1u].z, 1e-9); let v = down * select(b.v, b.s / world.dt, b.age < world.dt) + (thinner - off) / world.dt;
    var ahead = 0f; var next = 1f; if (held(k + 1)) { ahead = link(k + 1).x - a.x; next = max(wide(k + 1) / r, 0.001); } else if (fell(k + 1)) { ahead = max(dot(place[line.beads[slot(k + 1)].who & ~CUT].xyz - place[p].xyz, down), 0.0001); }
    motion[i] = vec4f(v.x, thinner); motion[i + 1u] = vec4f(v.y, ahead, r, select(0f, b.s, held(k) && over(k) <= 0)); motion[i + 2u] = vec4f(v.z, down * next);
  }
  storageBarrier();
  // Осталось жить меньше шага – рвётся. Густую рвёт натяжение против вязкости, жидкую – против массы (Eggers и Villermaux, 2008).
  for (var k = me; k < many; k += CREW) { if (held(k) && line.beads[slot(k)].age >= 0) { let a = link(k); let r = round_(a.y, a.x - over(k)); let slow = a.z / (3 * a.y) * r / (0.0709 * a.w); let fast = sqrt(rows[shelf(LOAD_, k)].x / a.y / a.w * pow(r / 0.7, 3f)); if (max(slow, fast) < world.dt) { rows[shelf(FORM, k)].y = -1; } } }
  storageBarrier();
  for (var k = me; k < many; k += CREW) { if (rows[shelf(FORM, k)].y < 0) { line.beads[slot(k)].who |= CUT; } }
  workgroupBarrier(); if (me == 0) { line.first = last - min(atomicLoad(&deep) + 1, many); if (atomicLoad(&deep) == 0) { line.first = last; } } // одну упавшую помним: по ней видно, где лужа
}
