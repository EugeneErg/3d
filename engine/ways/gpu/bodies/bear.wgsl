// Толчок в каждом касании: вглубь нельзя, вдоль держит трение не сильнее доли от нажима (Кулон). Все касания считаются разом, поэтому масса тела
// делится между ними поровну (Tonge и др., 2012): сумма толчков тогда верна, и стопка не взрывается. Толчок накоплен и может убавиться, но не потянуть.
override task = 0u; // 0 – вернуть прошлые толчки, 1 – толчки шага, 2 – без возврата захода: он сдвинул тела, а скорости добавить не должен; здесь же отскок; 3 – как 1, но только касания с неподвижным
const FRAME = 1 / 60f; // за сколько секунд усредняем силу
const OVER = 1.9; // проходы делаем с запасом: масса, поделенная между касаниями поровну, сходится при любом меньше двух (верхняя релаксация)
const EASY = 0.02; const SLOWLY = 1f;
fn lazy(b: Body, i: u32, arm: vec3f, way: vec3f) -> f32 { if (b.light == 0) { return 0f; } return max(f32(atomicLoad(&crowd.jolt[i * JOLT + 6u])) / OVER, 1f) * (b.light + dot(way, cross(eased(b, cross(arm, way)), arm))); }
fn give(b: Body, i: u32, arm: vec3f, hit: vec3f) { if (b.light == 0) { return; } let v = hit * b.light; let w = eased(b, cross(arm, hit)); for (var k = 0u; k < 3u; k++) { atomicAdd(&crowd.jolt[i * JOLT + k], i32(round(v[k] * SPEEDS))); atomicAdd(&crowd.jolt[i * JOLT + 3u + k], i32(round(w[k] * SPINS))); } }
@compute @workgroup_size(64) fn main(@builtin(global_invocation_id) id: vec3u) {
  let p = id.x / EACH; if (p >= many()) { return; } let pair = pairs.list[p]; if (id.x % EACH >= pair.many) { return; } var t = touch[id.x]; let a = body[pair.a]; let b = body[pair.b]; if (task == 3 && a.light * b.light > 0) { return; } let n = t.way;
  let one = turned(a.turn, t.one) - n * a.round; let two = turned(b.turn, t.two) + n * b.round;
  // Отскочило в прошлый раз – удар окончен, накопленное к покою отношения не имеет.
  if (task == 0 && t.back > 0 && t.load > 0) { t.back = 0; t.load = 0; t.hold = vec3f(0); touch[id.x] = t; return; }
  if (task == 0) { let by = n * t.load + t.hold; t.press = mix(t.press, vec4f(by / yard.dt, 0), yard.dt / FRAME); touch[id.x] = t; give(a, pair.a, one, by); give(b, pair.b, two, -by); return; }
  let gap = dot(n, (a.at - b.at) + one - two); let u = a.speed + cross(a.spin, one) - b.speed - cross(b.spin, two); let k = lazy(a, pair.a, one, n) + lazy(b, pair.b, two, n); if (k <= 0) { return; }
  // Есть просвет – сближаться можно ровно на него. Уже зашли – расходимся, но медленно.
  var may = -gap / yard.dt; if (gap < 0) { may = select(0f, min(-gap * EASY / yard.dt, SLOWLY), task != 2); }
  if (task == 2 && t.back > 0 && t.load > 0) { may = t.back; }
  let load = max(t.load - (dot(u, n) - may) / k, 0f); let slip = u - n * dot(u, n); let s = length(slip); var hold = t.hold;
  if (s > 1e-9) { let way = slip / s; hold -= slip / (lazy(a, pair.a, one, way) + lazy(b, pair.b, two, way)); }
  hold *= min(1f, t.rubs * load / max(length(hold), 1e-20)); let hit = n * (load - t.load) + hold - t.hold; give(a, pair.a, one, hit); give(b, pair.b, two, -hit);
  t.load = load; t.hold = hold; touch[id.x] = t;
}
