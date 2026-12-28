// Самое близкое к источнику препятствие вокруг каждой клетки карты: в трёх клетках и в шести. По ним свет на краю тени
// раскладывается по слоям: луч, который лёг на само препятствие, не должен подсветить тень рядом с ним.
@group(0) @binding(8) var<storage, read_write> first: array<f32>; // пять карт подряд: своё, два промежуточных, в трёх клетках, в шести
override down: bool;
@compute @workgroup_size(8, 8) fn main(@builtin(global_invocation_id) id: vec3u) {
  let n = i32(eye.rays); if (id.x >= u32(n) || id.y >= u32(n)) { return; } let c = vec2i(id.xy); let all = n * n; var near = vec2f(1e9);
  for (var k = -6; k <= 6; k++) {
    let q = clamp(c + select(vec2i(k, 0), vec2i(0, k), down), vec2i(0), vec2i(n - 1)); let i = q.x + n * q.y;
    let v = select(vec2f(first[i]), vec2f(first[i + all], first[i + 2 * all]), down); near = vec2f(select(near.x, min(near.x, v.x), abs(k) <= 3), min(near.y, v.y));
  }
  let to = c.x + n * c.y + select(1, 3, down) * all; first[to] = near.x; first[to + all] = near.y;
}
