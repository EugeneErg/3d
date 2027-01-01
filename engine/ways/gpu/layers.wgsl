// Слои жидкости на гранях: чья грань, сколько весит, как её держат твёрдые соседи.
// before.xyz – скорость, с которой ехала бы грань без трения; flow.xyz – с трением, пока её ищут; ease.w – вязкость клетки на плотность в долях налитого, м²/с.
@group(0) @binding(2) var<storage, read_write> seen: array<vec4f>;
@group(0) @binding(4) var<storage, read_write> flow: array<vec4f>;
@group(0) @binding(5) var<storage, read_write> before: array<vec4f>;
@group(0) @binding(6) var<storage, read_write> ease: array<vec4f>;
@group(0) @binding(7) var<storage, read_write> press: array<f32>;
@group(0) @binding(8) var<storage, read_write> walls: array<vec4f>; // xyz – как крепко держит грань стенка, на плотность; w – вязкость самой жидкости, без вихрей, м²/с
fn kind(c: vec3i) -> f32 { if (any(c < vec3i(0)) || any(c >= vec3i(world.cells))) { return SOLID; } return before[node(vec3u(c))].w; }
fn wet(c: vec3i) -> bool { return kind(c) == LIQUID; }
fn along(a: u32) -> vec3i { var e = vec3i(0); e[a] = 1; return e; }
// Сдвинется ли эта грань: ноль – за ней стенка.
fn free(c: vec3i, a: u32) -> bool { return all(c >= vec3i(0)) && all(c <= vec3i(world.cells)) && ease[node(vec3u(c))][a] > 0; }
// Грань скорости a между клетками i и j: чья она и сколько там весит кубометр. Ноль – ничего нет.
struct Layer { i: u32, j: u32, firm: bool, density: f32 }
fn layer(c: vec3i, a: u32) -> Layer {
  let i = node(vec3u(c)); let j = i - stride()[a]; var l = Layer(i, j, taken(i, a) >= 0.5, 0f);
  if (l.firm) { l.density = weightOf(owner_(i)); } else if (seen[i].z + seen[j].z > 0) { l.density = between(seen[i].z, seen[j].z); }
  return l;
}
// Как крепко твёрдое держит слой жидкости, что движется мимо него со скоростью u, м/с: трение на скорость. Стенка это или кусок – закон один.
fn grip(l: Layer, c: vec3i, a: u32, speed: f32, own: f32) -> f32 {
  let h = world.size; let u = max(abs(speed), 1e-6);
  // Как быстро вода здесь меняет скорость: тяжесть и давление прошлого шага.
  let x = (vec3f(c) + 0.5) * h; var y = x; y[a] -= h; let change = abs((height(y) - height(x)) / h - (press[l.i] - press[l.j]) / (l.density * world.dt));
  return max(rub(u, 0.5 * h, own), sway(u, change, own)) / u;
}
// То, что даёт давление прошлого шага, м/с. Как в push.
fn pushedBy(i: u32, a: u32) -> f32 { let j = i - stride()[a]; return ease[i][a] * (press[i] - press[j]); }
