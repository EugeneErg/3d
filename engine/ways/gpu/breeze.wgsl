// Ветер толкает воду. Гребень мельче клетки воздуха не виден ему самому, поэтому связь – измеренный закон, как у трения о стенку.
// Склон, обращённый к ветру, он давит, за гребнем – тянет (Jeffreys, 1925): давление s·ρ·|U|·(U на наклон). Вдоль поверхности трёт, как о ровную стенку. Капле в полёте то же самое даёт сопротивление.
const SHELTER = 0.28; const SLICK = 1.5e-5;
const ABOVE = 4; // ветер меряем не у самой воды: там он уже обогнул волну
fn windAt(q: vec3i) -> vec3f { let i = node(vec3u(q)); let s = stride(); return 0.5 * (wind[i].xyz + vec3f(wind[i + s.x].x, wind[i + s.y].y, wind[i + s.z].z)); }
fn airy(q: vec3i) -> bool { return all(q >= vec3i(0)) && all(q < vec3i(world.cells)) && gassy(before[node(vec3u(q))].w); }
fn fullAt(q: vec3i, own: f32) -> f32 { if (any(q < vec3i(0)) || any(q >= vec3i(world.cells))) { return 0f; } let i = node(vec3u(q)); return select(seen[i].w, own, before[i].w == SOLID); }
@compute @workgroup_size(4, 4, 4) fn main(@builtin(global_invocation_id) c: vec3u) {
  if (any(c > world.cells)) { return; } let i = node(c); gale[i] = vec4f(0);
  if (any(c >= world.cells) || before[i].w != LIQUID || seen[i].z <= 0) { return; }
  let q = vec3i(c); var open = false; var g = vec3f(0); let own = seen[i].w;
  for (var a = 0u; a < 3u; a++) { var e = vec3i(0); e[a] = 1; open = open || airy(q + e) || airy(q - e); g[a] = fullAt(q - e, own) - fullAt(q + e, own); }
  if (!open) { return; }
  // Наружу от воды – туда, где её меньше; выше всего смотрим против тяжести.
  let n = g / max(length(g), 1e-6); let down = pull((vec3f(c) + 0.5) * world.size); let up = select(n, -normalize(down), length(down) > 1e-3);
  var air = vec3f(0); var found = false; for (var k = ABOVE; k > 0 && !found; k--) { let o = q + vec3i(round(up * f32(k))); if (airy(o)) { air = windAt(o); found = true; } }
  if (!found) { for (var k = 0u; k < 6u && !found; k++) { var e = vec3i(0); e[k % 3u] = select(-1, 1, k > 2u); if (airy(q + e)) { air = windAt(q + e); found = true; } } }
  let s = stride(); let me = 0.5 * (flow[i].xyz + vec3f(flow[i + s.x].x, flow[i + s.y].y, flow[i + s.z].z)); let u = air - me; let along_ = u - n * dot(u, n); let fast = length(along_);
  let part = calm() * world.dt / (world.density * world.size);
  gale[i] = vec4f(along_ / max(fast, 1e-6) * rub(max(fast, 1e-6), f32(ABOVE) * world.size, SLICK) * part / max(seen[i].z * clamp(own, 0.1, 1f), 0.05), -SHELTER * length(u) * dot(u, n) * part);
}
