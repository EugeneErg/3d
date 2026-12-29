// Тело берёт накопленное и едет.
override task = 0u; // 0 – тяжесть, 1 – собрать толчки, 2 – проехать шаг, 3 – перепись
const GONE = 20f; // м ниже пола: дальше тело не нужно никому
@compute @workgroup_size(64) fn main(@builtin(global_invocation_id) id: vec3u) {
  let i = id.x; if (i >= crowd.room) { return; } var b = body[i]; if (b.light == 0 || b.alive == 0) { return; }
  if (task == 0) {
    b.speed += (yard.pull + drawnTo(yard.pulls[0], yard.cores[0], b.at) + drawnTo(yard.pulls[1], yard.cores[1], b.at)) * yard.dt;
    // Вращение без внешних сил: момент хранится, а не скорость, поэтому длинное тело кувыркается само (неявный шаг в осях тела, Catto, 2015, по памяти).
    let w = back(b.turn, b.spin); let I = lazyOf(b); let l = I * w; let f = yard.dt * cross(w, l);
    let J = I + yard.dt * (skewed(w) * I - skewed(l)); b.spin = turned(b.turn, w - solve(J, f));
  }
  if (task == 1) { var v: vec3f; var w: vec3f; for (var k = 0u; k < 3u; k++) { v[k] = f32(atomicExchange(&crowd.jolt[i * JOLT + k], 0)) / SPEEDS; w[k] = f32(atomicExchange(&crowd.jolt[i * JOLT + 3u + k], 0)) / SPINS; } b.speed += v; b.spin += w; }
  if (task == 2) {
    // Кого толкнули сразу после поиска касаний, тот может уехать дальше, чем для него смотрели, и проскочить сквозь стенку, о которой не знает. Тогда ищем заново.
    let way = (length(b.speed) + length(b.spin) * b.reach) * yard.dt; let left = atomicSub(&crowd.jolt[i * JOLT + 8u], i32(min(way * 1e6, 1e8))); if (left < i32(min(way * 1e6, 1e9))) { atomicStore(&crowd.strayed, 1u); }
    b.at += b.speed * yard.dt; let h = b.spin * yard.dt * 0.5; b.turn = normalize(b.turn + vec4f(h * b.turn.w + cross(h, b.turn.xyz), -dot(h, b.turn.xyz))); if (b.at.y < -GONE) { b.alive = 0u; } }
  if (task == 3) { atomicMax(&crowd.fastest, i32((length(b.speed) + length(b.spin) * b.reach) * 1000 + 0.5)); return; }
  body[i] = b;
}
fn skewed(v: vec3f) -> mat3x3f { return mat3x3f(vec3f(0, v.z, -v.y), vec3f(-v.z, 0, v.x), vec3f(v.y, -v.x, 0)); }
fn inverse_(m: mat3x3f) -> mat3x3f { let a = cross(m[1], m[2]); let b = cross(m[2], m[0]); let c = cross(m[0], m[1]); return transpose(mat3x3f(a, b, c)) * (1 / dot(m[0], a)); }
fn lazyOf(b: Body) -> mat3x3f { return inverse_(mat3x3f(vec3f(b.ease.x, b.skew.x, b.skew.y), vec3f(b.skew.x, b.ease.y, b.skew.z), vec3f(b.skew.y, b.skew.z, b.ease.z))); }
fn solve(m: mat3x3f, v: vec3f) -> vec3f { return inverse_(m) * v; }
