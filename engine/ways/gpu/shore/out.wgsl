// Воде внутри тела места нет: частица, которая там оказалась, выходит через ближайшую грань. Здесь ищем, через какую; выпускает её stop.
@group(0) @binding(2) var<storage, read_write> blocks: array<Body>; // выпуклые части тел, какими их рисуют: к концу кадра
@group(0) @binding(4) var<storage, read_write> place: array<vec4f>;
@group(0) @binding(5) var<storage, read_write> shape: array<vec4f>;
@group(0) @binding(6) var<storage, read_write> seams: array<u32>;   // за гранью – то же тело; ноль – грань снаружи
@group(0) @binding(7) var<storage, read_write> doors: array<vec4f>; // куда выходить и сколько осталось, м; ноль – частица снаружи
struct Door { way: vec3f, deep: f32 } // куда и сколько до выхода
fn nearer(a: Door, b: Body, k: u32, r: vec3f) -> Door { let s = shape[k]; let deep = s.w - dot(s.xyz, r); if (seams[k] != 0 || deep < 0 || deep >= a.deep) { return a; } return Door(turned(b.turn, s.xyz), deep); }
const FAR = 1e9;
fn doorOf(h: Hulk, y: vec3f) -> Door {
  var door = Door(vec3f(0), FAR); var inside = false;
  for (var i = h.first; i < h.first + h.many && !inside; i++) {
    let b = blocks[i]; let d = y - b.at; if (dot(d, d) > b.reach * b.reach) { continue; } let r = back(b.turn, d);
    if (b.planes.y == 0) { let far = length(r); return Door(turned(b.turn, r / max(far, 1e-9)), b.round - far); }
    inside = true; for (var k = b.planes.x; k < b.planes.x + b.planes.y && inside; k++) { inside = dot(shape[k].xyz, r) <= shape[k].w; }
    if (inside) { for (var k = b.planes.x; k < b.planes.x + b.planes.y; k++) { door = nearer(door, b, k, r); } }
  }
  if (!inside || door.deep < FAR) { return door; }
  // Часть целиком внутри тела: выход ищем среди граней остальных.
  for (var i = h.first; i < h.first + h.many; i++) { let b = blocks[i]; let r = back(b.turn, y - b.at); for (var k = b.planes.x; k < b.planes.x + b.planes.y; k++) { door = nearer(door, b, k, r); } }
  return door;
}
fn exit(p: u32) -> vec4f {
  let x = place[p].xyz; let who = atomicLoad(&clump[slot(node(cellOf(x)), KEY)]); if (left_(place[p]) || who == 0) { return vec4f(0); }
  let h = hulks[who - 1]; let door = doorOf(h, h.goal + turned(h.aim, back(h.turn, x - h.at))); if (door.deep <= 0 || door.deep >= FAR) { return vec4f(0); }
  return vec4f(turned(h.turn, back(h.aim, door.way)), door.deep);
}
@compute @workgroup_size(64) fn main(@builtin(global_invocation_id) id: vec3u) { if (id.x < world.count) { doors[id.x] = exit(id.x); } }
