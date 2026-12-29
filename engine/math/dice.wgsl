// Случайное целое из целого (PCG; Jarzynski и Olano, 2020).
fn shuffled(seed: u32) -> u32 { let s = seed * 747796405u + 2891336453u; let q = ((s >> ((s >> 28u) + 4u)) ^ s) * 277803737u; return (q >> 22u) ^ q; }
