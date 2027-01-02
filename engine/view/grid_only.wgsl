// Мир из одной жидкости.
fn through(p: vec3f, d: vec3f, m: u32, end: f32) -> Hit { return throughWater(p, d, m, end); }
fn faceAt(x: vec3f, n: vec3f) -> Face { return Face(eye.tint, 0f, n); } // непрозрачного твёрдого здесь нет, и никто не спросит
