// Какую долю своего газа клетка отдаст за шаг. Больше, чем есть, она отдать не может: тогда ветер чуть отстаёт.
override parts = 1f; // на сколько частей делим шаг: быстрый газ пролетает несколько клеток
@compute @workgroup_size(4, 4, 4) fn main(@builtin(global_invocation_id) c: vec3u) {
  if (any(c >= world.cells)) { return; }
  let i = node(c); let st = stride(); var out = 0f;
  if (!gassy(before[i].w)) { return; }
  for (var a = 0u; a < 3u; a++) {
    if (gale[i][a] > 0) { out += max(-wind[i][a], 0f); }
    if (gale[i + st[a]][a] > 0) { out += max(wind[i + st[a]][a], 0f); }
  }
  out *= world.lapse / parts / world.size / max(lift[i].z, 0.25);
  lift[i].w = min(1f, 0.6 / max(out, 0.000001)) / max(lift[i].z, 0.25);
}
