// Узел: складывает силы своих углов и двигает их. Порвалось вокруг – углы делятся на группы, которые ничто не держит вместе. Пишет только в свои места.
struct Node { at: vec3f, from_: u32, many: u32, a: u32, b: u32, c: u32 } // место в покое; где лежат его углы и сколько их
@group(0) @binding(1) var<storage, read> nodes: array<Node>;
@group(0) @binding(2) var<storage, read_write> web: array<u32>; // узлу: где его границы, сколько; граница – номер, свои углы той и другой стороны, что с ней; в конце – группа каждого угла
@group(0) @binding(3) var<storage, read_write> shift: array<vec4f>;
@group(0) @binding(4) var<storage, read_write> speed: array<vec4f>;
@group(0) @binding(5) var<storage, read> force: array<vec4f>;
@group(0) @binding(6) var<storage, read_write> dirty: array<atomic<u32>>;
@group(0) @binding(7) var<storage, read> crack: array<Crack>;
@group(0) @binding(8) var<storage, read_write> ball: Ball;
struct Ball { at: vec3f, a: f32, speed: vec3f, b: f32, kick: array<atomic<i32>, 4> }
const FINE = 1048576f; const MOST = 32u;
fn regroup(i: u32, n: Node, names: u32) {
  let from_ = web[i * 2u]; let many = web[i * 2u + 1u]; var name: array<u32, MOST>; for (var k = 0u; k < n.many; k++) { name[k] = k; }
  for (var j = 0u; j < many; j++) { web[from_ + j * 2u + 1u] = min(crack[web[from_ + j * 2u] >> 10u].state, GONE); }
  for (var again = true; again;) { again = false; for (var j = 0u; j < many; j++) { if (web[from_ + j * 2u + 1u] != WHOLE) { continue; } let w = web[from_ + j * 2u]; let a = w & 31u; let b = (w >> 5u) & 31u; let least = min(name[a], name[b]); if (name[a] != least || name[b] != least) { name[a] = least; name[b] = least; again = true; } } }
  for (var k = 0u; k < n.many; k++) { web[names + n.from_ + k] = name[k]; }
}
@compute @workgroup_size(64) fn main(@builtin(global_invocation_id) id: vec3u) {
  let i = id.x; if (i >= arrayLength(&nodes)) { return; } let n = nodes[i]; let names = arrayLength(&web) - arrayLength(&shift); if (atomicLoad(&dirty[i]) != 0) { atomicStore(&dirty[i], 0u); regroup(i, n, names); }
  var pull: array<vec4f, MOST>; var mass: array<vec2f, MOST>;
  for (var k = 0u; k < n.many; k++) { let g = web[names + n.from_ + k]; let f = force[n.from_ + k]; pull[g] += f; mass[g] += vec2f(speed[n.from_ + k].w, shift[n.from_ + k].w); }
  for (var g = 0u; g < n.many; g++) {
    if (mass[g].x == 0) { continue; } let first = n.from_ + g; var v = speed[first].xyz + pull[g].xyz * (world.dt / mass[g].x); let u = shift[first].xyz; let q = n.at + u + v * world.dt - ball.at - ball.speed * world.dt; let l = length(q);
    if (l < world.ball) { let d = q * ((world.ball - l) / l / world.dt); v += d; let j = d * mass[g].x * FINE; atomicAdd(&ball.kick[0], i32(j.x)); atomicAdd(&ball.kick[1], i32(j.y)); atomicAdd(&ball.kick[2], i32(j.z)); }
    pull[g] = vec4f(v, pull[g].w); mass[g].y = 0;
  }
  for (var k = 0u; k < n.many; k++) { let g = web[names + n.from_ + k]; mass[g].y += rests(n.from_ + k); }
  for (var k = 0u; k < n.many; k++) { let g = web[names + n.from_ + k]; let s = n.from_ + k; let v = pull[g].xyz; speed[s] = vec4f(v, speed[s].w); shift[s] = vec4f(shift[s].xyz + v * world.dt, pull[g].w / mass[g].y); }
}
fn rests(s: u32) -> f32 { return speed[s].w * world.spare.x; } // объём части по массе её угла
