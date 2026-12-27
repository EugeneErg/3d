// Плёнки набралось на целую частицу – срывается капля.
struct Cell { body: Mix, film: Mix, grain: Mix }
@group(0) @binding(1) var<storage, read_write> place: array<vec4f>;
@group(0) @binding(2) var<storage, read_write> motion: array<vec4f>;
@group(0) @binding(3) var<storage, read_write> pile: array<atomic<i32>>;
@group(0) @binding(5) var<storage, read_write> before: array<vec4f>;
@group(0) @binding(6) var<storage, read_write> mixes: array<Mix>;
@group(0) @binding(7) var<storage, read_write> cells: array<Cell>;
@group(0) @binding(8) var<storage, read_write> room: array<vec4f>;
@compute @workgroup_size(4, 4, 4) fn main(@builtin(global_invocation_id) c: vec3u) {
  if (any(c >= world.cells) || world.spares == 0u) { return; }
  let i = node(c); let one = world.whole / world.rest;
  if (before[i].w != AIR || cells[i].film.kg[MAIN] < one) { return; }
  // Висит, пока натяжение держит вес, и срывается, только если тянет от стенки или вдоль неё, но не в неё.
  let x = (vec3f(c) + 0.5) * world.size; let g = pull(x); var off = 0f; var into = 0f;
  for (var k = 0u; k < 6u; k++) {
    let a = k % 3u; let s = select(-1f, 1f, k > 2u); let q = i32(c[a]) + i32(s);
    if (q < 0 || q >= i32(world.cells[a])) { continue; }
    let j = select(i - stride()[a], i + stride()[a], k > 2u);
    if (before[j].w == SOLID && room[j].x == 1) { off = max(off, -g[a] * s); into = max(into, g[a] * s); }
  }
  let reach = sqrt(world.tension / (world.density * max(off, 0.001))); // капиллярная длина
  if (off < 0.05 * length(g) || into > off || cells[i].film.kg[MAIN] < max(one, 13 * world.density * reach * reach * reach)) { return; }
  var seed = i * 2654435761u + u32(world.time * 1000) * 40503u;
  for (var k = 0; k < 12; k++) {
    seed = seed * 747796405u + 2891336453u;
    let free = (seed >> 8u) % world.spares; let p = world.count - world.spares + free;
    if (place[p].y > -500) { continue; }
    if (atomicAdd(&pile[(free / 3u) * 24u + 21u + free % 3u], 1) != 0) { continue; } // место уже занял другой
    place[p] = vec4f(x, 0);
    for (var a = 0u; a < 3u; a++) { motion[p * 3u + a] = vec4f(0); }
    // Капля – кусок той же плёнки: те же вещества, то же тепло.
    let part = one / cells[i].film.kg[MAIN]; var drop: Mix;
    for (var n = 0u; n < world.kinds; n++) { drop.kg[n] = cells[i].film.kg[n] * part; cells[i].film.kg[n] -= drop.kg[n]; }
    drop.heat = cells[i].film.heat * part; cells[i].film.heat -= drop.heat;
    mixes[p] = drop; return;
  }
}
