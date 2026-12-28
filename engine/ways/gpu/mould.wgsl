// Где стоит кусок, там сетка движется с ним. Он помнит свою скорость сам, от жидкости ему достаются только давление и трение.
@group(0) @binding(4) var<storage, read_write> flow: array<vec4f>;
@group(0) @binding(5) var<storage, read_write> before: array<vec4f>;
@compute @workgroup_size(4, 4, 4) fn main(@builtin(global_invocation_id) c: vec3u) {
  if (any(c >= world.cells)) { return; }
  let i = node(c);
  for (var a = 0u; a < 3u; a++) {
    let back = stride()[a]; if (c[a] == 0u || before[i].w == SOLID || before[i - back].w == SOLID) { continue; }
    let part = edge(c, i, a); if (part == 0) { continue; }
    let k = keeper(c, i, a); let r = u32(number(k) - 1); var x = vec3f(c) + 0.5; x[a] -= 0.5; var y = x; y[a] += 0.5; var z = x; z[a] -= 0.5;
    let v = (vector(r, SPEED) + cross(vector(r, SPIN), x - origin(r) - vector(r, COM)))[a] * world.size / world.dt;
    let falls = select((height(z * world.size) - height(y * world.size)) / world.size * world.dt, 0f, weightAt(k) == HEAVY);
    before[i][a] = mix(before[i][a], v, part); flow[i][a] = mix(flow[i][a], v + falls, part);
  }
}
