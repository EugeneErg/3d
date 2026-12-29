// Часть: как растянута – какое в ней напряжение – с какой силой тянет свои углы. Закон – ../law.h.
@group(0) @binding(1) var<storage, read> parts: array<Part>;
@group(0) @binding(2) var<storage, read> slots: array<vec4u>;
@group(0) @binding(3) var<storage, read> faces: array<vec4i>; // границы напротив углов: номер + 1, минус – мы вторые, ноль – снаружи
@group(0) @binding(4) var<storage, read> shift: array<vec4f>;
@group(0) @binding(5) var<storage, read_write> plastic: array<vec4f>; // куда утекла, две строки: без единицы; xx, yy, zz, сколько; xy, xz, yz
@group(0) @binding(6) var<storage, read_write> stress: array<Stress>;
@group(0) @binding(7) var<storage, read> crack: array<Crack>;
@group(0) @binding(8) var<storage, read_write> force: array<vec4f>;
const NEVER = 1e14; const ONE = mat3x3f(1, 0, 0, 0, 1, 0, 0, 0, 1);
const SIDES = array<vec3u, 4>(vec3u(1, 2, 3), vec3u(0, 3, 2), vec3u(0, 1, 3), vec3u(0, 2, 1));
fn outer(a: vec3f, b: vec3f) -> mat3x3f { return mat3x3f(a * b.x, a * b.y, a * b.z); }
// ln(1 + x), не теряя знаков при малом x.
fn log1(x: f32) -> f32 { return select(log(max(1 + x, 1e-6)), x * (1 - x * (0.5 - x / 3)), abs(x) < 0.01); }
@compute @workgroup_size(64) fn main(@builtin(global_invocation_id) id: vec3u) {
  let i = id.x; if (i >= arrayLength(&parts)) { return; } let s = slots[i]; let g = parts[i].rest; let volume = g[0].w; var ties = 0u; var f: array<vec3f, 4>;
  for (var k = 0u; k < 4u; k++) { let b = faces[i][k]; if (b == 0) { continue; } let c = u32(abs(b)) - 1u; let state = crack[c].state; if (state < GONE) { ties++; } if (state == WHOLE || state == PARTED) { continue; } let pull = crack[c].pull * select(-1f, 1f, b > 0); for (var j = 0; j < 3; j++) { f[SIDES[k][j]] += pull; } }
  if (ties == 0) { stress[i] = Stress(); for (var k = 0; k < 4; k++) { force[s[k]] = vec4f(f[k], 0); } return; } // зерно
  let o = shift[s.x]; let a = shift[s.y]; let b = shift[s.z]; let c = shift[s.w]; let h = outer(a.xyz - o.xyz, g[0].xyz) + outer(b.xyz - o.xyz, g[1].xyz) + outer(c.xyz - o.xyz, g[2].xyz); let round = (o.w + a.w + b.w + c.w) / 4;
  let F = ONE + h; let grows = h[0].x + h[1].y + h[2].z + (h[0].x * h[1].y - h[0].y * h[1].x) + (h[0].x * h[2].z - h[0].z * h[2].x) + (h[1].y * h[2].z - h[1].z * h[2].y) + determinant(h); // объём вырос на столько
  let own = plastic[i * 2u]; let cross_ = plastic[i * 2u + 1u]; let P = mat3x3f(own.x, cross_.x, cross_.y, cross_.x, own.y, cross_.z, cross_.y, cross_.z, own.z); let melts = world.yields < NEVER;
  var B = h + transpose(h) + h * transpose(h); if (melts) { B += F * P * transpose(F); } let size = exp(-2 * log1(grows) / 3); let mean = (B[0].x + B[1].y + B[2].z) / 3; var t = (B - mean * ONE) * (size * world.shear); var flowed = own.w; var soft = world.shear;
  if (melts) {
    let norm = sqrt(dot(t[0], t[0]) + dot(t[1], t[1]) + dot(t[2], t[2])); let from_ = pow(world.yields / world.hardens, 1 / world.power); let limit = sqrt(2f / 3) * world.hardens * pow(from_ + flowed, world.power); let whole = (1 + mean) * size;
    if (norm > limit) {
      flowed += (norm - limit) / (2 * world.shear * whole) * sqrt(2f / 3); t *= limit / norm; let back = inverse_(F); var C = back * (whole * ONE + t * (1 / world.shear)) * transpose(back); C = C * pow(determinant(C), -1f / 3);
      plastic[i * 2u] = vec4f(C[0].x - 1, C[1].y - 1, C[2].z - 1, flowed); plastic[i * 2u + 1u] = vec4f(C[0].y, C[0].z, C[1].z, 0);
    }
    if (flowed > 0) { soft = world.shear / (1 + 3 * world.shear * flowed / (world.hardens * pow(from_ + flowed, world.power))); }
  }
  let alone = min(world.bulk, 2 * soft); let p = alone * log1(grows) + (world.bulk - alone) * log1(round); t += p * ONE; let J = 1 + grows;
  stress[i] = Stress(vec4f(t[0].x / J, t[1].y / J, t[2].z / J, flowed), vec4f(t[0].y / J, t[0].z / J, t[1].z / J, f32(ties)));
  let q = -volume * t * transpose(inverse_(F)); let x = q * g[0].xyz; let y = q * g[1].xyz; let z = q * g[2].xyz; f[0] -= x + y + z; f[1] += x; f[2] += y; f[3] += z;
  for (var k = 0; k < 4; k++) { force[s[k]] = vec4f(f[k], volume * grows); }
}
fn inverse_(m: mat3x3f) -> mat3x3f { let a = cross(m[1], m[2]); let b = cross(m[2], m[0]); let c = cross(m[0], m[1]); return transpose(mat3x3f(a, b, c)) * (1 / dot(m[0], a)); }
