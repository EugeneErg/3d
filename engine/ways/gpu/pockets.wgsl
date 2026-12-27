// Связный объём газа. Звук проходит его быстрее шага, поэтому давление в нём одно: для решателя это одно число.
// Номер объёма – номер его наименьшей клетки плюс один; ноль – то, что соединено с окружением.
// Доска pile после settle свободна. Ячейки корня: место, количество, прошлое давление, приток, податливость, давление, нужда.
@group(0) @binding(3) var<storage, read_write> pile: array<atomic<i32>>;
@group(0) @binding(4) var<storage, read_write> flow: array<vec4f>;
@group(0) @binding(5) var<storage, read_write> before: array<vec4f>;
@group(0) @binding(6) var<storage, read_write> ease: array<vec4f>;
@group(0) @binding(7) var<storage, read_write> press: array<f32>;
@group(0) @binding(8) var<storage, read_write> room: array<vec4f>; // стенка, количество газа с учётом тепла, место под пузырями, температура
const LABEL = 0u; const VOLUME = 1u; const AMOUNT = 2u; const LAST = 3u; const INFLUX = 4u; const GIVE = 5u; const PRESS = 6u; const WANT = 7u;
const OWN = 8u; const VAPOUR = 9u; const SUMOWN = 10u; const SUMVAPOUR = 11u; const MASS = 12u; const HEAT = 13u; const GAIN = 14u; const LOSS = 15u;
@group(0) @binding(2) var<storage, read_write> gas: array<vec4f>;
const FINE = 8192f; const NONE = -1;
fn add(i: u32, slot: u32, v: f32) { atomicAdd(&pile[i * 24u + slot], i32(round(v * FINE))); }
// Малое округляем случайно, чтобы оно не терялось раз за разом в одну сторону.
fn addFair(i: u32, slot: u32, v: f32) {
  let r = f32((bitcast<u32>(v) * 2654435761u + i * 40503u) >> 16u) / 65536f;
  atomicAdd(&pile[i * 24u + slot], i32(floor(v * FINE + r)));
}
fn sum(i: u32, slot: u32) -> f32 { return f32(atomicLoad(&pile[i * 24u + slot])) / FINE; }
fn keep(i: u32, slot: u32, v: f32) { atomicStore(&pile[i * 24u + slot], bitcast<i32>(v)); }
fn kept(i: u32, slot: u32) -> f32 { return bitcast<f32>(atomicLoad(&pile[i * 24u + slot])); }
fn label(i: u32) -> i32 { return atomicLoad(&pile[i * 24u + LABEL]); }
fn root(start: i32) -> i32 {
  var v = start;
  for (var k = 0; k < 4096 && v > 0; k++) { let n = label(u32(v - 1)); if (n == v) { break; } v = n; }
  return v;
}
// Соседи: 0..2 назад, 3..5 вперёд. Где соседа нет, возвращает саму клетку.
fn beside(c: vec3u, i: u32, k: u32) -> u32 {
  let a = k % 3u; let st = stride()[a];
  if (k < 3u) { return select(i, i - st, c[a] > 0u); }
  return i + st;
}
// Чей газ лежит в этой клетке: свой, а у клетки с поверхностью – объёма, который к ней примыкает.
fn owner(c: vec3u, i: u32) -> i32 {
  if (gassy(before[i].w)) { return label(i); }
  if (before[i].w == LIQUID) {
    for (var k = 0u; k < 6u; k++) { let j = beside(c, i, k); if (gassy(before[j].w)) { return label(j); } }
  }
  return NONE;
}
// Сколько в клетке места для газа. Воды в ней нет – значит, не меньше половины, даже если соседние частицы «наползают»:
// иначе запертый газ делился бы почти на ноль и взрывался.
fn space(i: u32) -> f32 { return clamp(1 - flow[i].w, select(0f, 0.5, gassy(before[i].w)), 1f); }
// Газ под неплотной крышкой: лишний выходит в щель, недостающий входит. GIVE до ready занято: касается ли объём крышки.
fn vented(r: u32) -> bool { return world.gap > 0 && atomicLoad(&pile[r * 24u + GIVE]) > 0; }
fn held(r: u32) -> f32 { return select(sum(r, AMOUNT), world.outside * sum(r, VOLUME), vented(r)); }
