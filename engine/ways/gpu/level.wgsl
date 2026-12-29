@group(0) @binding(2) var<storage, read_write> seen: array<vec4f>; // w – наполненность, сглаженная по соседям
@group(0) @binding(4) var<storage, read_write> flow: array<vec4f>;
@group(0) @binding(5) var<storage, read_write> before: array<vec4f>;
@group(0) @binding(6) var<storage, read_write> ease: array<vec4f>; // z, w – черновик
@group(0) @binding(8) var<storage, read_write> room: array<vec4f>;
override twice = 0;
// Наполненность вокруг клетки. По одной клетке мерить нельзя: в ней восемь случайных частиц. Сглаживаем дважды:
// неровность мельче четырёх клеток – не рельеф, а разброс частиц, и давление не должно на неё отвечать.
// Но набитое сильнее разброса – уже сжатая вода: считаем всю, иначе тонкая струя, упав, осталась бы комком.
fn level(c: vec3u) -> f32 {
  var sum = 0f; var n = 0f;
  for (var k = 0; k < 27; k++) {
    let o = vec3i(k % 3, (k / 3) % 3, k / 9) - 1; let q = vec3i(c) + o;
    if (any(q < vec3i(0)) || any(q >= vec3i(world.cells))) { continue; }
    let j = node(vec3u(q));
    if (before[j].w == SOLID) { continue; }
    let w = f32((2 - abs(o.x)) * (2 - abs(o.y)) * (2 - abs(o.z)));
    sum += w * select(min(flow[j].w, 1f) + max(flow[j].w - 1 - SCATTER, 0f), ease[j].w, twice == 1); n += w;
  }
  return sum / max(n, 1f);
}
// То же рядом с телами: сколько воды в том месте, которое тело ей оставило. Поверхность тогда идёт сквозь тело на уровне воды, будто его нет, а не обтекает его сухой верх:
// иначе вода у двух боков доски стояла бы для сетки на разной высоте, и доска сама съезжала бы с места на место.
struct Rest { water: f32, space: f32 }
fn restOf(j: u32) -> Rest { if (twice == 1) { return Rest(ease[j].w, ease[j].z); } let all = flow[j].w; let firm = all - max(room[j].w, 0f); return Rest(max(min(all, 1f) + max(all - 1 - SCATTER, 0f) - firm, 0f), max(1 - firm, 0f)); }
fn aside(c: vec3u) -> Rest {
  var r = Rest(0, 0); var n = 0f;
  for (var k = 0; k < 27; k++) {
    let o = vec3i(k % 3, (k / 3) % 3, k / 9) - 1; let q = vec3i(c) + o; if (any(q < vec3i(0)) || any(q >= vec3i(world.cells))) { continue; } let j = node(vec3u(q)); if (before[j].w == SOLID) { continue; }
    let w = f32((2 - abs(o.x)) * (2 - abs(o.y)) * (2 - abs(o.z))); let s = restOf(j); r.water += w * s.water; r.space += w * s.space; n += w;
  }
  return Rest(r.water / max(n, 1f), r.space / max(n, 1f));
}
const TIGHT = 0.01; // места воде почти не осталось: это глубина тела, для давления там всё полно
@compute @workgroup_size(4, 4, 4) fn main(@builtin(global_invocation_id) c: vec3u) {
  if (any(c > world.cells)) { return; }
  let i = node(c); var l = 0f;
  if (world.homes.y == BODILY) { let r = aside(c); if (twice == 0) { ease[i].z = r.space; ease[i].w = r.water; return; } l = select(1f, r.water / max(r.space, TIGHT), r.space > TIGHT); }
  else { l = level(c); if (twice == 0) { ease[i].w = l; return; } }
  seen[i].w = l;
  // Где вода, а где газ, решает та же наполненность, по которой мерится поверхность. Если спрашивать двумя способами,
  // давление на границе врёт и вечно подталкивает воду. Частицы вне воды – брызги: летят свободно.
  if (before[i].w == LIQUID || before[i].w == AIR) { before[i].w = select(AIR, LIQUID, l > 0.5); }
}
