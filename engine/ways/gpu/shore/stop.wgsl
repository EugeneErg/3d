// Частица, зашедшая в тело, выходит из него. Ту, что в толще воды, останавливает давление, и скорость её здесь не меняется, как при любой правке места (shift).
// Капле давление ничего не скажет: она ударяется о тело сама. Вода не отскакивает, вдоль поверхности едет плёнкой, и сколько толчка потеряла, столько тело получило.
@group(0) @binding(4) var<storage, read_write> place: array<vec4f>;
@group(0) @binding(5) var<storage, read_write> motion: array<vec4f>;
@group(0) @binding(6) var<storage, read_write> seen: array<vec4f>;
@group(0) @binding(7) var<storage, read_write> doors: array<vec4f>;
const SLIP = 0.25; // дальше этой доли клетки за шаг частицу не сдвигаем
@compute @workgroup_size(64) fn main(@builtin(global_invocation_id) id: vec3u) {
  let p = id.x; if (p >= world.count || doors[p].w <= 0) { return; } var m = mixes[p]; if (m.apart > 0) { return; } // та, что едет с телом, в нём и живёт
  let x = place[p].xyz; let r = u32(atomicLoad(&clump[slot(node(cellOf(x)), KEY)]) - 1); let h = hulks[r]; let n = doors[p].xyz; let alone = 1 - inside(x);
  let to = x + n * min(doors[p].w, SLIP * world.size);
  if (all(to > vec3f(0)) && all(to < vec3f(world.cells) * world.size) && room[node(cellOf(to))].x == 0) { place[p] = vec4f(to, place[p].w); }
  if (alone == 0) { return; }
  let all_ = blend(&m, denseWarmth(&m)); let hold = filmed(all_.viscosity / all_.density, world.size * pow(world.rest, -1f / 3)) * world.dt;
  let v = vec3f(motion[p * 3u].x, motion[p * 3u + 1u].x, motion[p * 3u + 2u].x) - h.speed - cross(h.spin, x - h.at); let across = min(dot(v, n), 0f) * n;
  let lost = alone * (across + (v - dot(v, n) * n) * hold / (1 + hold)); for (var a = 0u; a < 3u; a++) { motion[p * 3u + a].x -= lost[a]; }
  pushed(r, lost * massOf(&m) * world.rest / world.whole * world.dt / world.size, (x - h.at) / world.size);
}
