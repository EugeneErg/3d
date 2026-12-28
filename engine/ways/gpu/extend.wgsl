// Поверхность проходит внутри клеток, и вода бывает там, где давление не считали. Скорость туда продолжаем из соседней воды.
// Без этого грань над верхним слоем свободно падала бы, и спокойная вода качала бы сама себя.
@group(0) @binding(4) var<storage, read_write> flow: array<vec4f>;
@group(0) @binding(5) var<storage, read_write> before: array<vec4f>;
@group(0) @binding(6) var<storage, read_write> ease: array<vec4f>;
// Внутри куска жидкости нет: для частиц рядом продолжаем туда скорость жидкости, иначе кусок тащил бы их за собой.
override pieces = 1; // при правке объёма куски не в счёт: там сдвиг, а не скорость, и он верен везде
fn sure(i: u32, a: u32) -> bool { let j = i - min(stride()[a], i); return !(pieces == 1 && filled(i) >= 0.5 && filled(j) >= 0.5) && ease[i][a] > 0 && (before[i].w == LIQUID || before[i - min(stride()[a], i)].w == LIQUID); }
@compute @workgroup_size(4, 4, 4) fn main(@builtin(global_invocation_id) c: vec3u) {
  if (any(c > world.cells)) { return; }
  let i = node(c); let m = vec3i(world.cells);
  for (var a = 0u; a < 3u; a++) {
    if (ease[i][a] <= 0 || sure(i, a)) { continue; }
    var sum = 0f; var n = 0f;
    // Ближние соседи; если их нет – те, что наискосок.
    for (var ring = 1; ring <= 2 && n == 0; ring++) {
      for (var k = 0; k < 27; k++) {
        let o = vec3i(k % 3, (k / 3) % 3, k / 9) - 1; let q = vec3i(c) + o;
        if (abs(o.x) + abs(o.y) + abs(o.z) != ring || any(q < vec3i(0)) || any(q > m)) { continue; }
        let j = node(vec3u(q));
        if (sure(j, a)) { sum += flow[j][a]; n += 1; }
      }
    }
    if (n > 0) { flow[i][a] = sum / n; }
  }
}
