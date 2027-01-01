// Трение, конец. Прошлое давление забираем назад: полное найдёт решатель. Кусок узнаёт своё из before: сколько прибавило ему трение.
@compute @workgroup_size(4, 4, 4) fn main(@builtin(global_invocation_id) c: vec3u) {
  if (any(c > world.cells)) { return; }
  let i = node(c); let q = vec3i(c); var u = flow[i]; var by = vec3f(0);
  for (var a = 0u; a < 3u; a++) {
    if (ease[i][a] <= 0 || !(wet(q) || wet(q - along(a)))) { continue; }
    by[a] = select(0f, u[a] - before[i][a], taken(i, a) >= 0.5); u[a] += pushedBy(i, a);
  }
  flow[i] = u; before[i] = vec4f(by, before[i].w);
}
