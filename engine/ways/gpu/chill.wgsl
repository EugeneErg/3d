// На холодной стенке оседает то, что висит в воздухе. Перепад тепла у неё – из той же теплоотдачи heats, что греет стенку, Вт/(м²·К): он весь в тонком слое, сетке его не видно. t – стенка, near_ – воздух, К.
fn chill(i: u32, m: ptr<function, Mix>, t: f32, near_: f32, heats: f32) {
  if (t >= near_ || heats <= 0) { return; } let mid = 0.5 * (t + near_); let all = massOf(m); let n = molesOf(m); var k = 0f; for (var q = 0u; q < world.kinds; q++) { k += max((*m).kg[q], 0f) / all * world.kind[q].conductsGas; }
  let outer = warms(k, mid); let density = all / max(seen[i].y * world.size * world.size * world.size, 1e-20) * absolute(press[i]) / ATMOSPHERE * near_ / mid; let thin = thins(m, mid);
  for (var q = 0u; q < world.kinds; q++) {
    let w = world.kind[q]; let kg = cells[i].grain.kg[q]; if (w.bead <= 0 || kg <= 0) { continue; }
    let v = creeps(w.bead, w.conductsSolid, outer, thin, density, all / n, mid, heats * (near_ - t) / outer); let lands = carry(i, GRAIN, i, FILM, q, kg * min(v * world.lapse / world.size, 0.1)); carry(i, BODY, i, FILM, HEAT, lands * denseHeat(q, near_));
  }
}
