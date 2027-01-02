// Связный объём газа. Звук проходит его быстрее шага, поэтому давление в нём одно: для решателя это одно число.
// Номер объёма – номер его наименьшей клетки плюс один; ноль – то, что соединено с окружением.
// Доска pile после settle свободна: в ней и лежат счета объёмов.
@group(0) @binding(3) var<storage, read_write> pile: array<atomic<i32>>;
@group(0) @binding(4) var<storage, read_write> flow: array<vec4f>;
@group(0) @binding(5) var<storage, read_write> before: array<vec4f>;
@group(0) @binding(6) var<storage, read_write> ease: array<vec4f>;
@group(0) @binding(7) var<storage, read_write> press: array<f32>;
@group(0) @binding(8) var<storage, read_write> room: array<vec4f>; 
@group(0) @binding(2) var<storage, read_write> seen: array<vec4f>;
const NONE = -1;
fn add(i: u32, slot: u32, v: f32) { atomicAdd(&pile[i * PILE + slot], i32(round(v * FINE))); }
fn sum(i: u32, slot: u32) -> f32 { return f32(atomicLoad(&pile[i * PILE + slot])) / FINE; }
fn keep(i: u32, slot: u32, v: f32) { atomicStore(&pile[i * PILE + slot], bitcast<i32>(v)); }
fn kept(i: u32, slot: u32) -> f32 { return bitcast<f32>(atomicLoad(&pile[i * PILE + slot])); }
fn label(i: u32) -> i32 { return atomicLoad(&pile[i * PILE + LABEL]); }
fn root(start: i32) -> i32 {
  var v = start;
  for (var k = 0; k < 4096 && v > 0; k++) { let n = label(u32(v - 1)); if (n == v) { break; } v = n; }
  return v;
}
// Насколько верим давлению, измеренному по занятому месту. Место считаем клетками, ошибка – одна частица на каждую клетку поверхности; у объёма V, похожего на шар, их 4,84·V^(2/3).
// Доверие – как у двух приборов с разной точностью: второй – вес воды, который давление в кармане может изменить не больше чем на её глубину.
fn trusted(volume: f32) -> f32 {
  let miss = 4.84 / (world.rest * pow(max(volume, 1f), 0.33333)) * max(world.outside, 0.001) * ATMOSPHERE;
  let deep = world.density * length(world.gravity) * f32(max(world.cells.x, max(world.cells.y, world.cells.z))) * world.size; return deep * deep / (deep * deep + miss * miss);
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
fn vented(r: u32) -> bool { return world.loose > 0 || (world.gap > 0 && atomicLoad(&pile[r * PILE + GIVE]) > 0); } // между зёрнами воздух проходит: сыпучее его не запирает
fn held_(r: u32) -> f32 { return select(sum(r, GROWN), world.outside * sum(r, VOLUME), vented(r)); }
const MANY_ = 512f; // сумма газа по всему объёму мельче не меряется: крупнее, чем в книге
