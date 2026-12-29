// Средний прирост объёма вокруг узла – отдельно для каждой группы углов, которую ещё что-то держит вместе.
struct Node { at: vec3f, from_: u32, many: u32, a: u32, b: u32, c: u32 }
@group(0) @binding(1) var<storage, read> nodes: array<Node>;
@group(0) @binding(2) var<storage, read> web: array<u32>;
@group(0) @binding(3) var<storage, read_write> shift: array<vec4f>;
@group(0) @binding(4) var<storage, read> speed: array<vec4f>;
@group(0) @binding(5) var<storage, read> force: array<vec4f>;
@compute @workgroup_size(64) fn main(@builtin(global_invocation_id) id: vec3u) {
  let i = id.x; if (i >= arrayLength(&nodes)) { return; } let n = nodes[i]; let names = arrayLength(&web) - arrayLength(&shift); var sum: array<vec2f, 32>;
  for (var k = 0u; k < n.many; k++) { sum[web[names + n.from_ + k]] += vec2f(force[n.from_ + k].w, speed[n.from_ + k].w * world.volume); }
  for (var k = 0u; k < n.many; k++) { let q = sum[web[names + n.from_ + k]]; shift[n.from_ + k].w = q.x / q.y; }
}
