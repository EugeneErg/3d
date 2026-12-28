// Частицы применяют переводы своей клетки: каждого вещества – в долю того, сколько его у них есть, нового – поровну по массе.
// За шаг частица не отдаст больше этой доли своей разницы со средним.
const SAFE = 0.25;
fn due(i: u32, slot: u32) -> f32 { return f32(atomicLoad(&book[i * PAGE + DENSE + slot])) * unitFor(slot); }
// Какая доля вещества k ушла из клетки за шаг.
fn gone(i: u32, k: u32) -> f32 { let h = held(i, k); return select(0f, clamp(-due(i, k) / max(h, 1e-30), 0f, 1f), h > 0); }
@compute @workgroup_size(64) fn main(@builtin(global_invocation_id) id: vec3u) {
  let p = id.x;
  if (p >= world.count || place[p].y < -500) { return; }
  var m = mixes[p]; let mine = massOf(&m); if (mine <= 0) { return; }
  let i = page(node(cellOf(place[p].xyz)), firm(&m, denseWarmth(&m)) > PACKED);
  if ((atomicLoad(&book[i * PAGE + TOUCHED]) & 2) == 0) { return; }
  var total = 0f;
  for (var k = 0u; k < world.kinds; k++) { total += held(i, k); }
  let part = mine / max(total, mine);
  for (var k = 0u; k < world.kinds; k++) {
    let d = due(i, k); let h = held(i, k);
    if (d != 0) { m.kg[k] = max(m.kg[k] + d * select(part, m.kg[k] / max(h, 1e-30), h > 0), 0f); }
  }
  if (world.warm == 0) { m.heat += due(i, HEAT) * part; } else {
    // Через грань тепло входит в ту половину клетки, что ближе к ней. Там и нарастает корка. Никого нет – делят все.
    var old = mixes[p]; let t = denseWarmth(&old); let at = fract(place[p].xyz / world.size); let mine = shareOf(&old, t); let many = max(f32(atomicLoad(&book[i * PAGE + MANY])) / PARTS, 0.001);
    // Ушедшая масса уносит своё тепло, а не чужое: иначе почти испарившаяся капля осталась бы с теплом целой. Остальное – по объёму.
    m.heat *= 1 - gone(i, chief(&old)); var rest = due(i, HEAT);
    for (var k = 0u; k < world.kinds; k++) { rest += gone(i, k) * f32(atomicLoad(&book[i * PAGE + OWN + k])) * world.joule * f32(COARSE); }
    m.heat += rest * mine / many;
    for (var k = 0u; k < 6u; k++) {
      let q = f32(atomicLoad(&book[i * PAGE + FACES + k])) * world.joule; if (q == 0) { continue; }
      let n = f32(atomicLoad(&book[i * PAGE + NEAR + k])) / PARTS; if (n < 0.01) { m.heat += q * mine / many; } else if (near(at, k)) { m.heat += q * mine / n; }
    }
    // Частицы одной клетки греют друг друга: шесть граней кубика в полклетки, проводимости подряд. Сколько одни отдали, столько другие взяли.
    let holds = f32(atomicLoad(&book[i * PAGE + HOLDS])) / RESISTS;
    let all = f32(atomicLoad(&book[i * PAGE + SOAK])) / SOAKS;
    if (holds > 0 && all > 0) {
      let mean = f32(atomicLoad(&book[i * PAGE + WARM])) / WARMS / all; let one = world.whole / world.rest * JOULES;
      m.heat += soaks(&old, t) * one * min(3 * world.size * many * many / holds * world.warming / (all * one), SAFE) * (mean - t);
    }
  }
  m.part = shareOf(&m, denseWarmth(&m)); mixes[p] = m;
}
