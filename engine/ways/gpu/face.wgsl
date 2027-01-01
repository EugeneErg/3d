// Грань частицы куска: где у этого места твёрдого проходит поверхность. xyz – куда она смотрит, длина – доля застывшего, с которой грань мерили,
// плюс единица у грани острой (положенной, застывшей, сломанной) и плюс три у талой; w – как далеко она от частицы, м. Ноль – частица внутри. Грань рождается от события, а не подбирается по соседям каждый шаг:
// поэтому застывшая волна остаётся волной, а сломанное – ровным.
@group(0) @binding(7) var<storage, read_write> shape: array<vec4f>;
const SHARP = 1f; const MELTED = 3f;
const LAYER = 0.5; // частица занимает полклетки
// Сколько здесь твёрдого, доля. За стенкой его столько же, сколько рядом с ней.
var<private> whose: i32; var<private> mine: i32; // ключ своего куска: чужой, даже вплотную, – не продолжение
fn own_(i: u32) -> f32 { let s = seat(i, mine); if (s == SEATS) { return 0f; } return f32(atomicLoad(&clump[slot(i, s * SEAT + BULK_)])); }
fn stock(x: vec3f) -> f32 {
  let s = spot(x, 3u); let own = node(cellOf(x)); var v = 0f;
  for (var k = 0u; k < 8u; k++) { let o = corner(k); let i = node(s.base + o); v += share(o, s.part) * own_(select(i, own, room[i].x == 1)); }
  return v / (STAMP * world.rest);
}
fn wet(x: vec3f) -> f32 {
  let s = spot(x, 3u); let own = node(cellOf(x)); var v = 0f;
  for (var k = 0u; k < 8u; k++) { let o = corner(k); let i = node(s.base + o); v += share(o, s.part) * seen[select(i, own, room[i].x == 1)].w; }
  return v;
}
// Насколько быстро и куда убывает, на клетку.
fn fall(x: vec3f, solid: bool) -> vec3f {
  var g = vec3f(0); let h = 0.5 * world.size;
  for (var a = 0u; a < 3u; a++) { var e = vec3f(0); e[a] = h; g[a] = select(wet(x - e) - wet(x + e), stock(x - e) - stock(x + e), solid); }
  return g;
}
// За гранью – частица того же куска. Смотрим на саму частицу, а не на наполненность клеток: та зависит от того, как кусок лёг на сетку, и грани падающего куска пропадали бы.
// Одно условие и на рождение грани, и на смерть: с разными она мигала бы каждый шаг.
const AHEAD = 0.3; const REACH = 0.9;
fn overgrown(x: vec3f, n: vec3f) -> bool {
  let c = vec3i(cellOf(x));
  for (var k = 0; k < 27; k++) {
    let q = c + vec3i(k % 3, (k / 3) % 3, k / 9) - 1; if (any(q < vec3i(0)) || any(q >= vec3i(world.cells))) { continue; }
    var j = atomicLoad(&touch[first(node(vec3u(q)))]);
    for (var m = 0; m < 64 && j > 0; m++) {
      let o = u32(j - 1); j = atomicLoad(&touch[note(o, 0u)]); let d = (place[o].xyz - x) / world.size; let far = dot(d, n);
      if (far > AHEAD && far < REACH && length(d - far * n) < BESIDE && piece(o) == whose) { return true; }
    }
  }
  return false;
}
fn wallNear(x: vec3f) -> vec4f {
  let c = cellOf(x); var best = vec4f(0, 0, 0, 1);
  for (var k = 0u; k < 6u; k++) {
    let a = k % 3u; let up = k > 2u; if (!up && c[a] == 0u) { continue; } let i = node(c); let j = select(i - stride()[a], i + stride()[a], up);
    if (room[j].x != 1) { continue; } let far = abs(f32(c[a]) + f32(up) - x[a] / world.size);
    if (far < best.w) { var n = vec3f(0); n[a] = select(-1f, 1f, up); best = vec4f(n, far); }
  }
  return best;
}
// За стенку твёрдое не растёт: сколько до неё по направлению грани, м. Кончается там же, где travel останавливает тело, – на SKIN раньше. Иначе застывшая под телом капля каждый раз поднимала бы его, как домкрат.
fn within_(x: vec3f, n: vec3f, far: f32) -> f32 {
  let c = cellOf(x); var most = far;
  for (var a = 0u; a < 3u; a++) {
    if (abs(n[a]) < 0.001) { continue; } let up = n[a] > 0; if (!up && c[a] == 0u) { continue; } let i = node(c);
    if (room[select(i - stride()[a], i + stride()[a], up)].x == 1) { most = min(most, max(abs(f32(c[a]) + f32(up) - x[a] / world.size) - SKIN, 0f) * world.size / abs(n[a])); }
  }
  return most;
}
@compute @workgroup_size(64) fn main(@builtin(global_invocation_id) id: vec3u) {
  let p = id.x; if (piece(p) <= 0) { if (p < world.count) { shape[p * FACET] = vec4f(0); shape[p * FACET + 1u] = vec4f(place[p].xyz, 0); shape[p * FACET + 2u] = vec4f(0, 0, 0, 1); } return; } // застынет – место в теле отсчитает отсюда
  whose = piece(p); mine = key(p); let x = place[p].xyz; var m = mixes[p]; let part = firm(&m, denseWarmth(&m)); let h = world.size; var f = shape[p * FACET]; let l = length(f.xyz);
  // Сколько от частицы осталось: при доле плотной укладки каша потечёт, и слоя не станет.
  let rest = (part - PACKED) / (1 - PACKED);
  if (m.grown > 2) {
    // Только что застыла. Поверхность куска здесь та, какой была поверхность жидкости, или стенка, о которую она застыла.
    mixes[p].grown -= 3; let g = fall(x, false); let s = length(g); let far = (wet(x) - 0.5) / max(s, 0.001); let w = wallNear(x);
    if (w.w < LAYER && w.w < far) { shape[p * FACET] = vec4f(w.xyz * (SHARP + part), within_(x, w.xyz, w.w * h)); } else if (s > 0.1 && far < 2 * LAYER) { shape[p * FACET] = vec4f(g / s * (SHARP + part), within_(x, g / s, far * h)); } else { shape[p * FACET] = vec4f(0); }
    return;
  }
  if (l == 0) {
    // Открылась: соседи растаяли или ещё не застыли.
    let g = fall(x, true); let s = length(g); if (stock(x) > 0.85 || s < 0.35 || overgrown(x, g / s)) { return; }
    shape[p * FACET] = vec4f(g / s * (MELTED + part), within_(x, g / s, (rest - 0.5) * LAYER * h)); return;
  }
  var n = f.xyz / l; if (overgrown(x, n)) { shape[p * FACET] = vec4f(0); return; } // заросла: за гранью тоже твёрдое
  // Вещество ушло или пришло – грань сдвинулась ровно на столько же и понемногу поворачивается туда, где твёрдого меньше: рёбра тают первыми.
  var kind = select(SHARP, MELTED, l > 0.5 * (1 + SHARP + MELTED)); let gone = (l - kind - part) / (1 - PACKED); if (part < 0.99) { kind = MELTED; }
  if (gone != 0) { let g = fall(x, true); let s = length(g); if (s > 0.1) { n = normalize(mix(n, g / s, min(abs(gone), 1f))); } }
  let far = f.w - gone * LAYER * h; shape[p * FACET] = vec4f(n * (kind + part), select(far, max(within_(x, n, far), min(f.w, far)), gone < 0)); // приросло – не дальше стенки, но и не меньше, чем было
}
