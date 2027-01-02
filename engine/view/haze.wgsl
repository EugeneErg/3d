// Что видно в воздухе: сколько света гасит в каждой клетке всё, что в ней висит, сколько рассеивает и какого цвета, и сколько света доходит туда от источника. И слой, что лёг на стенку. Физику только читает.
struct Field { cells: vec3u, size: f32, dust: f32, density: f32, spare: vec2f, to: vec3f, near: f32, middle: vec3f } // куда от середины до источника и единица на расстояние
struct Mix { kg: array<f32, 8>, heat: f32, spare: array<f32, 3> }
struct Cell { body: Mix, film: Mix, grain: Mix }
struct Floats { stops: f32, ahead: f32, spare: vec2f, glints: vec4f, tint: vec4f } // сколько гасит килограмм, м² (ноль – капли тумана: считаем по размеру), насколько шлёт вперёд; что рассеивает из погашенного; цвет слоя
@group(0) @binding(0) var<uniform> field: Field;
@group(0) @binding(1) var<storage, read> cells: array<Cell>;
@group(0) @binding(2) var<storage, read> room: array<vec4f>;
@group(0) @binding(3) var haze: texture_storage_3d<rgba16float, write>; // сколько гасит метр; и, умноженное на это: сколько света дошло, насколько шлёт вперёд, что пропадает для света, идущего насквозь
@group(0) @binding(4) var<uniform> floats: array<Floats, 8>;
@group(0) @binding(5) var smog: texture_storage_3d<rgba16float, write>; // сколько рассеивает метр, по цветам
@group(0) @binding(6) var rug: texture_storage_3d<rgba16float, write>; // слой на стенке: цвет и насколько он её закрыл
fn nodeOf(c: vec3u) -> u32 { let m = field.cells + 1u; return c.x + m.x * (c.y + m.y * c.z); }
struct Murk { stops: f32, lost: f32, ahead: f32, glints: vec3f }
// Свет, посланный вперёд, для луча не потерян; ушедший вбок и съеденный – потерян (lost). Крупинка гасит вдвое больше своего сечения. У капель тумана размер – сколько воды на пылинку.
fn murk(c: vec3u, whole: bool) -> Murk {
  var r = Murk(0, 0, 0, vec3f(0)); let i = nodeOf(c); if (room[i].x == 1) { return r; } let per = 1 / (field.size * field.size * field.size); var fog = 0f; var wet = Floats();
  for (var k = 0u; k < 8u; k++) {
    let kg = cells[i].grain.kg[k] * per; if (kg <= 0) { continue; } let f = floats[k]; if (f.stops <= 0) { fog += kg; wet = f; continue; }
    let s = kg * f.stops; r.stops += s; r.lost += s * (1 - f.glints.g * f.ahead); if (whole) { r.ahead += s * f.ahead; r.glints += s * f.glints.rgb; }
  }
  if (fog > 1e-7) { let s = 1.5 * fog / (field.density * max(pow(fog / (field.dust * 4.19 * field.density), 0.33333), 1e-7)); r.stops += s; r.lost += s * (1 - wet.ahead); r.ahead += s * wet.ahead; r.glints += s * wet.glints.rgb; }
  return r;
}
// Сколько света в среднем по самой клетке: у входа весь, к выходу убывает.
fn within(stops: f32) -> f32 { return select(1 - 0.5 * stops, (1 - exp(-stops)) / stops, stops > 0.001); }
@compute @workgroup_size(4, 4, 4) fn main(@builtin(global_invocation_id) c: vec3u) {
  if (any(c >= field.cells)) { return; }
  let own = murk(c, true); var way = 0f; let x = (vec3f(c) + 0.5) * field.size; let d = normalize(field.to + (field.middle - x) * field.near);
  if (own.stops > 0) { for (var k = 1; k < 24; k++) { let q = vec3f(c) + 0.5 + d * f32(k) * 1.5; if (any(q < vec3f(0)) || any(q >= vec3f(field.cells))) { break; } way += murk(vec3u(q), false).lost; } }
  // Всё, кроме первого, умножено на то, сколько клетка гасит: глаз берёт среднее между клетками, и пустая клетка или стенка своего света и цвета в него не вносит.
  textureStore(haze, c, vec4f(own.stops, own.stops * exp(-1.5 * field.size * way) * within(field.size * own.lost), own.ahead, own.lost)); textureStore(smog, c, vec4f(own.glints, 0));
  // Слой гасит столько же, сколько те же крупинки на лету, кроме света, посланного вперёд: он прошёл насквозь.
  let i = nodeOf(c); var shut = 0f; var tint = vec3f(0); for (var k = 0u; k < 8u; k++) { let f = floats[k]; let s = max(cells[i].film.kg[k], 0f) / (field.size * field.size) * f.stops * (1 - f.glints.g * f.ahead); shut += s; tint += s * floats[k].tint.rgb; }
  textureStore(rug, c, vec4f(tint / max(shut, 1e-9), 1 - exp(-shut)));
}
