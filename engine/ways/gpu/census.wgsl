// Перепись: течёт ли здесь что-нибудь и что быстрее всего едет. По ней порядок шагов решает, чего можно не считать.
@group(0) @binding(1) var<storage, read_write> place: array<vec4f>;
@group(0) @binding(3) var<storage, read_write> sums: array<atomic<u32>>; // сколько текучих частиц; самая большая скорость, мм/с; самая большая вязкость текучего на плотность, мм²/с, в тысячных
@group(0) @binding(4) var<storage, read_write> mixes: array<Mix>;
@compute @workgroup_size(64) fn main(@builtin(global_invocation_id) id: vec3u) {
  let p = id.x; if (p >= world.count || left_(place[p])) { return; }
  var m = mixes[p]; if (massOf(&m) <= 0) { return; }
  if (!stands(&m)) { atomicAdd(&sums[0], 1u); let all = blend(&m, denseWarmth(&m)); atomicMax(&sums[2], u32(min(all.viscosity / all.density, 4f) * 1e9)); }
  atomicMax(&sums[1], u32(min(place[p].w, 4000f) * 1000));
}
