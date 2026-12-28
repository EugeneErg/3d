// Кусок глазами сетки: где он, как едет и сколько весит. Считает его clump, здесь только читают.
// Куски: связные клетки, где есть частицы, держащие форму. Номер куска – номер его наименьшей клетки плюс один.
@group(0) @binding(3) var<storage, read_write> clump: array<atomic<i32>>;
const COM = 2u; const SPEED = 5u; const SPIN = 8u; const FIRM = 19u;
const WEIGHT = 23u; // плотность куска в долях налитого; ноль – кусок мельче клетки, сетка его не видит: он едет вместе с жидкостью
const TAKES = 24u; const OWNER = 27u; // на узел: какую долю трёх его граней занял кусок и чей он
const STIFF = 28u; // и что его жёсткость добавляет к скорости граней сверх ответа каждой грани порознь
// У корня: масса, обратный тензор инерции (6); что кусок получил от давления (сдвиг, поворот); сумма толчков и моментов; что в прошлый шаг дала опора.
const KG = 31u; const LAZY = 32u; const GIVEN = 38u; const LEAN = 44u; const PROP = 50u;
const HEAVY = 1000000f; // плотность того, что не поддаётся: приросло к стенке или его держат
const STAMP = 65536f;
fn slot(i: u32, k: u32) -> u32 { return i * WIDTH + k; }
fn number(i: u32) -> i32 { return atomicLoad(&clump[slot(i, NAME)]); }
fn float(r: u32, k: u32) -> f32 { return bitcast<f32>(atomicLoad(&clump[slot(r, k)])); }
fn vector(r: u32, k: u32) -> vec3f { return vec3f(float(r, k), float(r, k + 1u), float(r, k + 2u)); }
fn store3(r: u32, k: u32, v: vec3f) { for (var a = 0u; a < 3u; a++) { atomicStore(&clump[slot(r, k + a)], bitcast<i32>(v[a])); } }
// Место от начала куска, в клетках: у большого куска числа остаются малыми.
fn origin(r: u32) -> vec3f { let m = world.cells + 1u; return vec3f(f32(r % m.x), f32((r / m.x) % m.y), f32(r / (m.x * m.y))); }
// Плотность куска по номеру. Ноль – такого нет.
fn weightOf(who: i32) -> f32 {
  if (world.warm == 0 || who <= 0) { return 0f; } // застывать нечему
  let r = u32(who - 1); let w = float(r, WEIGHT); return select(w, HEAVY, w > 0 && atomicLoad(&clump[slot(r, FIRM)]) != 0);
}
fn filled(i: u32) -> f32 { return select(0f, f32(atomicLoad(&clump[slot(i, COUNT)])) / world.rest, weightOf(number(i)) > 0); }
// Какую долю грани a узла i занял кусок и чей он.
fn taken(i: u32, a: u32) -> f32 { if (world.warm == 0) { return 0f; } return min(f32(atomicLoad(&clump[slot(i, TAKES + a)])) / (STAMP * world.rest), 1f); }
fn owner_(i: u32) -> i32 { return atomicLoad(&clump[slot(i, OWNER)]); }
// Обратный тензор инерции, умноженный на вектор.
fn eased(r: u32, v: vec3f) -> vec3f {
  let d = vector(r, LAZY); let e = vector(r, LAZY + 3u); // e: xy, yz, zx
  return vec3f(d.x * v.x + e.x * v.y + e.z * v.z, e.x * v.x + d.y * v.y + e.y * v.z, e.z * v.x + e.y * v.y + d.z * v.z);
}
