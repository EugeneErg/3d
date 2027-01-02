@group(0) @binding(2) var<storage, read_write> seen: array<vec4f>; // w – наполненность, сглаженная по соседям
@group(0) @binding(4) var<storage, read_write> flow: array<vec4f>;
@group(0) @binding(5) var<storage, read_write> before: array<vec4f>;
@group(0) @binding(6) var<storage, read_write> ease: array<vec4f>; // z, w – черновик
@group(0) @binding(8) var<storage, read_write> room: array<vec4f>;
override twice = 0;
// Наполненность вокруг клетки. По одной клетке мерить нельзя: в ней восемь случайных частиц. Сглаживаем дважды:
// неровность мельче четырёх клеток – не рельеф, а разброс частиц, и давление не должно на неё отвечать.
// Воду считаем всю, и ту, что сжата: она весит, и поверхность над ней выше. Не считали бы – правка объёма поднимала бы её даром, и тонкий слой разгонялся бы вечно.
// Кого спросить в стороне o. За стенкой зёрна – зеркало тех, что перед ней: стенку вовсе не считать – и поверхность тонкого слоя вышла бы ниже настоящей, а с ней вес и трение, на две пятых.
fn beside_(c: vec3u, o: vec3i) -> vec3i {
  var r = o; if (world.loose > 0) { for (var a = 0; a < 3; a++) { var e = vec3i(0); e[a] = o[a]; if (o[a] != 0 && shut_(vec3i(c) + e)) { r[a] = 0; } } } return vec3i(c) + r;
}
fn shut_(q: vec3i) -> bool { return any(q < vec3i(0)) || any(q >= vec3i(world.cells)) || before[node(vec3u(q))].w == SOLID; }
fn level(c: vec3u) -> f32 {
  var sum = 0f; var n = 0f;
  for (var k = 0; k < 27; k++) {
    let o = vec3i(k % 3, (k / 3) % 3, k / 9) - 1; let q = beside_(c, o);
    if (any(q < vec3i(0)) || any(q >= vec3i(world.cells))) { continue; }
    let j = node(vec3u(q));
    if (before[j].w == SOLID) { continue; }
    let w = f32((2 - abs(o.x)) * (2 - abs(o.y)) * (2 - abs(o.z)));
    sum += w * select(flow[j].w, ease[j].w, twice == 1); n += w;
  }
  return sum / max(n, 1f);
}
// То же рядом с телами: сколько воды в том месте, которое тело ей оставило. Поверхность тогда идёт сквозь тело на уровне воды, будто его нет, а не обтекает его сухой верх:
// иначе вода у двух боков доски стояла бы для сетки на разной высоте, и доска сама съезжала бы с места на место.
struct Rest { water: f32, space: f32 }
fn restOf(j: u32) -> Rest { if (twice == 1) { return Rest(ease[j].w, ease[j].z); } let all = flow[j].w; let firm = all - max(room[j].w, 0f); return Rest(all - firm, max(1 - firm, 0f)); }
fn aside(c: vec3u) -> Rest {
  var r = Rest(0, 0); var n = 0f;
  for (var k = 0; k < 27; k++) {
    let o = vec3i(k % 3, (k / 3) % 3, k / 9) - 1; let q = beside_(c, o); if (any(q < vec3i(0)) || any(q >= vec3i(world.cells))) { continue; } let j = node(vec3u(q)); if (before[j].w == SOLID) { continue; }
    let w = f32((2 - abs(o.x)) * (2 - abs(o.y)) * (2 - abs(o.z))); let s = restOf(j); r.water += w * s.water; r.space += w * s.space; n += w;
  }
  return Rest(r.water / max(n, 1f), r.space / max(n, 1f));
}
const TIGHT = 0.01; // места воде почти не осталось: это глубина тела, для давления там всё полно
@compute @workgroup_size(4, 4, 4) fn main(@builtin(global_invocation_id) c: vec3u) {
  if (any(c > world.cells)) { return; }
  let i = node(c); var l = 0f;
  if (world.homes.y != 0) { let r = aside(c); if (twice == 0) { ease[i].z = r.space; ease[i].w = r.water; return; } l = select(1f, r.water / max(r.space, TIGHT), r.space > TIGHT); }
  else { l = level(c); if (twice == 0) { ease[i].w = l; return; } }
  seen[i].w = l;
  // Где вода, а где газ, решает та же наполненность, по которой мерится поверхность. Если спрашивать двумя способами,
  // давление на границе врёт и вечно подталкивает воду. Частицы вне воды – брызги: летят свободно.
  if (before[i].w == LIQUID || before[i].w == AIR) { before[i].w = select(AIR, LIQUID, l > 0.5); }
}
