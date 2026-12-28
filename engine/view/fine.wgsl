// Поверхность по частицам, вдвое мельче клеток физики: у твёрдого, которое держит форму, и у тонкой жидкости – струй, брызг, плёнок, – которых сетка физики не видит.
// Поверхность – там, где до среднего места соседних частиц полшага (Zhu и Bridson, 2005). Физику только читает.
struct Field { cells: vec3u, size: f32, dust: f32, density: f32, count: u32, fine: u32, main: array<vec4f, 2> } // main – какие вещества налиты
@group(0) @binding(0) var<uniform> field: Field;
@group(0) @binding(1) var<storage, read_write> heap: array<atomic<i32>>; // на узел: у жидкости вес, место (3), насколько видна; у твёрдого вес, место (3), доля чужого, самая близкая из острых граней, вес и среднее талых
override freezes: bool; // есть ли в сцене твёрдое; если нет, места для него не держим
override SLOTS: u32; // сколько чисел на узел: жидкому пять, твёрдому восемь
const WET = 0u; const FIRM = 5u; const ONE = 4096f;
fn many() -> vec3u { return field.cells * field.fine; }
fn spot(c: vec3u) -> u32 { let n = many(); return (c.x + n.x * (c.y + n.y * c.z)) * SLOTS; }
