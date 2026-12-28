// Кусок встретил стенку. В месте касания он не может идти вглубь, а вдоль его держит трение – не сильнее, чем доля от нажима (Кулон).
// Толчок приложен в середине касания: стоящий ровно – стоит, задевший углом – опрокидывается. Энергии толчки не прибавляют.
const ROUNDS = 8;
@compute @workgroup_size(4, 4, 4) fn main(@builtin(global_invocation_id) c: vec3u) {
  if (any(c >= world.cells)) { return; }
  let i = node(c); if (number(i) != i32(i) + 1 || atomicLoad(&clump[slot(i, FIRM)]) != 0) { return; }
  let m = float(i, KG); let free = vector(i, SPEED); let spun = vector(i, SPIN); var v = vector(i, SPEED); var l = moment(i); var w = vector(i, SPIN);
  for (var s = 0; s < ROUNDS; s++) { for (var k = 0u; k < 6u; k++) {
    let at = hand(i, k * PRESSES); let many = f32(atomicLoad(&touch[at])); if (many == 0) { continue; }
    let arm = vec3f(f32(atomicLoad(&touch[at + 1u])), f32(atomicLoad(&touch[at + 2u])), f32(atomicLoad(&touch[at + 3u]))) / (many * masses()); let rub_ = f32(atomicLoad(&touch[at + 4u])) / (many * HITS);
    var out = vec3f(0); out[k / 2u] = select(1f, -1f, (k & 1u) == 1u);
    let u = v + cross(w, arm); let into = -dot(u, out); if (into <= 0) { continue; }
    let push = into / (1 / m + dot(out, cross(eased(i, cross(arm, out)), arm)));
    let along = u + into * out; let slip = length(along); var hold = vec3f(0);
    if (slip > 1e-7) { let way = along / slip; hold = -way * min(slip / (1 / m + dot(way, cross(eased(i, cross(arm, way)), arm))), rub_ * push); }
    let hit = push * out + hold; v += hit / m; l += cross(arm, hit); w = eased(i, l);
  } }
  // Опора пригодится в следующем шаге (mould). Помним не больше, чем нужно, чтобы держать вес: удар не повторяется.
  let most = length(pull((origin(i) + vector(i, COM)) * world.size)) * world.dt * world.dt / world.size; let held_ = min(1f, most / max(length(v - free), 1e-9));
  store3(i, PROP, (v - free) * held_);
  store3(i, SPEED, v); store3(i, SPIN, w); store3(i, NEXT, turned(eased(i, turned(l, -w)), w));
}
