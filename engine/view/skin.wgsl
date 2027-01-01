// Поверхность для картинки – та же, что у физики: наполненность, усреднённая по соседям. Физику только читает.
struct Field { cells: vec3u, size: f32 }
@group(0) @binding(0) var<uniform> field: Field;
@group(0) @binding(1) var<storage, read> seen: array<vec4f>; // w – наполненность
@group(0) @binding(2) var<storage, read> room: array<vec4f>;
@group(0) @binding(4) var<storage, read> clump: array<i32>; // первое число – сколько в клетке точек тел (hull)
@group(0) @binding(3) var skin: texture_storage_3d<rgba16float, write>; // наполненность, стенка ли, проходит ли струя, что точно во всей клетке: 1 – пусто, 2 – жидкость, 4 – край большой воды, а брызг и тел рядом нет, 0 – смотреть подробно
@group(0) @binding(5) var<storage, read_write> near: array<i32>; // см. fine: одиннадцать на клетку
@group(0) @binding(7) var twine: texture_3d<f32>; // сплошные струи, см. twine
@group(0) @binding(6) var<storage, read> sheet: array<vec2f>; // тонкий слой (ways/gpu/lay): к какой стенке лежит и высота поверхности над ней, клеток
// Слой рисуем как большую воду: каждая клетка над стенкой и стенка под ним получают число с одного ровного склона, и половина приходится точно на поверхность слоя. К толщине в полторы клетки склон плавно переходит в наполненность.
const DRY_ = -9f; // слоя здесь нет
fn slope(y: f32, thick: f32, full: f32) -> f32 { return mix(0.25 + 0.5 * y, full, smoothstep(1f, 1.5, thick)); }
fn thin(c: vec3u, wall: bool) -> f32 {
  let m = field.cells + 1u; let i = c.x + m.x * (c.y + m.y * c.z); if (!wall) { let s = sheet[i]; return select(DRY_, slope(s.y, s.y + select(0f, 1f, s.x > 6), seen[i].w), s.x > 0); }
  for (var k = 0u; k < 6u; k++) { var q = vec3i(c); q[k % 3u] += select(1, -1, k > 2u); if (any(q < vec3i(0)) || any(q >= vec3i(field.cells))) { continue; } let j = u32(q.x) + m.x * (u32(q.y) + m.y * u32(q.z)); let s = sheet[j]; if (u32(s.x) == k + 1) { return slope(s.y + 1, s.y, seen[j].w); } }
  return DRY_;
}
// Соседей смотрит каждая клетка пачки, и соседи эти почти одни и те же: читаем их один раз на всю пачку, с каймой в клетку.
const PACK = 4; const RIM = PACK + 2; const FAR = 216; // RIM в кубе
// Тела рисуют отдельно; вода идёт сквозь них на своём уровне, см. ways/gpu/level.
var<workgroup> full_: array<f32, FAR>; var<workgroup> firm_: array<i32, FAR>; var<workgroup> thin_: array<u32, FAR>; // наполненность; сколько в клетке точек тел: NONE – клетки нет, WALLED – стенка
const NONE = -2; const WALLED = -1;
fn at(l: vec3i) -> i32 { return l.x + 1 + RIM * (l.y + 1 + RIM * (l.z + 1)); }
@compute @workgroup_size(PACK, PACK, PACK) fn main(@builtin(global_invocation_id) c: vec3u, @builtin(workgroup_id) pack: vec3u, @builtin(local_invocation_id) l: vec3u, @builtin(local_invocation_index) turn: u32) {
  let m = field.cells + 1u;
  for (var k = i32(turn); k < FAR; k += PACK * PACK * PACK) {
    let q = vec3i(pack) * PACK + vec3i(k % RIM, (k / RIM) % RIM, k / (RIM * RIM)) - 1; if (any(q < vec3i(0)) || any(q >= vec3i(field.cells))) { firm_[k] = NONE; continue; }
    let j = u32(q.x) + m.x * (u32(q.y) + m.y * u32(q.z)); full_[k] = seen[j].w; thin_[k] = u32(sheet[j].x);
    firm_[k] = select(clump[j * WIDTH], WALLED, room[j].x == 1);
  }
  workgroupBarrier(); if (any(c >= field.cells)) { return; }
  // Луч не станет вглядываться туда, где вокруг всё одинаково. Вода прилегает к стенке: в самой стенке берём то же, что рядом с ней, иначе край воды у стекла заваливался бы.
  let me = at(vec3i(l)); let wall = firm_[me] == WALLED; var full = select(full_[me], 0f, wall); var near_ = 9;
  let own = (c.x + field.cells.x * (c.y + field.cells.y * c.z)) * YARD; var low = 1f; var high = 0f; var firm = 0; let busy = near[own] & 1; var laid = false;
  for (var k = 0; k < 27; k++) {
    let o = vec3i(k % 3, (k / 3) % 3, k / 9) - 1; let i = at(vec3i(l) + o); let n = firm_[i]; if (n < 0) { continue; } let f = full_[i]; laid = laid || thin_[i] > 0;
    low = min(low, f); high = max(high, f); firm += n;
    if (wall) { let far = abs(o.x) + abs(o.y) + abs(o.z); if (far <= near_) { full = select(max(full, f), f, far < near_); near_ = far; } }
  }
  let low_ = thin(c, wall); if (low_ > DRY_) { full = low_; } if (laid) { low = 0; high = 1; }
  let t = textureLoad(twine, c, 0); let threads = !wall && t.w != 0; // и там, где её середина уже за концом нити: поверхность проходит между клетками
  var sure = 0f; if (busy == 0 && firm == 0) { sure = 4; if (high < 0.5) { sure = 1; } else if (low > 0.501) { sure = 2; } }
  textureStore(skin, c, vec4f(min(full, 1f), f32(wall), f32(threads), sure));
  if (near[own] != 0) { near[own] = busy * 2; for (var k = 1u; k < YARD; k++) { near[own + k] = 0; } }
}
