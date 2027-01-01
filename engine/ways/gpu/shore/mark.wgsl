// Точка тела в мире. bulk – сколько она вытесняет, частиц: свой объём или тот, что занимает её частица тепла.
@group(0) @binding(2) var<storage, read_write> mixes: array<Mix>;
struct Mark { x: vec3f, bulk: f32, r: u32, inside: bool }
fn markOf(p: u32) -> Mark {
  let q = points.list[p]; if (q.who == NONE) { return Mark(vec3f(0), 0, 0, false); }
  let h = halfway(q.who); let x = h.at + turned(h.turn, q.at); let top = vec3f(world.cells) * world.size;
  var bulk = q.bulk / grainBulk(); if (q.bulk < 0) { bulk = mixes[q.mate].part; } return Mark(x, bulk, q.who, all(x > vec3f(0)) && all(x < top));
}
