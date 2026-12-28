// Кусок глазами сетки: где он, как едет и сколько весит. Считает его clump, здесь только читают.
// Куски: связные клетки, где есть частицы, держащие форму. Номер куска – номер его наименьшей клетки плюс один.
@group(0) @binding(3) var<storage, read_write> clump: array<atomic<i32>>;
const COM = 2u; const SPEED = 5u; const SPIN = 8u; const FIRM = 19u;
const WEIGHT = 23u; // плотность куска в долях налитого; ноль – кусок мельче клетки, сетка его не видит: он едет вместе с жидкостью
const HEAVY = 1000000f; // плотность того, что не поддаётся: приросло к стенке или его держат
fn slot(i: u32, k: u32) -> u32 { return i * WIDTH + k; }
fn number(i: u32) -> i32 { return atomicLoad(&clump[slot(i, NAME)]); }
fn vector(r: u32, k: u32) -> vec3f { return vec3f(bitcast<f32>(atomicLoad(&clump[slot(r, k)])), bitcast<f32>(atomicLoad(&clump[slot(r, k + 1u)])), bitcast<f32>(atomicLoad(&clump[slot(r, k + 2u)]))); }
// Место от начала куска, в клетках: у большого куска числа остаются малыми.
fn origin(r: u32) -> vec3f { let m = world.cells + 1u; return vec3f(f32(r % m.x), f32((r / m.x) % m.y), f32(r / (m.x * m.y))); }
// Плотность куска, чья это клетка. Ноль – ничья.
fn weightAt(i: u32) -> f32 {
  if (world.warm == 0) { return 0f; } // застывать нечему
  let who = number(i); if (who <= 0) { return 0f; }
  let r = u32(who - 1); let w = bitcast<f32>(atomicLoad(&clump[slot(r, WEIGHT)]));
  return select(w, HEAVY, w > 0 && atomicLoad(&clump[slot(r, FIRM)]) != 0);
}
fn filled(i: u32) -> f32 { return select(0f, f32(atomicLoad(&clump[slot(i, COUNT)])) / world.rest, weightAt(i) > 0); }
// Какую часть грани между клетками i и j занял кусок. Полная клетка рядом с пустой – край куска как раз на грани; полупустая рядом с пустой – края здесь ещё нет.
fn shut(i: u32, j: u32) -> f32 { return clamp(2 * (filled(i) + filled(j)) - 1, 0f, 1f); }
// Клетка, чей кусок занял грань.
fn holder(i: u32, j: u32) -> u32 { return select(j, i, filled(i) >= filled(j)); }
