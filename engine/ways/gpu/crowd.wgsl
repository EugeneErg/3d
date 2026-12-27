// Где тесно, а где пусто. Дальше тот же решатель ищет, куда раздвинуть частицы. Скорость при этом не меняется:
// иначе поправка объёма добавляла бы энергию (Kugelstadt и др., 2019).
@group(0) @binding(4) var<storage, read_write> flow: array<vec4f>;
@group(0) @binding(5) var<storage, read_write> before: array<vec4f>;
@group(0) @binding(6) var<storage, read_write> ease: array<vec4f>;
@group(0) @binding(7) var<storage, read_write> press: array<f32>;
@compute @workgroup_size(4, 4, 4) fn main(@builtin(global_invocation_id) c: vec3u) {
  if (any(c > world.cells)) { return; }
  let i = node(c); let st = stride(); let full = flow[i].w;
  flow[i] = vec4f(0, 0, 0, full); press[i] = 0;
  if (before[i].w != LIQUID) { return; }
  var inner = true;
  for (var a = 0u; a < 3u; a++) {
    if (before[i + st[a]].w == AIR || (c[a] > 0u && before[i - st[a]].w == AIR)) { inner = false; }
  }
  ease[i].w = -crowding(full, inner) * world.size / world.dt;
}
