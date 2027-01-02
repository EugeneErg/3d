// Трение, конец. Прошлое давление забираем назад: полное найдёт решатель. Грань тела снова такая, какой была до поиска, – только тело теперь едет с трением.
@compute @workgroup_size(4, 4, 4) fn main(@builtin(global_invocation_id) c: vec3u) {
  if (any(c > world.cells)) { return; }
  let i = node(c); let q = vec3i(c); var u = flow[i]; let who = owner_(i);
  for (var a = 0u; a < 3u; a++) {
    if (ease[i][a] <= 0 || !(wet(q) || wet(q - along(a)))) { continue; }
    if (who == 0 || taken(i, a) == 0) { u[a] += pushedBy(i, a); continue; }
    let r = u32(who - 1); let now = goes(c, r, a, HAUL); let more = taken(i, a) * (now - goes(c, r, a, START)); if (!shared_(i, a)) { u[a] = walls[i][a] + more; continue; }
    if (taken(i, a) >= 0.5) { let was = walls[i][a]; u[a] = was + held_(i, a, was - before[i][a]) * (now - was); }
    u[a] = mixed(c, i, a, u[a] + lone(i, a)) + more;
  }
  flow[i] = u;
}
