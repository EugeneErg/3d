// Газ в объёме распределён ровно. Корень готовит уравнение своего давления.
@compute @workgroup_size(4, 4, 4) fn main(@builtin(global_invocation_id) c: vec3u) {
  if (any(c >= world.cells)) { return; }
  let i = node(c); let me = before[i].w;
  let who = owner(c, i); let v = space(i);
  if (who == 0) {
    let n = world.outside * ROOM / world.outsideWarmth * v;
    room[i].y = v * world.outside; gas[i] = vec4f(n * (1 - world.outsideVapour), n * world.outsideVapour, 0, gas[i].w);
    if (me == AIR) { press[i] = 0; }
  }
  if (who > 0) {
    let r = u32(who - 1);
    let part = v / max(sum(r, VOLUME), 0.001);
    let all = sum(r, AMOUNT); let kept = held(r);
    let stay = min(kept / max(all, 0.000001), 1f); let fresh = max(kept - all, 0f) * ROOM / world.outsideWarmth;
    room[i].y = kept * part;
    gas[i] = vec4f(sum(r, SUMOWN) * stay + fresh * (1 - world.outsideVapour), sum(r, SUMVAPOUR) * stay + fresh * world.outsideVapour, 0, gas[i].w);
    gas[i] = vec4f(gas[i].xy * part, 0, gas[i].w);
    if (me == AIR) { press[i] = sum(r, LAST) * 16 / max(sum(r, VOLUME), 0.001); }
  }
  if (me != LIQUID && who != NONE) { room[i].w = ROOM * room[i].y / max(gas[i].x + gas[i].y, 0.000001); }
  // Меньше нуля – роса на стенке этой клетки, в целых частицах. Её забирает change.
  if (room[i].z > 0) { room[i].z = 0; }
  if (who == NONE && me == LIQUID && room[i].z == 0) { room[i].z = volumeOf(room[i].y, absolute(press[i])); }
}
