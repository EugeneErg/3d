// Что тело получает от воды за этот шаг: давление, уже отвеченное внутри решения (GIVEN), трение и руку, сложенные точками. Отдаём ускорением, а не толчком: тяжесть тянет тело весь шаг,
// и вода держит его весь шаг, иначе плавающее каждый шаг подпрыгивало бы и падало.
override HEAD: u32; override JOLT: u32; override DRIVES: u32; // где это лежит, знает мир тел, см. bodies/crowd.wgsl
@group(0) @binding(4) var<storage, read_write> crowd: array<atomic<i32>>;
@compute @workgroup_size(64) fn main(@builtin(global_invocation_id) id: vec3u) {
  let i = id.x; if (i >= arrayLength(&bodies)) { return; } let b = bodies[i]; if (!swims(b)) { return; }
  let push = vec3f(total(i, LEAN), total(i, LEAN + 1u), total(i, LEAN + 2u)); let turn = vec3f(total(i, LEAN + 3u), total(i, LEAN + 4u), total(i, LEAN + 5u));
  let v = (vector(i, GIVEN) + push / float(i, KG)) * world.size / world.dt; let w = (vector(i, GIVEN + 3u) + eased(i, turn)) / world.dt; store3(i, WAS, b.speed + v);
  for (var k = 0u; k < 3u; k++) { let at = HEAD + i * JOLT + DRIVES + k; atomicStore(&crowd[at], bitcast<i32>(v[k] / world.dt)); atomicStore(&crowd[at + 3u], bitcast<i32>(w[k] / world.dt)); }
}
