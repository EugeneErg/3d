// Газ в объёме распределён ровно. То, что соединено с окружением, – это и есть окружение: разницу записываем наружу.
fn swap(i: u32, new_: Mix) {
  for (var k = 0u; k < world.kinds; k++) { let d = cells[i].body.kg[k] - new_.kg[k]; if (d != 0) { leave(i, BODY, k, d); } }
  leave(i, BODY, HEAT, cells[i].body.heat - new_.heat);
}
@compute @workgroup_size(4, 4, 4) fn main(@builtin(global_invocation_id) c: vec3u) {
  if (any(c >= world.cells)) { return; }
  let i = node(c); let me = before[i].w;
  if (me == SOLID) { return; }
  let who = owner(c, i); let v = space(i); var m = cells[i].body;
  if (who == 0) { m = breath(v); swap(i, m); if (me == AIR) { press[i] = 0; } }
  if (who > 0) {
    let r = u32(who - 1); m = wholeOf(r); let mine = v / max(sum(r, VOLUME), 0.001);
    // Щель: лишнее выходит, недостающее входит снаружи.
    let have = sum(r, AMOUNT); let kept = held_(r);
    let stay = min(kept / max(have, 0.000001), 1f); let fresh = breath(max(kept - have, 0f) * world.outsideWarmth / ROOM * mine);
    for (var k = 0u; k < world.kinds; k++) {
      let all_ = m.kg[k] * mine; m.kg[k] = all_ * stay + fresh.kg[k]; cells[i].body.kg[k] = all_;
    }
    let h = m.heat * mine; m.heat = h * stay + fresh.heat; cells[i].body.heat = h;
    if (stay < 1 || kept > have) { swap(i, m); }
    if (me == AIR) { press[i] = sum(r, LAST) * 16 / max(sum(r, VOLUME), 0.001); }
  }
  let t = gasWarmth(&m); let amount = amountOf(&m, t);
  seen[i].y = amount;
  if (me != LIQUID) { seen[i].x = t; seen[i].z = 0; }
  room[i].z = select(0f, volumeOf(amount, absolute(press[i])), who == NONE && me == LIQUID);
}
