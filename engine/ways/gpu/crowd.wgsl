// Где тесно, а где пусто. Дальше тот же решатель ищет, куда раздвинуть частицы. Скорость при этом не меняется:
// иначе поправка объёма добавляла бы энергию (Kugelstadt и др., 2019).
@group(0) @binding(4) var<storage, read_write> flow: array<vec4f>;
@group(0) @binding(5) var<storage, read_write> before: array<vec4f>;
@group(0) @binding(6) var<storage, read_write> ease: array<vec4f>;
@group(0) @binding(7) var<storage, read_write> press: array<f32>;
@group(0) @binding(8) var<storage, read_write> room: array<vec4f>; // z – место под пузырями
@compute @workgroup_size(4, 4, 4) fn main(@builtin(global_invocation_id) c: vec3u) {
  if (any(c > world.cells)) { return; }
  let i = node(c); let st = stride(); let full = flow[i].w;
  flow[i] = vec4f(0, 0, 0, full);
  // Начинаем с прошлого ответа, как и с давлением: с нуля решатель за отведённые проходы не доходит,
  // и недосчитанный сдвиг поднимал воду против тяжести – энергия бралась из ниоткуда.
  if (before[i].w != LIQUID) { press[i] = 0; return; }
  var inner = true;
  for (var a = 0u; a < 3u; a++) {
    if (gassy(before[i + st[a]].w) || (c[a] > 0u && gassy(before[i - st[a]].w))) { inner = false; }
  }
  ease[i].w = -crowding(full + room[i].z, inner) * world.size / world.dt;
}
