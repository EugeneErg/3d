// Расслоение. Внутри клетки у всех жидкостей скорость одна, и капле масла в воде всплыть нечем: оставалась бы каша. Поэтому у частицы есть свой ход сквозь чужую жидкость (модель смеси: Ren и др., 2014).
// Она – капля своего объёма. Ход умножен на долю чужой вокруг: сколько масла пошло вверх, столько воды вниз, и объём на месте. Кто растворяется друг в друге, не расходится никогда.
@group(0) @binding(4) var<storage, read_write> flow: array<vec4f>;
struct Side { bulk: f32, mass: f32, thick: f32, tension: f32 } // объём, масса, вязкость и натяжение, сложенные по объёму
fn add(s: ptr<function, Side>, m: ptr<function, Mix>, oily: f32, t: f32, w: f32) { for (var k = 0u; k < world.kinds; k++) { let kg = (*m).kg[k] * w; if (kg <= 0 || world.kind[k].oily != oily) { continue; } let v = kg * takes(k, t, 0f); (*s).bulk += v; (*s).mass += kg; (*s).thick += v * log(viscosityAt(k, t)); (*s).tension += v * world.kind[k].tension; } }
@compute @workgroup_size(64) fn main(@builtin(global_invocation_id) id: vec3u) {
  let p = id.x; if (p >= world.count || left_(place[p])) { return; } var m = mixes[p]; if (m.apart > 0 || m.jet > 0 || massOf(&m) <= 0) { return; }
  let own = world.kind[chief(&m)].oily; let x = place[p].xyz; let t = denseWarmth(&m); let s = spot(x, 3u); var mine = Side(0, 0, 0, 0); var other = mine;
  for (var k = 0u; k < 8u; k++) { let o = corner(k); let i = node(s.base + o); if (room[i].x != 0) { continue; } var there = poured(i); let w = share(o, s.part); add(&mine, &there, own, t, w); add(&other, &there, 1 - own, t, w); }
  if (other.bulk <= 0 || mine.bulk <= 0) { return; } let part = other.bulk / (mine.bulk + other.bulk); var around = mine; if (part > 0.5) { around = other; } // плывут капли той, которой меньше
  let extra = mine.mass / mine.bulk - other.mass / other.bulk; let g = pull(x); let most = length(g); let d = pow(6 * m.part * world.size * world.size * world.size / (world.rest * acos(-1f)), 1f / 3);
  let u = part * sails(d, abs(extra), around.mass / around.bulk, exp(around.thick / around.bulk), abs(mine.tension / mine.bulk - other.tension / other.bulk), most); // натяжение между ними – разность (Антонов, 1907)
  dodges = true; let way = g / max(most, 1e-6) * sign(extra) * min(u * world.dt, HOP * world.size); place[p] = vec4f(settleAt(travel(x, way).at), place[p].w);
}
