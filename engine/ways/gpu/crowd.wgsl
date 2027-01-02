// Где тесно, а где пусто. Дальше тот же решатель ищет, куда раздвинуть частицы. Скорость при этом не меняется:
// иначе поправка объёма добавляла бы энергию (Kugelstadt и др., 2019).
@group(0) @binding(4) var<storage, read_write> flow: array<vec4f>;
@group(0) @binding(5) var<storage, read_write> before: array<vec4f>;
@group(0) @binding(6) var<storage, read_write> ease: array<vec4f>;
@group(0) @binding(7) var<storage, read_write> press: array<f32>;
@group(0) @binding(8) var<storage, read_write> room: array<vec4f>; // z – место под пузырями, w – сколько текучего
// Теснота вокруг клетки, а не в ней одной: в одной восемь случайных частиц, и этот разброс не выровнять никогда.
// Раньше его пытались выровнять каждый шаг, и спокойная вода от этого шевелилась.
// y – точность: в каждую клетку частицы попадают случайно, и среднее по N частицам дрожит на 1/√N.
fn around(c: vec3u) -> vec2f {
  var sum = 0f; var n = 0f; var n2 = 0f;
  for (var k = 0; k < 27; k++) {
    let o = vec3i(k % 3, (k / 3) % 3, k / 9) - 1; let q = vec3i(c) + o;
    if (any(q < vec3i(0)) || any(q >= vec3i(world.cells))) { continue; }
    let j = node(vec3u(q));
    if (before[j].w != LIQUID) { continue; }
    let w = f32((2 - abs(o.x)) * (2 - abs(o.y)) * (2 - abs(o.z)));
    sum += w * (flow[j].w + room[j].z); n += w; n2 += w * w;
  }
  return vec2f(sum, sqrt(n2 / world.rest)) / max(n, 1f);
}
@compute @workgroup_size(4, 4, 4) fn main(@builtin(global_invocation_id) c: vec3u) {
  if (any(c > world.cells)) { return; }
  let i = node(c);
  flow[i] = vec4f(0, 0, 0, flow[i].w);
  // Раздвигаются частицы, а твёрдое стоит: его часть грани не поддаётся. Поддавалась бы – решатель толкал бы в него воду, а оно оставалось бы на месте.
  if (owner_(i) != 0) { let weight = weightOf(owner_(i)); for (var a = 0u; a < 3u; a++) { let w = min(taken(i, a), 1f); if (weight > 0 && ease[i][a] > 0) { ease[i][a] = max(ease[i][a] - w / weight, 0f); } } }
  // Начинаем с прошлого ответа, как и с давлением: с нуля решатель за отведённые проходы не доходит,
  // и недосчитанный сдвиг поднимал воду против тяжести – энергия бралась из ниоткуда.
  if (before[i].w != LIQUID) { press[i] = 0; return; }
  // Твёрдое в наполненности уже учтено, тем же весом, что и вода: клетка на краю куска полна ровно до единицы, а вода внутри него – лишняя.
  // У поверхности клетки полны не до краёв, и это не пустота. Стягивать можно только там, где до воздуха больше двух клеток:
  // иначе теснота вокруг меряется вместе с ними, вода видит пустоту, которой нет, и раскачивает сама себя в такт волне.
  var inner = true; let v = vec3i(c);
  for (var k = 0; k < 125 && inner; k++) {
    let o = vec3i(k % 5, (k / 5) % 5, k / 25) - 2; let q = v + o;
    if (abs(o.x) + abs(o.y) + abs(o.z) > 3 || any(q < vec3i(0)) || any(q >= vec3i(world.cells))) { continue; }
    let j = node(vec3u(q)); if (gassy(before[j].w) && flow[j].w - max(room[j].w, 0f) < 0.5) { inner = false; } // сухой верх плавающего тела – не воздух
  }
  // Место даёт только вода, твёрдое не подвинется: клетка просит столько, какая её доля не занята телом. Просила бы за всю – клетка внутри тела, которой взять негде,
  // копила бы давление и выплёскивала его в воду у своего края: держат ровно по клеткам стену в тихой воде, а вода у неё бежит.
  let firm = flow[i].w - max(room[i].w, 0f);
  let a = around(c); ease[i].w = -crowding(a.x, inner && world.loose == 0, a.y) * clamp(1 - firm, 0f, 1f) * world.size / world.dt;
}
