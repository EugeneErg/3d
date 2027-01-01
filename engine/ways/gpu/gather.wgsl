// Сетка возвращает движение частицам, и они едут. Стенки не пускают. Частица над поверхностью – брызга: летит сама.
@group(0) @binding(2) var<storage, read_write> motion: array<vec4f>;
@group(0) @binding(3) var<storage, read_write> seen: array<vec4f>;
@group(0) @binding(4) var<storage, read_write> flow: array<vec4f>;
const THIRD = 1f / 3;
@group(0) @binding(6) var<storage, read_write> mixes: array<Mix>;
// Сплошная струя: её частицу ведёт не сетка – нить бывает тоньше клетки, – а закон струи (stretched). Поперёк струя стягивается как 1/√v: сколько прошло сверху, столько и снизу.
// Коснулась воды, стенки или тела – дальше она обычная вода.
@group(0) @binding(5) var<storage, read_write> before: array<vec4f>;
fn pour_(p: u32, m: ptr<function, Mix>) {
  let x = place[p].xyz; let g = pull(x); let most = max(length(g), 1e-6); let down = g / most; let v = vec3f(motion[p * 3u].x, motion[p * 3u + 1u].x, motion[p * 3u + 2u].x); let all = blend(m, denseWarmth(m)); let own = all.viscosity / all.density;
  let was = max(dot(v, down), 0.001); let across = v - dot(v, down) * down; let a = stretched(was, own, most); let now = was + a * world.dt; let narrow = sqrt(was / now);
  dodges = true; let t = travel(x, down * 0.5 * (was + now) * world.dt + across * 2 * was / a * (1 - narrow)); let u = down * now + across * stretched(now, own, most) / a * narrow * narrow * narrow;
  for (var c = 0u; c < 3u; c++) { motion[p * 3u + c] = vec4f(u[c], 0, 0, 0); } place[p] = vec4f(settleAt(t.at), length(t.at - x) / world.dt);
  let i = node(cellOf(t.at)); if (any(t.hit != vec3u(0)) || before[i].w == LIQUID || flow[i].w > max(room[i].w, 0f)) { mixes[p].jet = 0; }
}
@compute @workgroup_size(64) fn main(@builtin(global_invocation_id) id: vec3u) {
  let p = id.x;
  if (p >= world.count || left_(place[p])) { return; }
  var m = mixes[p]; if (m.apart > 0) { return; } dodges = true; // ту, что едет с телом, ведёт берег
  if (m.jet > 0) { pour_(p, &m); return; }
  let x = place[p].xyz; var v = vec3f(0); let deep = under(x); let own = pull(x) * world.dt;
  for (var c = 0u; c < 3u; c++) {
    let s = spot(x, c);
    var now = 0f; var slope = vec3f(0);
    for (var k = 0u; k < 8u; k++) {
      let o = corner(k); let i = node(s.base + o); let u = flow[i][c];
      let w = mix(1 - s.part, s.part, vec3f(o)); let sign = vec3f(o) * 2 - 1;
      now += w.x * w.y * w.z * u;
      slope += u * sign * vec3f(w.y * w.z, w.x * w.z, w.x * w.y);
    }
    v[c] = mix(motion[p * 3u + c].x + own[c], now, deep);
    motion[p * 3u + c] = vec4f(v[c], slope / world.size * deep);
  }
  // Едем со скоростью середины пути, а не начала: иначе в каждом повороте частицу относило бы наружу.
  let way = mix(v, stream(travel(x, v * 0.5 * world.dt).at), deep);
  let t = travel(x, way * world.dt);
  // Капля, что лежит на стенке отдельно от большой воды, – плёнка толщиной в частицу: летит сама, но стенка её держит.
  var hold = 0f; if (deep < 1 && any(t.hit == vec3u(1u))) { let all = blend(&m, denseWarmth(&m)); hold = (1 - deep) * filmed(all.viscosity / all.density, world.size * pow(world.rest, -THIRD)) * world.dt; }
  for (var c = 0u; c < 3u; c++) { if (t.hit[c] == 1u) { motion[p * 3u + c].x = 0; } else { motion[p * 3u + c].x /= 1 + hold; } }
  place[p] = vec4f(settleAt(t.at), length(t.at - x) / world.dt); // сколько проехала на деле: лежащую на дне тяжесть лишь прижимает
}
