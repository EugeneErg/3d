// Тела глазами сетки: где стоят, как едут, сколько весят. Отмечает их берег (shore), здесь только читают.
// На клетку: сколько в ней точек тел и чьи они (одно тело на всех: нужно тем, кто выпускает из него воду); какую долю трёх граней заняло тело, чьё оно, что добавила его жёсткость и каким весом давление грани толкает его точки.
@group(0) @binding(3) var<storage, read_write> clump: array<atomic<i32>>;
const COUNT = 0u; const KEY = 1u; const TAKES = 2u; const OWNER = 5u; const STIFF = 6u; const BEARS = 9u;
// Таблица тел. HOME – клетка, от которой считаются его места; FIRM – никому не поддаётся. Середина, скорость, вращение, плотность
// в долях налитого (ноль – мельче клетки, едет с жидкостью), масса, обратный тензор инерции, что дало давление, сумма толчков от него, что дала опора.
const HOME = 0u; const FIRM = 1u; const COM = 2u; const SPEED = 5u; const SPIN = 8u; const WEIGHT = 14u; const KG = 15u; const LAZY = 16u; const GIVEN = 22u; const LEAN = 28u; const PROP = 34u;
// Трение ищут для тела целиком (haul): с какой скоростью и вращением оно шло бы без трения, с какими идёт с ним и суммы по граням, каждая двумя числами – крупное и мелочь.
const START = 37u; const HAUL = 43u; const TIES = 49u; const SUMS_ = 15u;
// Плотность того, что не поддаётся: приросло к стенке или его держат. Не бесконечная: кармашек жидкости, запертый между бруском и коркой на нём, выхода не имеет, и давление в нём копилось бы от шага к шагу,
// а корка треснет – и всё вылетало бы струёй. В тысячу раз тяжелее воды – давление стравливается сквозь такое тело, а сама вода сквозь него заметно не идёт.
const HEAVY = 1000f;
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
  if (world.homes.y == 0 || who <= 0) { return 0f; }
  let r = u32(who - 1); let w = float(r, WEIGHT); return select(w, HEAVY, w > 0 && atomicLoad(&clump[body(r, FIRM)]) != 0);
}
// Какую долю грани a узла i занял кусок и чей он.
fn taken(i: u32, a: u32) -> f32 { if (world.homes.y == 0) { return 0f; } return min(f32(atomicLoad(&clump[slot(i, TAKES + a)])) / (STAMP * world.rest), 1f); }
fn owner_(i: u32) -> i32 { return atomicLoad(&clump[slot(i, OWNER)]); }
// Насколько трение изменило ход тела r в месте far от его середины.
fn hauled(r: u32, far: vec3f) -> vec3f { return vector(r, HAUL) - vector(r, START) + cross(vector(r, HAUL + 3u) - vector(r, START + 3u), far); }
// Обратный тензор инерции, умноженный на вектор.
fn eased(r: u32, v: vec3f) -> vec3f {
  let d = vector(r, LAZY); let e = vector(r, LAZY + 3u); // e: xy, yz, zx
  return vec3f(d.x * v.x + e.x * v.y + e.z * v.z, e.x * v.x + d.y * v.y + e.y * v.z, e.z * v.x + e.y * v.y + d.z * v.z);
}
const FINELY = 131072f; // дробность толчка, который давление даёт куску внутри решения: складывает lean, читает heed
fn total(r: u32, k: u32) -> f32 { return f32(atomicExchange(&clump[body(r, k)], 0)) / FINELY; }
// Кусок занял такую долю грани – собственной скорости воды на ней уже не узнать.
const COVERED = 0.75;
// Что жёсткость тела добавила к скорости граней (sway).
fn kept_(i: u32) -> vec3f { return vec3f(bitcast<f32>(atomicLoad(&clump[slot(i, STIFF)])), bitcast<f32>(atomicLoad(&clump[slot(i, STIFF + 1u)])), bitcast<f32>(atomicLoad(&clump[slot(i, STIFF + 2u)]))); }
