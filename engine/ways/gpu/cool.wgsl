// Клетка возвращает частицам тепло и массу после обмена.
@group(0) @binding(1) var<storage, read_write> place: array<vec4f>;
@group(0) @binding(3) var<storage, read_write> pile: array<atomic<i32>>;
@group(0) @binding(6) var<storage, read_write> stuff: array<vec4f>;
@compute @workgroup_size(64) fn main(@builtin(global_invocation_id) id: vec3u) {
  if (id.x >= world.count || stuff[id.x].y <= 0) { return; }
  let i = node(cellOf(place[id.x].xyz)) * 24u;
  var s = stuff[id.x];
  s.x += bitcast<f32>(atomicLoad(&pile[i + 14u]));
  s.y *= 1 - bitcast<f32>(atomicLoad(&pile[i + 15u]));
  // Что взяли или вернули пузыри.
  let m = max(f32(atomicLoad(&pile[i + 12u])) / 8192f, 0.05);
  let gone = clamp(f32(atomicLoad(&pile[i + 17u])) / 16777216f / m, -0.5, 0.5);
  s.x -= f32(atomicLoad(&pile[i + 18u])) / 65536f * 1000 / m / (1 - gone);
  s.y *= 1 - gone;
  stuff[id.x] = s;
}
