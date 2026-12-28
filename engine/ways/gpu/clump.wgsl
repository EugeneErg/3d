// Твёрдое: кто с кем один кусок и как он движется. Одна таблица на все куски, каждый кусок помнят его частицы.
@group(0) @binding(2) var<storage, read_write> motion: array<vec4f>;
@group(0) @binding(4) var<storage, read_write> seen: array<vec4f>;
@group(0) @binding(5) var<storage, read_write> touch: array<atomic<i32>>; // на клетку: цепкость стенки и первая частица; на частицу: следующая и касание
@group(0) @binding(6) var<storage, read_write> mixes: array<Mix>;
// Продолжение таблицы: суммы по частицам; насколько зашёл в стенку по шести сторонам; момент; касания стенок по шести сторонам (сколько, места, цепкость, накопленный толчок и трение);
// касания других кусков: сколько, сумма толчков и моментов; скорость до касаний.
const MASS = 37u; const PLACE = 38u; const PUSH = 41u; const TURN = 44u; const SPREAD = 47u; const BULK = 53u; const STUCK = 54u; const HIT = 55u; const MOMENT = 61u; const SIDES = 64u; const PRESSES = 9u;
const TOUCHES = 118u; const JOLT = 119u; const FREE = 125u;
fn nodes_() -> u32 { let m = world.cells + 1u; return m.x * m.y * m.z; }
fn grips(i: u32) -> u32 { return i; } fn first(i: u32) -> u32 { return nodes_() + i; }
// Касание: следующая в клетке; с кем; куда толкает меня; просвет, клеток; трение; место; накопленный толчок и трение.
const NOTE = 15u; const WITH = 1u; const AWAY = 2u; const GAP = 5u; const RUBS = 6u; const SPOT = 7u; const LOADED = 10u; const HELD_ = 11u;
fn note(p: u32, k: u32) -> u32 { return nodes_() * 2u + p * NOTE + k; }
// В самом конце полки – сколько частиц касаются чужих кусков, и перед этим они сами.
fn touching(k: u32) -> u32 { return arrayLength(&touch) - 1u - k; }
fn noted(p: u32, k: u32) -> f32 { return bitcast<f32>(atomicLoad(&touch[note(p, k)])); }
fn noted3(p: u32, k: u32) -> vec3f { return vec3f(noted(p, k), noted(p, k + 1u), noted(p, k + 2u)); }
fn write(p: u32, k: u32, v: f32) { atomicStore(&touch[note(p, k)], bitcast<i32>(v)); }
fn write3(p: u32, k: u32, v: vec3f) { for (var a = 0u; a < 3u; a++) { write(p, k + a, v[a]); } }
// Цепкость смеси – корень из трения её веществ о самих себя: у пары трение – их среднее геометрическое.
fn cling(m: ptr<function, Mix>) -> f32 { var s = 0f; for (var k = 0u; k < world.kinds; k++) { s += (*m).kg[k] * sqrt(world.kind[k].grips); } return s / max(massOf(m), 1e-30); }
// Дробность целых сумм – самая мелкая, при которой сумма по всем частицам ещё помещается в целое. bound – сколько самое большее даёт одна.
const JOLTS = 32768f; const HITS = 65536f; const FASTEST = 2.5; // клеток за шаг: быстрее частицы не едут
fn wide() -> f32 { return f32(max(world.cells.x, max(world.cells.y, world.cells.z))); }
fn grade(bound: f32) -> f32 { return f32(1u << 29u) / (f32(world.count) * bound); }
fn masses() -> f32 { return grade(wide()); } fn speeds() -> f32 { return grade(FASTEST); } fn turns() -> f32 { return grade(FASTEST * wide()); } fn spreads() -> f32 { return grade(wide() * wide()); }
// Сколько стенок у клетки.
fn walls(c: vec3u) -> i32 {
  var n = 0; let i = node(c);
  for (var a = 0u; a < 3u; a++) { n += i32(c[a] > 0u && room[i - stride()[a]].x == 1) + i32(room[i + stride()[a]].x == 1); }
  return n;
}
// Округляет случайно: в среднем ровно v. Случай хороший (PCG; Jarzynski и Olano, 2020): с прежним кусок понемногу разгонялся сам.
fn even_(v: f32, seed: u32) -> i32 {
  let s = (bitcast<u32>(v) ^ (seed * 2654435761u)) * 747796405u + 2891336453u; let q = ((s >> ((s >> 28u) + 4u)) ^ s) * 277803737u;
  return i32(floor(v + f32(((q >> 22u) ^ q) >> 16u) / 65536f));
}
// Частица помнит номер своего куска с прошлого шага. Ключ – он же плюс один; единица – только что застыла и ничья.
fn key(p: u32) -> i32 { return i32(abs(mixes[p].apart)) + 1; }
fn seat(i: u32, k: i32) -> u32 { for (var s = 0u; s < SEATS; s++) { if (atomicLoad(&clump[slot(i, s * SEAT + KEY)]) == k) { return s; } } return SEATS; }
// Кусок, которому принадлежит частица; пусто – она течёт.
fn piece(p: u32) -> i32 {
  if (p >= world.count || place[p].y < -500) { return 0; }
  var m = mixes[p]; if (!stands(&m)) { return 0; }
  let i = node(cellOf(place[p].xyz)); let s = seat(i, key(p)); if (s == SEATS) { return 0; } return seated(i, s);
}
// Поворот на вектор w (Родриг, через тангенс половины угла). Синус и косинус видеокарта вправе считать с ошибкой 1/2048, и кусок понемногу терял вращение;
// здесь поворот остаётся поворотом при любой погрешности. Углы до половины радиана, поэтому тангенсу хватает трёх членов ряда.
fn turned(v: vec3f, w: vec3f) -> vec3f { let q = dot(w, w); let h = w * (0.5 + q / 24 + q * q / 240); return v + 2 / (1 + dot(h, h)) * cross(h, v + cross(h, v)); }
