// Давление ветра: сколько пришло, столько ушло. Клетки двух цветов по очереди, как у жидкости.
override colour = 0u; override haste = 1.8;
@compute @workgroup_size(4, 4, 4) fn main(@builtin(global_invocation_id) c: vec3u) {
  if (any(c >= world.cells) || ((c.x + c.y + c.z) & 1u) != colour) { return; }
  let i = node(c);
  if (before[i].w != AIR) { return; }
  let st = stride(); let lo = gale[i]; let hi = vec3f(gale[i + st.x].x, gale[i + st.y].y, gale[i + st.z].z);
  let sum = lo.x + lo.y + lo.z + hi.x + hi.y + hi.z;
  if (sum < 0.000001) { return; }
  let back = i - min(st, vec3u(i));
  let n = dot(lo.xyz, vec3f(lift[back.x].x, lift[back.y].x, lift[back.z].x)) + dot(hi, vec3f(lift[i + st.x].x, lift[i + st.y].x, lift[i + st.z].x));
  lift[i].x += haste * ((n - lo.w) / sum - lift[i].x);
}
