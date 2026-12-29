// Тело, у которого есть чем заплатить, делится надвое. Кто делится ещё раз – решает следующий проход, все сразу.
const TRIES = 6u; const ROUND = 3u; // из стольких проб каждая ROUND-я – кольцевая
var<private> dice: u32;
fn roll() -> f32 { dice = dice * 747796405u + 2891336453u; let w = ((dice >> ((dice >> 28u) + 4u)) ^ dice) * 277803737u; return f32((w >> 22u) ^ w) / 4294967296; } // PCG, по памяти
// Где в теле слабое место, не знает никто: точка внутри случайная. Но куда через неё пойдёт трещина, решает растяжение: вокруг места удара тело тянет
// по кругу – трещины расходятся от него веером, содержат направление удара и режут длинные клинья; и чуть слабее от него прочь – оттуда кольца (Лоун, 1993, по памяти).
fn flaw(b: Body, f: Fate, k: u32) -> vec4f {
  var at = vec3f(0); var all = 0f; for (var c = 0u; c < b.corners.y; c++) { let w = -log(max(roll(), 1e-6)); at += shape[b.corners.x + c].xyz * w; all += w; } at /= all;
  let away = at - f.spot; let fan = cross(f.push, away); let ring = (k + 1u) % ROUND == 0u; let n = select(fan, away, ring || dot(fan, fan) < 1e-6 * dot(away, away)); return vec4f(normalize(n), dot(normalize(n), at));
}
fn areaOf() -> f32 { let c = piece.faces - 1u; var a = vec3f(0); for (var j = 1u; j + 1u < piece.size[c]; j++) { a += cross(piece.ring[c][j] - piece.ring[c][0], piece.ring[c][j + 1u] - piece.ring[c][0]) / 2; } return length(a); }
// Кладёт piece на место i. Начало – в новой середине масс. false – не поместилось, и на полке ничего не изменилось.
var<private> corner: array<vec3f, 32>; var<private> name: array<array<u32, RING>, FACES>; var<private> corners: u32;
fn named(near: f32) -> bool {
  corners = 0; var all = 0u;
  for (var f = 0u; f < piece.faces; f++) { for (var k = 0u; k < piece.size[f]; k++) { let p = piece.ring[f][k]; var j = 0u; for (; j < corners; j++) { if (distance(corner[j], p) <= near) { break; } } if (j == corners) { if (corners + piece.faces >= SHAPE) { return false; } corner[j] = p; corners++; } name[f][k] = j; all++; } }
  return piece.faces * 2u + all * 2u <= LINKS; // граней, их обходов и рёбер – каждое ребро в двух обходах
}
fn lay(i: u32, was: Body, b: Bulk, mass: f32) {
  let from_ = i * SHAPE; let base = i * LINKS; var next = base + piece.faces * 2u; var reach = 0f; var o = was;
  for (var k = 0u; k < corners; k++) { let p = corner[k] - b.middle; shape[from_ + k] = vec4f(p, 0); reach = max(reach, length(p)); }
  for (var f = 0u; f < piece.faces; f++) {
    shape[from_ + corners + f] = vec4f(piece.out[f].xyz, piece.out[f].w - dot(piece.out[f].xyz, b.middle)); var n = 0u;
    for (var k = 0u; k < piece.size[f]; k++) { let c = name[f][k]; if (c != name[f][(k + 1u) % piece.size[f]]) { links[next + n] = c; n++; } } // углы, слившиеся в один, в обходе стоят однажды
    links[base + f * 2u] = next; links[base + f * 2u + 1u] = n; next += n;
  }
  o.edges.x = next; o.edges.y = 0;
  for (var f = 0u; f < piece.faces; f++) { let r = links[base + f * 2u]; let n = links[base + f * 2u + 1u]; for (var k = 0u; k < n; k++) { let p = links[r + k]; let q = links[r + (k + 1u) % n]; if (p < q) { links[next] = p; links[next + 1u] = q; next += 2u; o.edges.y++; } } }
  let e = easing(b, mass / b.volume); let off = turned(was.turn, b.middle);
  o.at = was.at + off; o.speed = was.speed + cross(was.spin, off); o.light = 1 / mass; o.reach = reach; o.ease = e[0]; o.skew = e[1]; o.corners = vec2u(from_, corners); o.planes = vec2u(from_ + corners, piece.faces); o.rings = base; o.alive = 1u; body[i] = o;
}
// Сколько запасено рядом с точкой: у места разрыва больше всего, к концам сходит на нет, как момент в балке, – по квадрату.
fn stored(f: Fate, x: vec3f) -> f32 { let d = dot(f.plane.xyz, x) - f.plane.w; let l = clamp(1 - abs(d) / select(f.long.x, f.long.y, d > 0), 0f, 1f); return l * l; }
fn moved(f: Fate, by: vec3f, charge: f32) -> Fate { return Fate(vec4f(f.plane.xyz, f.plane.w - dot(f.plane.xyz, by)), f.long, charge, 0u, f.spot - by, 0f, f.push, 0f); }
@compute @workgroup_size(4) fn main(@builtin(global_invocation_id) id: vec3u) {
  let i = id.x; if (i >= crowd.room) { return; } var f = fate[i]; if (f.charge <= 0) { return; } let b = body[i]; let costs = stuff[u32(b.kind) * 2u].w; let slack = 1e-5 * b.reach; fate[i].charge = 0; take(b);
  var plane = f.plane;
  if (f.fresh == 0) {
    // Трещина идёт там, где за свой метр освобождает больше: лучшее из нескольких слабых мест.
    dice = bitcast<u32>(b.at.x) ^ (bitcast<u32>(b.at.y) * 2654435769u) ^ bitcast<u32>(b.at.z + f.charge) ^ (i * 3266489917u); piece = whole; let all = bulkOf().volume; var best = 0f;
    for (var k = 0u; k < TRIES; k++) { let p = flaw(b, f, k); if (!slice(p, 1f, slack)) { continue; } let v = bulkOf().volume; if (min(v, all - v) < yard.crumb) { continue; } let gain = min(v, all - v) / areaOf(); if (gain > best) { best = gain; plane = p; } }
    // Платит то, что трещина освободила рядом с собой, – меньшая половина: иначе весь кусок оплачивал бы тонкую чешуйку.
    if (best * f.charge < costs * all) { return; }
  }
  if (!slice(plane, 1f, slack)) { return; } let cost = areaOf() * costs; if (f.charge < cost) { return; } let one = bulkOf(); let fits = named(slack);
  if (!fits || !slice(plane, -1f, slack) || !named(slack)) { return; } let two = bulkOf(); if (min(one.volume, two.volume) < yard.crumb) { return; }
  let n = crowd.seats + atomicAdd(&crowd.shards, 1u); if (n >= crowd.room) { atomicSub(&crowd.shards, 1u); return; } // места кончились: остаётся как есть
  let mass = 1 / b.light; let share = two.volume / (one.volume + two.volume); let x = one.volume * stored(f, one.middle); let y = two.volume * stored(f, two.middle); let left = f.charge - cost; let part = y / max(x + y, 1e-20);
  lay(n, b, two, mass * share); fate[n] = moved(f, two.middle, left * part);
  slice(plane, 1f, slack); named(slack); lay(i, b, one, mass * (1 - share)); fate[i] = moved(f, one.middle, left * (1 - part)); atomicStore(&crowd.broke, 1u);
}
