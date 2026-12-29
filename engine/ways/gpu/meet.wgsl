// Кусок собирает толчки от других кусков и встречает стенки. В месте касания он не может идти вглубь, а вдоль его держит трение – не сильнее, чем доля от нажима (Кулон).
// Место касания – не точка, а площадка: стоит кусок на её углах, поэтому ровно лежащий не качается, а задевший ребром – опрокидывается. Энергии толчки не прибавляют.
override last = 0; const ROUNDS = 2;
fn jolted(i: u32, k: u32) -> f32 { return f32(atomicExchange(&clump[body(i, JOLT + k)], 0)) / JOLTS; }
// Площадка касания – прямоугольник с тем же разбросом мест, что у касающихся частиц: половины двух его сторон. У стороны длиной 2a разброс a²/3.
// Суммы копятся в целых с округлением наугад. Разброс не больше ошибки округления – ещё не площадка, а точка.
fn footing(at: u32, many: f32, x: f32, y: f32) -> vec4f {
  let s = vec3f(f32(atomicLoad(&clump[at + 5u])), f32(atomicLoad(&clump[at + 6u])), f32(atomicLoad(&clump[at + 7u]))) / (many * spreads()) - vec3f(x * x, y * y, x * y);
  let blur = (1 / spreads() + 2 * length(vec2f(x, y)) / masses()) / sqrt(many);
  let half_ = (s.x - s.y) / 2; let far = length(vec2f(half_, s.z)); let mid = (s.x + s.y) / 2; let turn = 0.5 * atan2(s.z, select(half_, 1e-9, far < 1e-9)); let way = vec2f(cos(turn), sin(turn));
  return vec4f(way * sqrt(3 * max(mid + far - blur, 0f)), vec2f(-way.y, way.x) * sqrt(3 * max(mid - far - blur, 0f)));
}
@compute @workgroup_size(64) fn main(@builtin(global_invocation_id) id: vec3u) {
  let i = id.x; if (i >= BODIES || atomicLoad(&clump[body(i, MASS)]) == 0) { return; }
  let hit = vec3f(jolted(i, 0u), jolted(i, 1u), jolted(i, 2u)); let turn = vec3f(jolted(i, 3u), jolted(i, 4u), jolted(i, 5u)); if (atomicLoad(&clump[body(i, FIRM)]) != 0) { return; }
  let m = float(i, KG); var v = vector(i, SPEED) + hit / m; var l = vector(i, MOMENT) + turn; var w = eased(i, l);
  for (var s = 0; s < ROUNDS; s++) { for (var k = 0u; k < 6u; k++) {
    let at = body(i, SIDES + k * PRESSES); let many = f32(atomicLoad(&clump[at])); if (many == 0) { continue; }
    let middle = vec3f(f32(atomicLoad(&clump[at + 1u])), f32(atomicLoad(&clump[at + 2u])), f32(atomicLoad(&clump[at + 3u]))) / (many * masses()); let rub_ = f32(atomicLoad(&clump[at + 4u])) / (many * HITS);
    let a = k / 2u; var out = vec3f(0); out[a] = select(1f, -1f, (k & 1u) == 1u); let sides_ = footing(at, many, middle[(a + 1u) % 3u], middle[(a + 2u) % 3u]);
    for (var n = 0u; n < 4u; n++) {
      let q = f32(n & 1u) * 2 - 1; let e = f32(n >> 1u) * 2 - 1; let off = q * sides_.xy + e * sides_.zw; var arm = middle; arm[(a + 1u) % 3u] += off.x; arm[(a + 2u) % 3u] += off.y;
      // Толчок копится за все круги и может убавиться: нажим сверху доходит до дна не сразу, и лишнее надо уметь вернуть.
      let u = v + cross(w, arm); let store_ = at + 8u + n * 4u; let was = bitcast<f32>(atomicLoad(&clump[store_])); let load = max(was - dot(u, out) / (1 / m + dot(out, cross(eased(i, cross(arm, out)), arm))), 0f);
      let held_ = vec3f(bitcast<f32>(atomicLoad(&clump[store_ + 1u])), bitcast<f32>(atomicLoad(&clump[store_ + 2u])), bitcast<f32>(atomicLoad(&clump[store_ + 3u])));
      let along = u - dot(u, out) * out; let slip = length(along); var hold = held_;
      if (slip > 1e-9) { let way = along / slip; hold -= along / (1 / m + dot(way, cross(eased(i, cross(arm, way)), arm))); }
      hold *= min(1f, rub_ * load / max(length(hold), 1e-20));
      atomicStore(&clump[store_], bitcast<i32>(load)); for (var b = 0u; b < 3u; b++) { atomicStore(&clump[store_ + 1u + b], bitcast<i32>(hold[b])); }
      let by = (load - was) * out + hold - held_; v += by / m; l += cross(arm, by); w = eased(i, l);
    }
  } }
  store3(i, SPEED, v); store3(i, MOMENT, l); store3(i, SPIN, w); if (last == 0) { return; }
  // Опора пригодится в следующем шаге (mould). Помним не больше, чем нужно, чтобы держать вес: удар не повторяется.
  let by = v - vector(i, FREE); let most = length(pull((origin(i) + vector(i, COM)) * world.size)) * world.dt * world.dt / world.size;
  store3(i, PROP, by * min(1f, most / max(length(by), 1e-9))); store3(i, NEXT, turned(eased(i, turned(l, -w)), w));
}
