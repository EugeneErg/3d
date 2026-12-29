// Кто в какой клетке: луч спрашивает только тех, кто на пути. Клеток немного, у каждой список тел: номер тела и где следующий; ноль – конец.
const WIDE = 32u; const HIGH = 20u; const DEEP = 20u; const NEST = vec3u(WIDE, HIGH, DEEP); const LISTS = 2u + WIDE * HIGH * DEEP; // впереди: сколько записей роздано; список тех, кто выходит за край; списки клеток
const ENTRIES = 65535u;
fn nestCell() -> vec3f { return eye.cells * eye.size / vec3f(NEST); }
fn nestAt(c: vec3u) -> u32 { return 2u + c.x + NEST.x * (c.y + NEST.y * c.z); }
