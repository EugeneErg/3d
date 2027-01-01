// Тело мельче клетки сетка не видит. Что за жидкость вокруг него и куда течёт, узнаёт процессор: он и считает, как она его несёт (cpu/soak.hpp).
// Ответ лежит на месте скорости от воды: water – куда течёт, swirl – плотность, кг/м³, и вязкость, Па·с; плотность ноль – жидкости здесь нет.
@group(0) @binding(4) var<storage, read_write> flow: array<vec4f>;
@group(0) @binding(5) var<storage, read_write> seen: array<vec4f>;
@compute @workgroup_size(64) fn main(@builtin(global_invocation_id) id: vec3u) {
  let n = id.x; if (n >= points.hulks || !mote(hulks[n])) { return; } let x = hulks[n].at; hulks[n].swirl = vec3f(0); if (any(x <= vec3f(0)) || any(x >= vec3f(world.cells) * world.size)) { return; }
  let i = node(cellOf(x)); if (seen[i].z == 0 || seen[i].w < 0.5) { return; } let l = bed(i); var near_ = poured(l); if (massOf(&near_) <= 0) { return; } let own = blend(&near_, told(l, WARMTH));
  hulks[n].water = stream(x); hulks[n].swirl = vec3f(own.density, own.viscosity, 0);
}
