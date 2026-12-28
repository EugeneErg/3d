// Скорость газа живёт на гранях клеток, как и у жидкости. На грани с жидкостью – её скорость, на стенке – ноль.
@group(0) @binding(1) var<storage, read_write> wind: array<vec4f>;
@group(0) @binding(2) var<storage, read_write> seen: array<vec4f>;
@group(0) @binding(3) var<storage, read_write> pile: array<atomic<i32>>;
@group(0) @binding(4) var<storage, read_write> flow: array<vec4f>;
@group(0) @binding(5) var<storage, read_write> before: array<vec4f>;
@group(0) @binding(6) var<storage, read_write> gale: array<vec4f>; // до расчёта – новая скорость; потом лёгкость граней и приток
@group(0) @binding(7) var<storage, read_write> lift: array<vec4f>;
@group(0) @binding(8) var<storage, read_write> room: array<vec4f>;
fn wall(j: u32) -> bool { return before[j].w == SOLID; }
fn liquid(j: u32) -> bool { return before[j].w == LIQUID; }
// Сколько в объёме этой клетки газа (места при наружном давлении), самого места и клеток у щели.
fn whole(i: u32) -> vec3f {
  let who = atomicLoad(&pile[i * PILE + LABEL]);
  if (who <= 0) { return vec3f(0); }
  let r = u32(who - 1) * PILE;
  return vec3f(f32(atomicLoad(&pile[r + AMOUNT])) / FINE, f32(atomicLoad(&pile[r + VOLUME])) / FINE, f32(atomicLoad(&pile[r + LEAKS])));
}
const HASTE = 0.3; // какую долю тесноты снимаем за шаг: если всю сразу, перенос не поспевает и ветер разгоняет сам себя
// Щель под крышкой – край, что и в air.wgsl. Сколько газа лишнего во всём объёме, известно точно, поэтому поток через щель
// считаем из этого, а не ищем давлением: на узкую щель у решателя не хватает проходов.
fn chink(c: vec3u) -> f32 {
  if (world.gap == 0 || before[node(c)].w != AIR) { return 0f; }
  let i = node(c);
  if (room[i + stride().y].x != 1) { return 0f; }
  for (var k = 0u; k < 4u; k++) {
    let a = (k / 2u) * 2u; let up = (k & 1u) == 1u;
    if (!up && c[a] == 0u) { continue; }
    if (room[select(i - stride()[a], i + stride()[a], up)].x == 1) {
      let w = whole(i); return HASTE * (w.x / max(world.outside, 0.0001) - w.y) / max(w.z, 1f) * world.size / world.lapse;
    }
  }
  return 0f;
}
