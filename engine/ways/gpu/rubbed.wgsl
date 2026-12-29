// Сколько скорости прибавило твёрдому в месте x трение жидкости: edges оставил его на гранях, которые оно заняло. Полка before – своя у каждого, кто спрашивает.
fn rubbed(x: vec3f, c: u32) -> f32 { let s = spot(x, c); var v = 0f; for (var k = 0u; k < 8u; k++) { let o = corner(k); v += share(o, s.part) * before[node(s.base + o)][c]; } return v; }
