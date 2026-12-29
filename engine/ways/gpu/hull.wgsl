// Куски глазами сетки: где стоят, как едут, сколько весят. Считает их clump, здесь только читают.
// На клетку: сколько всего твёрдых частиц; до трёх кусков в ней – ключ, сколько частиц, имя, номер; какую долю трёх граней занял кусок, чей он и что добавила его жёсткость.
@group(0) @binding(3) var<storage, read_write> clump: array<atomic<i32>>;
const SEATS = 3u; const SEAT = 4u; const KEY = 1u; const MANY_ = 2u; const NAME = 3u; const NUMBER = 4u; const TAKES = 13u; const OWNER = 16u; const STIFF = 17u;
// Таблица кусков. HOME – клетка, от которой считаются его места; FIRM – никому не поддаётся. Середина, скорость, вращение, вращение после поворота, плотность
// в долях налитого (ноль – мельче клетки, едет с жидкостью), масса, обратный тензор инерции, что дало давление, сумма толчков от него, что дала опора.
const HOME = 0u; const FIRM = 1u; const COM = 2u; const SPEED = 5u; const SPIN = 8u; const NEXT = 11u; const WEIGHT = 14u; const KG = 15u; const LAZY = 16u; const GIVEN = 22u; const LEAN = 28u; const PROP = 34u;
const HEAVY = 1000000f; // плотность того, что не поддаётся: приросло к стенке или его держат
const STAMP = 65536f;
fn slot(i: u32, k: u32) -> u32 { return i * WIDTH + k; }
fn body(r: u32, k: u32) -> u32 { let m = world.cells + 1u; return m.x * m.y * m.z * WIDTH + r * ROW + k; }
fn float(r: u32, k: u32) -> f32 { return bitcast<f32>(atomicLoad(&clump[body(r, k)])); }
fn vector(r: u32, k: u32) -> vec3f { return vec3f(float(r, k), float(r, k + 1u), float(r, k + 2u)); }
fn keep_(r: u32, k: u32, v: f32) { atomicStore(&clump[body(r, k)], bitcast<i32>(v)); }
fn store3(r: u32, k: u32, v: vec3f) { for (var a = 0u; a < 3u; a++) { keep_(r, k + a, v[a]); } }
// Место от начала куска, в клетках: у большого куска числа остаются малыми.
fn origin(r: u32) -> vec3f { let m = world.cells + 1u; let h = u32(atomicLoad(&clump[body(r, HOME)])); return vec3f(f32(h % m.x), f32((h / m.x) % m.y), f32(h / (m.x * m.y))); }
// Плотность куска по номеру. Ноль – такого нет.
fn weightOf(who: i32) -> f32 {
  if (world.warm == 0 || who <= 0) { return 0f; } // застывать нечему
  let r = u32(who - 1); let w = float(r, WEIGHT); return select(w, HEAVY, w > 0 && atomicLoad(&clump[body(r, FIRM)]) != 0);
}
// Номер куска, что сидит в клетке i на месте s: его знает корень.
fn seated(i: u32, s: u32) -> i32 { let n = atomicLoad(&clump[slot(i, s * SEAT + NAME)]); if (n <= 0) { return 0; } return atomicLoad(&clump[u32(n - 1) - NAME + NUMBER]); }
fn filled(i: u32) -> f32 {
  if (world.warm == 0 || atomicLoad(&clump[slot(i, COUNT)]) == 0) { return 0f; } var n = 0;
  for (var s = 0u; s < SEATS; s++) { if (weightOf(seated(i, s)) > 0) { n += atomicLoad(&clump[slot(i, s * SEAT + MANY_)]); } }
  return f32(n) / world.rest;
}
// Какую долю грани a узла i занял кусок и чей он.
fn taken(i: u32, a: u32) -> f32 { if (world.warm == 0) { return 0f; } return min(f32(atomicLoad(&clump[slot(i, TAKES + a)])) / (STAMP * world.rest), 1f); }
fn owner_(i: u32) -> i32 { return atomicLoad(&clump[slot(i, OWNER)]); }
// Обратный тензор инерции, умноженный на вектор.
fn eased(r: u32, v: vec3f) -> vec3f {
  let d = vector(r, LAZY); let e = vector(r, LAZY + 3u); // e: xy, yz, zx
  return vec3f(d.x * v.x + e.x * v.y + e.z * v.z, e.x * v.x + d.y * v.y + e.y * v.z, e.z * v.x + e.y * v.y + d.z * v.z);
}
const FINELY = 131072f; // дробность толчка, который давление даёт куску внутри решения: складывает lean, читает heed
