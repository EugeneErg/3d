// Слои жидкости на гранях: чья грань, сколько весит, как её держат твёрдые соседи.
// before.xyz – скорость, с которой ехала бы грань без трения; flow.xyz – с трением, пока её ищут; ease.w – вязкость клетки на плотность в долях налитого, м²/с.
@group(0) @binding(2) var<storage, read_write> seen: array<vec4f>;
@group(0) @binding(4) var<storage, read_write> flow: array<vec4f>;
@group(0) @binding(5) var<storage, read_write> before: array<vec4f>;
@group(0) @binding(6) var<storage, read_write> ease: array<vec4f>;
@group(0) @binding(7) var<storage, read_write> press: array<f32>;
@group(0) @binding(8) var<storage, read_write> walls: array<vec4f>; // xyz – как крепко держит грань стенка, на плотность, а на грани тела – скорость той жидкости, что делит её с телом, без прошлого давления (нет такой – что на грани было); w – вязкость самой жидкости, без вихрей, м²/с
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
// Как тянут друг друга твёрдое и слой жидкости рядом с ним, на плотность: c – чья грань жидкости, speed – как быстро она едет мимо.
fn tie(liquid: Layer, c: vec3i, a: u32, speed: f32) -> f32 { return liquid.density * grip(liquid, c, a, speed, max(walls[liquid.i].w, walls[liquid.j].w)) * world.dt / world.size; }
// И то же вдоль хода: жидкость между гранью и твёрдым впереди растягивается или сжимается. У ровной стенки это ноль, а на косом боку – заметная часть трения.
fn braced(liquid: Layer) -> f32 { return 2 * liquid.density * max(walls[liquid.i].w, walls[liquid.j].w) * world.dt / (world.size * world.size); }
// С какой скоростью грань a твёрдого r шла бы без трения (when = START) и идёт с ним (HAUL), м/с.
fn goes(c: vec3u, r: u32, a: u32, when: u32) -> f32 { var x = vec3f(c) + 0.5; x[a] -= 0.5; return (vector(r, when) + cross(vector(r, when + 3u), x - origin(r) - vector(r, COM)))[a] * world.size / world.dt; }
// Грань, которую жидкость делит с телом, хранит смесь двух скоростей. Трению нужна скорость самой жидкости: parted её достаёт, mixed кладёт обратно.
fn bodyPart(c: vec3u, i: u32, a: u32) -> f32 { let r = u32(owner_(i) - 1); return taken(i, a) * (goes(c, r, a, START) - goes(c, r, a, GIVEN)) + kept_(i)[a]; }
fn rest_(i: u32, a: u32) -> f32 { return 1 - taken(i, a); }
fn parted(c: vec3u, i: u32, a: u32, u: f32) -> f32 { return (u - bodyPart(c, i, a)) / rest_(i, a); }
fn mixed(c: vec3u, i: u32, a: u32, u: f32) -> f32 { return u * rest_(i, a) + bodyPart(c, i, a); }
// Почти всю грань занял кусок – скорости воды там нет, и делить не на что: грань ведёт он один.
fn shared_(i: u32, a: u32) -> bool { let w = taken(i, a); return owner_(i) != 0 && w > 0 && w < COVERED; }
fn thinner(i: u32, a: u32) -> f32 { let j = i - stride()[a]; if (seen[i].z + seen[j].z == 0) { return 0f; } return between(seen[i].z, seen[j].z); } // плотность жидкости на грани; ноль – её здесь нет
fn lone(i: u32, a: u32) -> f32 { let d = thinner(i, a); if (d == 0) { return 0f; } return (press[i] - press[i - stride()[a]]) / d; } // и что ей даёт прошлое давление
// Слой жидкости на грани тела тоньше клетки, и чем он тоньше, тем крепче тело его держит: какую долю разницы скоростей u он потеряет за шаг.
fn held_(i: u32, a: u32, u: f32) -> f32 {
  let j = i - stride()[a]; let own = max(walls[i].w, walls[j].w); let thick = rest_(i, a) * world.size; let v = max(abs(u), 1e-6); if (own <= 0) { return 0f; }
  let k = rub(v, 0.5 * thick, own) / (v * thick) * world.dt; return k / (1 + k);
}
// То, что даёт давление прошлого шага, м/с. Как в push.
fn pushedBy(i: u32, a: u32) -> f32 { let j = i - stride()[a]; return ease[i][a] * (press[i] - press[j]); }
