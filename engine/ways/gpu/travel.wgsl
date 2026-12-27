// Частица едет и упирается в стенки. Одно место на всех, кто её двигает.
@group(0) @binding(1) var<storage, read_write> place: array<vec4f>;
@group(0) @binding(8) var<storage, read_write> room: array<vec4f>;
struct Trip { at: vec3f, hit: vec3u }
fn travel(start: vec3f, way: vec3f) -> Trip {
  var t = Trip(start, vec3u(0));
  let top = vec3f(world.cells) * world.size; let gap = world.size * 0.02;
  let parts = min(1u + u32(length(way) / world.size * 2), 8u);
  let hop = way / f32(parts);
  for (var c = 0u; c < 3u; c++) {
    for (var k = 0u; k < parts; k++) {
      let was = t.at[c]; t.at[c] += hop[c];
      let out = t.at[c] < gap || t.at[c] > top[c] - gap;
      let wall = room[node(cellOf(t.at))].x;
      if (out || wall == 1 || (wall == 2 && world.mesh > 0)) {
        // Останавливается у самой грани клетки, а не там, где застал шаг.
        let edge = select(floor(was / world.size) * world.size + gap, (floor(was / world.size) + 1) * world.size - gap, hop[c] > 0);
        t.at[c] = clamp(edge, gap, top[c] - gap); t.hit[c] = 1u; break;
      }
    }
  }
  return t;
}
// За краем мира частицы больше нет: её уносит далеко, а массу снимает warm.
const GONE = -1000f;
fn settleAt(x: vec3f) -> vec3f { return select(x, vec3f(0, GONE, 0), room[node(cellOf(x))].x == 2); }
