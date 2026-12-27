// Сверка: сколько чего и сколько тепла несут частицы и клетки. Счета: жидкость, газ, стенки, плёнка, туман.
override who = 0u;
@group(0) @binding(3) var<storage, read_write> sums: array<atomic<i32>>;
@group(0) @binding(4) var<storage, read_write> mixes: array<Mix>;
@group(0) @binding(8) var<storage, read_write> room: array<vec4f>;
fn note(home: u32, m: ptr<function, Mix>, seed: u32) {
  for (var k = 0u; k < world.kinds; k++) { atomicAdd(&sums[home * 9u + k], luck((*m).kg[k] / world.sumKg, seed + k)); }
  atomicAdd(&sums[home * 9u + HEAT], luck((*m).heat / world.sumJoule, seed));
}
fn luck(v: f32, seed: u32) -> i32 { return i32(floor(v + f32(((bitcast<u32>(v) ^ (seed * 40503u)) * 2654435761u) >> 16u) / 65536f)); }
@compute @workgroup_size(64) fn main(@builtin(global_invocation_id) id: vec3u, @builtin(num_workgroups) n: vec3u) {
  let i = id.x + id.y * n.x * 64u; var m: Mix;
  if (who == 0u) { if (i < world.count) { m = mixes[i]; note(0u, &m, i); } return; }
  if (i + 1 >= arrayLength(&cells)) { return; } // последний узел – снаружи, его читают отдельно
  m = cells[i].body; note(select(1u, 2u, room[i].x == 1), &m, i);
  m = cells[i].film; note(3u, &m, i); m = cells[i].grain; note(4u, &m, i);
}
