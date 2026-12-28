// Кусок собирает толчки от других кусков и встречает стенки. В месте касания он не может идти вглубь, а вдоль его держит трение – не сильнее, чем доля от нажима (Кулон).
// Толчок стенки приложен в середине касания: стоящий ровно – стоит, задевший углом – опрокидывается. Энергии толчки не прибавляют.
override last = 0; const ROUNDS = 2;
fn jolted(i: u32, k: u32) -> f32 { return f32(atomicExchange(&clump[body(i, JOLT + k)], 0)) / JOLTS; }
@compute @workgroup_size(64) fn main(@builtin(global_invocation_id) id: vec3u) {
  let i = id.x; if (i >= BODIES || atomicLoad(&clump[body(i, MASS)]) == 0) { return; }
  let hit = vec3f(jolted(i, 0u), jolted(i, 1u), jolted(i, 2u)); let turn = vec3f(jolted(i, 3u), jolted(i, 4u), jolted(i, 5u)); if (atomicLoad(&clump[body(i, FIRM)]) != 0) { return; }
  let m = float(i, KG); var v = vector(i, SPEED) + hit / m; var l = vector(i, MOMENT) + turn; var w = eased(i, l);
  for (var s = 0; s < ROUNDS; s++) { for (var k = 0u; k < 6u; k++) {
    let at = body(i, SIDES + k * PRESSES); let many = f32(atomicLoad(&clump[at])); if (many == 0) { continue; }
    let arm = vec3f(f32(atomicLoad(&clump[at + 1u])), f32(atomicLoad(&clump[at + 2u])), f32(atomicLoad(&clump[at + 3u]))) / (many * masses()); let rub_ = f32(atomicLoad(&clump[at + 4u])) / (many * HITS);
    var out = vec3f(0); out[k / 2u] = select(1f, -1f, (k & 1u) == 1u);
    // Толчок копится за все круги и может убавиться: нажим сверху доходит до дна не сразу, и лишнее надо уметь вернуть.
    let u = v + cross(w, arm); let store_ = at + 5u; let was = bitcast<f32>(atomicLoad(&clump[store_])); let load = max(was - dot(u, out) / (1 / m + dot(out, cross(eased(i, cross(arm, out)), arm))), 0f);
    let held_ = vec3f(bitcast<f32>(atomicLoad(&clump[at + 6u])), bitcast<f32>(atomicLoad(&clump[at + 7u])), bitcast<f32>(atomicLoad(&clump[at + 8u])));
    let along = u - dot(u, out) * out; let slip = length(along); var hold = held_;
    if (slip > 1e-9) { let way = along / slip; hold -= along / (1 / m + dot(way, cross(eased(i, cross(arm, way)), arm))); }
    hold *= min(1f, rub_ * load / max(length(hold), 1e-20));
    atomicStore(&clump[store_], bitcast<i32>(load)); for (var a = 0u; a < 3u; a++) { atomicStore(&clump[at + 6u + a], bitcast<i32>(hold[a])); }
    let by = (load - was) * out + hold - held_; v += by / m; l += cross(arm, by); w = eased(i, l);
  } }
  store3(i, SPEED, v); store3(i, MOMENT, l); store3(i, SPIN, w); if (last == 0) { return; }
  // Опора пригодится в следующем шаге (mould). Помним не больше, чем нужно, чтобы держать вес: удар не повторяется.
  let by = v - vector(i, FREE); let most = length(pull((origin(i) + vector(i, COM)) * world.size)) * world.dt * world.dt / world.size;
  store3(i, PROP, by * min(1f, most / max(length(by), 1e-9))); store3(i, NEXT, turned(eased(i, turned(l, -w)), w));
}
