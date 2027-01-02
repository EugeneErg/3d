// Давление: ни в одной клетке жидкости не прибывает и не убывает. Клетки двух цветов считаются по очереди.
@group(0) @binding(5) var<storage, read_write> before: array<vec4f>;
@group(0) @binding(6) var<storage, read_write> ease: array<vec4f>;
@group(0) @binding(7) var<storage, read_write> press: array<f32>;
@group(0) @binding(8) var<storage, read_write> room: array<vec4f>;
override colour = 0u; override haste = 1.86;
@compute @workgroup_size(4, 4, 4) fn main(@builtin(workgroup_id) w: vec3u, @builtin(local_invocation_id) id: vec3u) {
  let c = tileAt(w.x) + vec3u(id.x * 2u + ((id.y + id.z + colour) & 1u), id.yz);
  if (any(c >= world.cells)) { return; }
  let i = node(c);
  if (before[i].w != LIQUID) { return; }
  let st = stride(); let lo = ease[i];
  let hi = vec3f(ease[i + st.x].x, ease[i + st.y].y, ease[i + st.z].z);
  let sum = lo.x + lo.y + lo.z + hi.x + hi.y + hi.z;
  if (sum < 0.000001) { return; }
  let back = i - min(st, vec3u(i));
  let n = dot(lo.xyz, vec3f(press[back.x], press[back.y], press[back.z]))
        + dot(hi, vec3f(press[i + st.x], press[i + st.y], press[i + st.z]));
  // Несжимаема жидкость. Где один кусок, там раздвигать нечего – он и так жёсткий, – и давление просто продолжается от соседей: вокруг сухого куска его нет.
  press[i] += haste * ((n - select(lo.w, 0f, room[i].w <= DRY || sum < 0.001)) / sum - press[i]);
  if (world.loose > 0) { press[i] = max(press[i], 0f); } // зёрна толкают друг друга, но не тянут
}
