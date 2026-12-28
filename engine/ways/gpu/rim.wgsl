// Грань a клетки c: какая её часть – кусок, и плечо от его середины до этой грани. Нет рядом жидкости – грань вся его: воздуху скорость не нужна.
@group(0) @binding(5) var<storage, read_write> before: array<vec4f>;
@group(0) @binding(7) var<storage, read_write> seen: array<vec4f>; // z – плотность жидкости
fn part(c: vec3u, i: u32, a: u32) -> f32 {
  let back = stride()[a]; if (c[a] == 0u || before[i].w == SOLID || before[i - back].w == SOLID || weightOf(owner_(i)) == 0) { return 0f; }
  let t = taken(i, a); return select(t, 1f, t > 0 && seen[i].z == 0 && seen[i - back].z == 0);
}
fn arm(c: vec3u, r: u32, a: u32) -> vec3f { var x = vec3f(c) + 0.5; x[a] -= 0.5; return x - origin(r) - vector(r, COM); }
fn kept_(i: u32) -> vec3f { return vec3f(bitcast<f32>(atomicLoad(&clump[slot(i, STIFF)])), bitcast<f32>(atomicLoad(&clump[slot(i, STIFF + 1u)])), bitcast<f32>(atomicLoad(&clump[slot(i, STIFF + 2u)]))); }
fn keepAll(i: u32, v: vec3f) { for (var a = 0u; a < 3u; a++) { atomicStore(&clump[slot(i, STIFF + a)], bitcast<i32>(v[a])); } }
