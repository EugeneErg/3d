// Книга учёта. Закон ничего не меняет сам: он записывает перевод из счёта в счёт одним и тем же целым числом.
// На клетку: сколько плотного в ней лежит, счета частиц, тела, плёнки и крупинок и тепло, что вошло через каждую грань: пока клетка застывает или тает, его берут частицы у этой грани.
const PAGE = 72u;
const HELD = 0u; const DENSE = 9u; const BODY = 18u; const FILM = 27u; const GRAIN = 36u; const FACES = 45u; const TOUCHED = 51u;
// NEAR – сколько вещества в половине клетки у каждой грани, в целых частицах; WARM, HOLDS, MANY – сумма температур, сопротивлений и всего вещества.
const NEAR = 52u; const WARM = 58u; const HOLDS = 59u; const MANY = 60u;
// OWN – тепло частиц, в которых больше всего вещества k.
const OWN = 61u;
const COARSE = 32; // сосчитанное и ушедшее наружу меряем крупнее, чем переводы: там больше диапазон
// Одно число вмещает 16 полных клеток. Меньше нельзя: в пустоте пар из всего столба выходит через одну клетку за один шаг.
fn kgUnit() -> f32 { return world.whole / 134217728f; }
fn outsideNode() -> u32 { return node(world.cells); }
fn unitFor(slot: u32) -> f32 { return select(kgUnit(), world.joule, slot == HEAT); }
// Малое округляем случайно, чтобы оно не терялось раз за разом в одну сторону.
fn fair(v: f32, seed: u32) -> i32 {
  let r = f32(((bitcast<u32>(v) ^ (seed * 40503u)) * 2654435761u) >> 16u) / 65536f;
  return i32(floor(clamp(v, -1e9f, 1e9f) + r));
}
fn post(i: u32, home: u32, slot: u32, n: i32) { atomicAdd(&book[i * PAGE + home + slot], n); atomicOr(&book[i * PAGE + TOUCHED], select(1, 3, home == DENSE)); }
// Перевод вещества или тепла. Возвращает, сколько переведено на самом деле.
fn carry(i: u32, from_: u32, j: u32, to: u32, slot: u32, v: f32) -> f32 {
  let u = unitFor(slot); let n = fair(v / u, i * 31u + slot + j);
  if (n == 0) { return 0f; }
  post(i, from_, slot, -n); post(j, to, slot, n);
  return f32(n) * u;
}
// Счёт «снаружи» один на весь мир, и за шаг туда уходит много. Держим его двумя числами: мелочь и тысячи.
fn outward(slot: u32, n: i32) { let o = outsideNode(); let big = n >> 10u; post(o, HELD, slot, n - (big << 10u)); post(o, DENSE, slot, big); }
// Ушло наружу (минус – пришло оттуда).
fn leave(i: u32, from_: u32, slot: u32, v: f32) {
  let n = fair(v / unitFor(slot) / f32(COARSE), i * 17u + slot);
  if (n == 0) { return; }
  post(i, from_, slot, -n * COARSE); outward(slot, n);
}
fn held(i: u32, slot: u32) -> f32 { return f32(atomicLoad(&book[i * PAGE + HELD + slot])) * unitFor(slot) * f32(COARSE); }
// Сколько тепла через грань k: 0..2 – назад, 3..5 – вперёд.
const WARMS = 1024f; const RESISTS = 65536f; const PARTS = 4096f;
fn near(at: vec3f, k: u32) -> bool { return (at[k % 3u] >= 0.5) == (k > 2u); }
fn enters(j: u32, k: u32, faced: bool, n: i32) { atomicAdd(&book[j * PAGE + select(DENSE + HEAT, FACES + k, faced)], n); atomicOr(&book[j * PAGE + TOUCHED], 3); }
