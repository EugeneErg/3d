// Притяжение к одному телу: его место и сила, м³/с². Одно на жидкость, твёрдое и газ.
const CORE = 0.0025; // (5 см)²: ближе к центру притяжение не растёт
fn drawnTo(p: vec4f, x: vec3f) -> vec3f { let d = p.xyz - x; return p.w * d / pow(dot(d, d) + CORE, 1.5); }
// Насколько глубоко в его яме точка x: работа, которую оно совершило бы, м²/с².
fn heightTo(p: vec4f, x: vec3f) -> f32 { let d = p.xyz - x; return p.w / sqrt(dot(d, d) + CORE); }
