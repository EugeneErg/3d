fn dusty(x: vec3f, n: vec3f) -> vec4f { return vec4f(0); } // воздух здесь не считаем, и пыль не летает
// Мир из одних тел.
fn through(p: vec3f, d: vec3f, m: u32, end: f32) -> Hit { return throughBody(p, d, m, end); }
fn faceAt(x: vec3f, n: vec3f) -> Face { return faceOfBody(x, n); }
