// Толчок в каждом касании кусков: вглубь нельзя, вдоль держит трение не сильнее доли от нажима (Кулон). Все касания считаются разом, поэтому масса куска
// делится между ними поровну (Tonge и др., 2012): сумма толчков тогда верна, и стопка не взрывается. Толчок накоплен и может убавиться, но не потянуть.
fn lazy(r: u32, arm: vec3f, way: vec3f) -> f32 { if (atomicLoad(&clump[body(r, FIRM)]) != 0) { return 0f; } return f32(atomicLoad(&clump[body(r, TOUCHES)])) * (1 / float(r, KG) + dot(way, cross(eased(r, cross(arm, way)), arm))); }
fn give(r: u32, arm: vec3f, hit: vec3f) { let l = cross(arm, hit); for (var a = 0u; a < 3u; a++) { atomicAdd(&clump[body(r, JOLT + a)], i32(round(hit[a] * JOLTS))); atomicAdd(&clump[body(r, JOLT + 3u + a)], i32(round(l[a] * JOLTS))); } }
// С какой скоростью вправе сближаться: есть просвет – ровно на него. Уже зашёл – расходиться, но медленно: энергии от этого почти не прибавляется.
const SKIN = 0.02; const EASY = 0.2; const SLOWLY = 0.01;
fn apart_(gap: f32) -> f32 { return select(-min(max(-gap - SKIN, 0f) * EASY, SLOWLY), gap, gap > 0); }
override start = 0; // первый круг: прошлые толчки прикладываются как есть
@compute @workgroup_size(64) fn main(@builtin(global_invocation_id) id: vec3u) {
  if (id.x >= u32(atomicLoad(&touch[touching(0u)]))) { return; } let p = u32(atomicLoad(&touch[touching(1u + id.x)])); let who = piece(p); let other = atomicLoad(&touch[note(p, WITH)]);
  let r = u32(who - 1); let t = u32(other - 1); let n = noted3(p, AWAY); let at = noted3(p, SPOT); let one = at - origin(r) - vector(r, COM); let two = at - origin(t) - vector(t, COM);
  if (start == 1) { let by = n * noted(p, LOADED) + noted3(p, HELD_); give(r, one, by); give(t, two, -by); return; }
  let u = vector(r, SPEED) + cross(vector(r, SPIN), one) - vector(t, SPEED) - cross(vector(t, SPIN), two); let k = lazy(r, one, n) + lazy(t, two, n); if (k <= 0) { return; }
  let was = noted(p, LOADED); let load = max(was - (dot(u, n) + apart_(noted(p, GAP))) / k, 0f); write(p, LOADED, load);
  let slip = u - n * dot(u, n); let s = length(slip); let held_ = noted3(p, HELD_); var hold = held_;
  if (s > 1e-9) { let way = slip / s; hold -= slip / (lazy(r, one, way) + lazy(t, two, way)); }
  hold *= min(1f, noted(p, RUBS) * load / max(length(hold), 1e-20)); write3(p, HELD_, hold);
  let hit = n * (load - was) + hold - held_; give(r, one, hit); give(t, two, -hit);
}
