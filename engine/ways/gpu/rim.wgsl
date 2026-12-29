// Грань a клетки c: какая её часть – кусок, и плечо от его середины до этой грани. Нет рядом жидкости – грань вся его: воздуху скорость не нужна.
@group(0) @binding(5) var<storage, read_write> before: array<vec4f>;
@group(0) @binding(7) var<storage, read_write> seen: array<vec4f>; // z – плотность жидкости
fn part(c: vec3u, i: u32, a: u32) -> f32 {
  let back = stride()[a]; if (c[a] == 0u || before[i].w == SOLID || before[i - back].w == SOLID || weightOf(owner_(i)) == 0) { return 0f; }
  let t = taken(i, a); return select(t, 1f, t > 0 && seen[i].z == 0 && seen[i - back].z == 0);
}
fn arm(c: vec3u, r: u32, a: u32) -> vec3f { var x = vec3f(c) + 0.5; x[a] -= 0.5; return x - origin(r) - vector(r, COM); }
// С какой скоростью едет грань a куска r: сейчас и к концу шага, если вода его не тронет. Опору берём с прошлого шага: иначе лежащий кусок каждый шаг «падал» бы и гнал из-под себя воду.
fn ridden(c: vec3u, r: u32, a: u32) -> f32 { return (vector(r, SPEED) + cross(vector(r, SPIN), arm(c, r, a)))[a] * world.size / world.dt; }
fn rides(c: vec3u, r: u32, a: u32) -> f32 {
  if (weightOf(i32(r) + 1) == HEAVY) { return ridden(c, r, a); } var y = (vec3f(c) + 0.5) * world.size; var z = y; z[a] -= world.size;
  return ridden(c, r, a) + (height(z) - height(y)) / world.size * world.dt + vector(r, PROP)[a] * world.size / world.dt;
}
fn kept_(i: u32) -> vec3f { return vec3f(bitcast<f32>(atomicLoad(&clump[slot(i, STIFF)])), bitcast<f32>(atomicLoad(&clump[slot(i, STIFF + 1u)])), bitcast<f32>(atomicLoad(&clump[slot(i, STIFF + 2u)]))); }
fn keep3(i: u32, a: u32, v: f32) { atomicStore(&clump[slot(i, BEARS + a)], bitcast<i32>(v)); }
fn keepAll(i: u32, v: vec3f) { for (var a = 0u; a < 3u; a++) { atomicStore(&clump[slot(i, STIFF + a)], bitcast<i32>(v[a])); } }
