// Притяжение к однородному шару: p – его середина и сила, м³/с², core – радиус. Снаружи – как к точке, внутри слабеет к середине: там тянет только то, что глубже.
fn drawnTo(p: vec4f, core: f32, x: vec3f) -> vec3f { if (p.w == 0) { return vec3f(0); } let d = p.xyz - x; let r = max(length(d), core); return p.w * d / (r * r * r); }
// Насколько глубоко в его яме точка x: работа, которую оно совершило бы, м²/с².
fn heightTo(p: vec4f, core: f32, x: vec3f) -> f32 { if (p.w == 0) { return 0f; } let r = distance(p.xyz, x); if (r >= core) { return p.w / r; } return p.w * (3 * core * core - r * r) / (2 * core * core * core); }
