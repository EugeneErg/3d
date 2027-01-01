// Трение, поиск. Каждый слой тянут соседи: тянут тем сильнее, чем быстрее едут мимо. Ищем скорости, при которых всё это уже выполнено к концу шага (неявный шаг):
// тогда вязкость может быть любой, а трение только выравнивает. Сдвиг в клетке и на ребре – обе его половины, ∂u/∂y + ∂v/∂x: твёрдый поворот капли не тормозится (Batty и Bridson, 2008).
// Уравнения – наименьшее потерь, поэтому обход по очереди к ответу только приближает. За раз – грани одного направления и одного цвета.
override axis = 0u; override colour = 0u;
// Вязкость на ребре между четырьмя клетками: сопротивления подряд (Патанкар, 1980). Одинакова, с какой стороны ни смотри.
fn edge(i: u32, j: u32, k: u32, l: u32) -> f32 { return 4 / (1 / max(ease[i].w, 1e-10) + 1 / max(ease[j].w, 1e-10) + 1 / max(ease[k].w, 1e-10) + 1 / max(ease[l].w, 1e-10)); }
fn at(c: vec3i, a: u32) -> f32 { return select(0f, flow[node(vec3u(c))][a], free(c, a)); }
@compute @workgroup_size(4, 4, 4) fn main(@builtin(workgroup_id) w: vec3u, @builtin(local_invocation_id) id: vec3u) {
  let c = tileAt(w.x) + vec3u(id.x * 2u + ((id.y + id.z + colour) & 1u), id.yz); let a = axis;
  if (any(c >= world.cells)) { return; }
  let i = node(c); let q = vec3i(c); let e = along(a);
  if (ease[i][a] <= 0 || !(wet(q) || wet(q - e))) { return; }
  let me = layer(q, a); if (me.density == 0 || me.density >= HEAVY) { return; }
  let own = before[i][a]; let k = world.dt / (world.size * world.size); var pull_ = 0f; var tied = 0f;
  // Вдоль: слой растягивается и сжимается.
  for (var s = 0; s < 2 && !me.firm; s++) {
    let o = select(-e, e, s == 1); let cell = select(q - e, q, s == 1); if (!wet(cell)) { continue; }
    let to = q + o; if (free(to, a) && layer(to, a).firm) { continue; } // спереди и сзади твёрдого не трение, а давление
    let t = 2 * ease[node(vec3u(cell))].w * k; tied += t; pull_ += t * at(to, a);
  }
  // Поперёк: соседние слои едут мимо.
  for (var n = 0u; n < 6u; n++) {
    let b = n % 3u; if (b == a) { continue; } let up = n > 2u; let o = along(b); let r = q + select(-o, o, up);
    if (!(wet(q) && wet(q - e) && wet(r) && wet(r - e))) { continue; }
    let he = layer(r, a); if (he.density == 0 || (me.firm && he.firm)) { continue; }
    var t: f32; var turn = 0f;
    if (me.firm || he.firm) {
      var liquid = me; if (me.firm) { liquid = he; }
      t = liquid.density * grip(liquid, select(q, r, me.firm), a, before[he.i][a] - own, max(walls[liquid.i].w, walls[liquid.j].w)) * world.dt / world.size;
    } else {
      t = edge(me.i, me.j, he.i, he.j) * k; let f = select(q, r, up); let g = f - e;
      if (!layer(f, b).firm && !layer(g, b).firm) { turn = select(-1f, 1f, up) * (at(f, b) - at(g, b)); }
    }
    tied += t; pull_ += t * (flow[he.i][a] + turn);
  }
  tied += walls[i][a]; if (tied == 0) { return; }
  // Насколько перешагивать ответ: чем сильнее грань привязана к соседям, тем дальше (Young, 1954).
  let share = (tied - walls[i][a]) / (me.density + tied); let haste = 2 / (1 + sqrt(1 - share * share));
  flow[i][a] += haste * ((me.density * own + pull_) / (me.density + tied) - flow[i][a]);
}
