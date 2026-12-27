// Кого пузырь коснулся. Сольётся с тем, у кого номер меньше.
@compute @workgroup_size(64) fn main(@builtin(global_invocation_id) id: vec3u) {
  let n = id.x;
  if (n >= MANY) { return; }
  let b = bubbles[n]; var who = n;
  if (b.alive > 0) {
    // Сидящие сливаются с сидящими, свободные со свободными.
    for (var j = select(0u, world.sites, n >= world.sites); j < n; j++) {
      if (bubbles[j].alive > 0 && distance(bubbles[j].at, b.at) < 0.9 * (bubbles[j].r + b.r)) { who = j; break; }
    }
  }
  atomicStore(&tray[16u + n * 16u + 15u], i32(who));
}
