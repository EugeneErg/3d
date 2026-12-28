// Где стоит кусок, там сетка движется с ним. Он помнит свою скорость сам, от жидкости ему достаются только давление и трение.
// Опору о стенку берём с прошлого шага: иначе лежащий кусок каждый шаг «падал» бы и гнал из-под себя воду.
@group(0) @binding(4) var<storage, read_write> flow: array<vec4f>;
@compute @workgroup_size(4, 4, 4) fn main(@builtin(global_invocation_id) c: vec3u) {
  if (any(c >= world.cells)) { return; }
  let i = node(c); var stiff = vector(i, STIFF);
  for (var a = 0u; a < 3u; a++) {
    let w = part(c, i, a); if (w == 0) { stiff[a] = 0; continue; }
    let r = u32(owner_(i) - 1); let far = arm(c, r, a); let unit = world.size / world.dt; let firm = weightOf(owner_(i)) == HEAVY; if (firm) { stiff[a] = 0; }
    var y = (vec3f(c) + 0.5) * world.size; var z = y; z[a] -= world.size;
    let v = (vector(r, SPEED) + cross(vector(r, SPIN), far))[a] * unit;
    let falls = (height(z) - height(y)) / world.size * world.dt + vector(r, PROP)[a] * unit;
    before[i][a] = mix(before[i][a], v, w); flow[i][a] = mix(flow[i][a], v + select(falls, 0f, firm), w) + stiff[a]; // начинаем с прошлого ответа
  }
  store3(i, STIFF, stiff);
}
