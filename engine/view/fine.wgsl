// Поверхность по частицам, вдвое мельче клеток физики: у твёрдого, которое держит форму, и у тонкой жидкости – струй, капель, плёнок, –
// которых сетка физики не видит. Физику только читает.
struct Field { cells: vec3u, size: f32, dust: f32, density: f32, count: u32, fine: u32, main: array<vec4f, 2> } // main – какие вещества налиты
@group(0) @binding(0) var<uniform> field: Field;
// На узел: у жидкости насколько он внутри; у твёрдого вес, место (3), доля чужого, самая близкая из острых граней, вес и среднее талых, чей узел.
@group(0) @binding(1) var<storage, read_write> heap: array<atomic<i32>>;
// На клетку: есть ли здесь такая поверхность (единица – сейчас, двойка – кадром раньше); тонкая жидкость: сколько частиц, сумма мест (3) и их произведений (6).
@group(0) @binding(2) var<storage, read_write> near: array<atomic<i32>>;
override freezes: bool; // есть ли в сцене твёрдое; если нет, места для него не держим
override SLOTS: u32; // сколько чисел на узел
const WET = 0u; const FIRM = 1u; const ONE = 4096f; const OWNS = 8u; // OWNS – чей узел
fn many() -> vec3u { return field.cells * field.fine; }
fn spot(c: vec3u) -> u32 { let n = many(); return (c.x + n.x * (c.y + n.y * c.z)) * SLOTS; }
fn yard(c: vec3u) -> u32 { return (c.x + field.cells.x * (c.y + field.cells.y * c.z)) * YARD; }
