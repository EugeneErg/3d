// Ветер переносит вещество, тепло и туман через грани: сколько ушло из одной клетки, столько пришло в другую.
@group(0) @binding(3) var<storage, read_write> gale: array<vec4f>;
@group(0) @binding(4) var<storage, read_write> wind: array<vec4f>;
@group(0) @binding(5) var<storage, read_write> before: array<vec4f>;
@group(0) @binding(7) var<storage, read_write> lift: array<vec4f>;
const FOG = 9u;
override parts = 1f;
fn foggy(i: u32) -> f32 { var m = cells[i].grain; return massOf(&m); }
// Сколько в кубическом размере клетки каждого вещества, тепла и тумана. Читаем разом: на грань их нужно по три.
fn thick(i: u32) -> array<f32, FOG + 1> {
  var o: array<f32, FOG + 1>; let per = 1 / max(lift[i].z, 0.25);
  for (var k = 0u; k < world.kinds; k++) { o[k] = cells[i].body.kg[k] * per; } o[HEAT] = cells[i].body.heat * per; o[FOG] = foggy(i) * per; return o;
}
@compute @workgroup_size(4, 4, 4) fn main(@builtin(global_invocation_id) c: vec3u) {
  if (any(c >= world.cells)) { return; }
  let i = node(c); let st = stride(); let per = world.lapse / parts / world.size;
  for (var a = 0u; a < 3u; a++) {
    if (c[a] == 0u || gale[i][a] <= 0) { continue; }
    let j = i - st[a]; let u = wind[i][a] * per;
    if (before[i].w == SOLID) {
      // Щель под крышкой: наружу уходит то, что в клетке, внутрь идёт воздух комнаты.
      var m = cells[j].body; var f = u * lift[j].w;
      if (u < 0) { m = breath(1f); f = u; }
      for (var k = 0u; k < world.kinds; k++) { if (m.kg[k] != 0) { leave(j, BODY, k, m.kg[k] * f); } }
      leave(j, BODY, HEAT, m.heat * f);
      if (u > 0) { for (var k = 0u; k < world.kinds; k++) { if (cells[j].grain.kg[k] > 0) { leave(j, GRAIN, k, cells[j].grain.kg[k] * f); } } }
      continue;
    }
    let goes = u > 0; let src = select(i, j, goes); let dst = select(j, i, goes);
    let f = abs(u) * lift[src].w * max(lift[src].z, 0.25);
    if (f == 0) { continue; }
    // Через грань идёт не среднее по клетке, а то, что у грани (van Leer, 1974). Наклон один на всю смесь:
    // иначе по дороге она меняла бы состав.
    var from_ = thick(src); var to = thick(dst); var slope = 0f; let past = select(i + st[a], j - min(st[a], j), goes);
    let inside = select(c[a] + 1u < world.cells[a], c[a] > 1u, goes);
    if (inside && gassy(before[past].w)) {
      slope = 2f; var same = true; var behind = thick(past);
      for (var k = 0u; k <= FOG; k++) {
        if (k < HEAT && k >= world.kinds) { continue; }
        let x = from_[k]; let d = to[k] - x; let b = x - behind[k];
        if (abs(d) <= 1e-4 * abs(x) || x == 0) { continue; }
        same = false;
        if (b * d <= 0) { slope = 0; break; }
        slope = min(slope, 2 * b / (d + b));
      }
      // Вместе с пределом оттока 0,6 это не даёт клетке отдать больше, чем в ней есть.
      var top = 1f;
      for (var k = 0u; k <= FOG; k++) { if (k < HEAT && k >= world.kinds) { continue; } let x = max(from_[k], 0f); let d = to[k] - x; if (d > 0) { top = min(top, 0.6 * x / d); } }
      slope = select(slope * 0.5 * (1 - min(f / max(lift[src].z, 0.25), 1f)), 0f, same); slope = min(slope, top);
    }
    for (var k = 0u; k <= FOG; k++) {
      if (k < HEAT && k >= world.kinds) { continue; }
      let x = from_[k]; let v = (x + slope * (to[k] - x)) * f;
      if (v <= 0 && k != HEAT) { continue; } // тепло крупинок меряем от их плавления, и в пыльном воздухе оно бывает меньше нуля
      if (k == FOG) { let all = foggy(src); for (var q = 0u; q < world.kinds; q++) { let kg = cells[src].grain.kg[q]; if (kg > 0) { carry(src, GRAIN, dst, GRAIN, q, v * kg / all); } } } else { carry(src, BODY, dst, BODY, k, v); }
    }
  }
}
