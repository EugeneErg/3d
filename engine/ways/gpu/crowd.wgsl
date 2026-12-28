// Где тесно, а где пусто. Дальше тот же решатель ищет, куда раздвинуть частицы. Скорость при этом не меняется:
// иначе поправка объёма добавляла бы энергию (Kugelstadt и др., 2019).
@group(0) @binding(4) var<storage, read_write> flow: array<vec4f>;
@group(0) @binding(5) var<storage, read_write> before: array<vec4f>;
@group(0) @binding(6) var<storage, read_write> ease: array<vec4f>;
@group(0) @binding(7) var<storage, read_write> press: array<f32>;
@group(0) @binding(8) var<storage, read_write> room: array<vec4f>; // z – место под пузырями, w – сколько текучего
// Теснота вокруг клетки, а не в ней одной: в одной восемь случайных частиц, и этот разброс не выровнять никогда.
// Раньше его пытались выровнять каждый шаг, и спокойная вода от этого шевелилась.
fn around(c: vec3u) -> f32 {
  var sum = 0f; var n = 0f;
  for (var k = 0; k < 27; k++) {
    let o = vec3i(k % 3, (k / 3) % 3, k / 9) - 1; let q = vec3i(c) + o;
    if (any(q < vec3i(0)) || any(q >= vec3i(world.cells))) { continue; }
    let j = node(vec3u(q));
    if (before[j].w != LIQUID) { continue; }
    let w = f32((2 - abs(o.x)) * (2 - abs(o.y)) * (2 - abs(o.z)));
    sum += w * (flow[j].w + room[j].z); n += w;
  }
  return sum / max(n, 1f);
}
@compute @workgroup_size(4, 4, 4) fn main(@builtin(global_invocation_id) c: vec3u) {
  if (any(c > world.cells)) { return; }
  let i = node(c); let full = flow[i].w;
  flow[i] = vec4f(0, 0, 0, full);
  // Начинаем с прошлого ответа, как и с давлением: с нуля решатель за отведённые проходы не доходит,
  // и недосчитанный сдвиг поднимал воду против тяжести – энергия бралась из ниоткуда.
  if (before[i].w != LIQUID) { press[i] = 0; return; }
  // Кусок держит форму сам: его частицы раздвигать нечего. Но жидкости, что попала в занятую им клетку, там не место.
  let part = filled(i); if (part > 0.5) { ease[i].w = -crowding(1 + max(room[i].w - max(1 - part, 0f), 0f), false) * world.size / world.dt; return; }
  // У поверхности клетки полны не до краёв, и это не пустота. Стягивать можно только там, где до воздуха больше двух клеток:
  // иначе теснота вокруг меряется вместе с ними, вода видит пустоту, которой нет, и раскачивает сама себя в такт волне.
  var inner = true; let v = vec3i(c);
  for (var k = 0; k < 125 && inner; k++) {
    let o = vec3i(k % 5, (k / 5) % 5, k / 25) - 2; let q = v + o;
    if (abs(o.x) + abs(o.y) + abs(o.z) > 3 || any(q < vec3i(0)) || any(q >= vec3i(world.cells))) { continue; }
    if (gassy(before[node(vec3u(q))].w)) { inner = false; }
  }
  ease[i].w = -crowding(max(around(c), full + room[i].z - SCATTER), inner) * world.size / world.dt;
}
