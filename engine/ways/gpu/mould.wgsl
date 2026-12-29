// Где стоит кусок, там сетка движется с ним. Он помнит свою скорость сам, от жидкости ему достаются только давление и трение.
@group(0) @binding(4) var<storage, read_write> flow: array<vec4f>;
@compute @workgroup_size(4, 4, 4) fn main(@builtin(global_invocation_id) c: vec3u) {
  if (any(c >= world.cells)) { return; }
  let i = node(c); var stiff = kept_(i);
  for (var a = 0u; a < 3u; a++) {
    let w = part(c, i, a); if (w == 0) { stiff[a] = 0; continue; }
    let r = u32(owner_(i) - 1); if (weightOf(owner_(i)) == HEAVY) { stiff[a] = 0; }
    before[i][a] = mix(before[i][a], ridden(c, r, a), w); flow[i][a] = mix(flow[i][a], rides(c, r, a), w) + stiff[a]; // начинаем с прошлого ответа
  }
  keepAll(i, stiff);
}
