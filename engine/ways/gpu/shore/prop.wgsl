// Что телу дала опора за этот шаг. Пригодится в следующем (mould): иначе лежащее тело каждый шаг «падало» бы и гнало из-под себя воду. Помним не больше, чем нужно, чтобы держать вес: удар не повторяется.
@compute @workgroup_size(64) fn main(@builtin(global_invocation_id) id: vec3u) {
  let i = id.x; if (i >= arrayLength(&bodies)) { return; } let b = bodies[i]; if (!swims(b)) { return; }
  let g = pull(b.at) * world.dt; let by = b.speed - vector(i, WAS) - g; store3(i, PROP, by * min(1f, length(g) / max(length(by), 1e-9)) * world.dt / world.size);
}
