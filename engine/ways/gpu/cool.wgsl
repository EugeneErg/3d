// Клетка возвращает частицам тепло и массу после обмена.
@group(0) @binding(1) var<storage, read_write> place: array<vec4f>;
@group(0) @binding(3) var<storage, read_write> pile: array<atomic<i32>>;
@group(0) @binding(6) var<storage, read_write> stuff: array<vec4f>;
@compute @workgroup_size(64) fn main(@builtin(global_invocation_id) id: vec3u) {
  if (id.x >= world.count) { return; }
  let i = node(cellOf(place[id.x].xyz)) * 16u;
  stuff[id.x].x += bitcast<f32>(atomicLoad(&pile[i + 14u]));
  stuff[id.x].y *= 1 - bitcast<f32>(atomicLoad(&pile[i + 15u]));
}
