// Мир из одних частиц.
fn through(p: vec3f, d: vec3f, m: u32, end: f32) -> Hit { return throughWater(p, d, m, end); }
fn faceAt(x: vec3f, n: vec3f) -> Face { return faceOfGrain(x, n); }
