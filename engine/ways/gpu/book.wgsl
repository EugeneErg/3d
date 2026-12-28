// Книга учёта. Закон ничего не меняет сам: он записывает перевод из счёта в счёт одним и тем же целым числом.
// У текучего и у твёрдого в клетке счета свои: температуры у них разные. Страница – клетка, а за всеми клетками – вторые страницы, для твёрдого.
fn page(i: u32, stands_: bool) -> u32 { return i + select(0u, outsideNode() + 1u, stands_ && world.homes.x > 1u); }
// На страницу: сколько плотного в ней лежит, счета частиц, тела, плёнки и крупинок и тепло, что вошло через каждую грань: пока клетка застывает или тает, его берут частицы у этой грани.
const HELD = 0u; const DENSE = 9u; const BODY = 18u; const FILM = 27u; const GRAIN = 36u; const FACES = 45u; const TOUCHED = 51u;
// NEAR – сколько вещества в половине клетки у каждой грани, в целых частицах; HOLDS, MANY – сумма сопротивлений и всего вещества.
const NEAR = 52u; const WARM = 58u; const HOLDS = 59u; const MANY = 60u;
// OWN – тепло частиц, в которых больше всего вещества k.
const OWN = 61u;
// SOAK – сумма теплоёмкостей частиц, WARM – она же на температуру: так среднее по клетке – то, на чём частицы и сойдутся.
const SOAK = 69u; const SOAKS = 65536f; const JOULES = 1000f; // теплоёмкость меряем в долях от частицы налитого с 1000 Дж/(кг·К)
// Теплоёмкость частицы. Дробность одна у всех, и округление вниз: почти испарившаяся не отдаст и не возьмёт больше, чем в ней есть.
fn soaks(m: ptr<function, Mix>, t: f32) -> f32 { return floor(massOf(m) * blend(m, t).heat / (world.whole / world.rest * JOULES) * SOAKS) / SOAKS; }
// WARMTH – температура, FILLS – какую долю клетки занимает; ноль – здесь такого нет. Считает derive.
const WARMTH = 70u; const FILLS = 71u;
fn told(l: u32, slot: u32) -> f32 { return bitcast<f32>(atomicLoad(&book[l * PAGE + slot])); }
fn poured(l: u32) -> Mix { var m: Mix; for (var k = 0u; k < world.kinds; k++) { m.kg[k] = held(l, k); } m.heat = held(l, HEAT); return m; }
// В какое плотное этой клетки вливается то, что в неё пришло: в текучее, а если его нет – в твёрдое.
fn bed(i: u32) -> u32 { let l = page(i, true); if (l == i) { return i; } for (var k = 0u; k < world.kinds; k++) { if (held(i, k) > 0) { return i; } } return l; }
const COARSE = 32; // сосчитанное и ушедшее наружу меряем крупнее, чем переводы: там больше диапазон
// Одно число вмещает 16 полных клеток. Меньше нельзя: в пустоте пар из всего столба выходит через одну клетку за один шаг.
fn kgUnit() -> f32 { return world.whole / 134217728f; }
fn outsideNode() -> u32 { return node(world.cells); }
fn unitFor(slot: u32) -> f32 { return select(kgUnit(), world.joule, slot == HEAT); }
// Случай каждый шаг новый: иначе одно и то же число округлялось бы всегда в одну сторону, и спокойная вода грелась бы полосами.
fn fair(v: f32, seed: u32) -> i32 { return i32(floor(clamp(v, -1e9f, 1e9f) + chance(v, seed ^ bitcast<u32>(world.time)))); }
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
const WARMS = 1024f; const RESISTS = 65536f;
fn near(at: vec3f, k: u32) -> bool { return (at[k % 3u] >= 0.5) == (k > 2u); }
fn enters(j: u32, k: u32, faced: bool, n: i32) { atomicAdd(&book[j * PAGE + select(DENSE + HEAT, FACES + k, faced)], n); atomicOr(&book[j * PAGE + TOUCHED], 3); }
