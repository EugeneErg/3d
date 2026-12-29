// Твёрдое тело – форма и движение. Начало формы – середина масс.
struct Body {
  at: vec3f, light: f32,      // light – обращённая масса, 1/кг; ноль – стоит намертво
  turn: vec4f,                // поворот формы, кватернион
  speed: vec3f, round: f32,   // round – на сколько тело выступает за свои углы и грани: у шара – радиус
  spin: vec3f, reach: f32,    // reach – до самой дальней точки
  ease: vec3f, grips: f32,    // обращённый момент инерции в осях тела: xx, yy, zz; корень из трения о такое же
  skew: vec3f, kind: f32,     // xy, xz, yz; номер вещества
  corners: vec2u, planes: vec2u, // где в shape и сколько
  edges: vec2u, rings: u32, alive: u32, // где в links
}
fn turned(q: vec4f, v: vec3f) -> vec3f { return v + 2 * cross(q.xyz, cross(q.xyz, v) + q.w * v); }
fn back(q: vec4f, v: vec3f) -> vec3f { return turned(vec4f(-q.xyz, q.w), v); }
