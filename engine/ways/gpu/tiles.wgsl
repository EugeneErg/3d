// Считать только там, где есть что считать. Поле разбито на плитки 8×4×4, в списке лежат непустые.
@group(0) @binding(1) var<storage, read_write> tiles: array<u32>;
const TILE = vec3u(8u, 4u, 4u);
fn tileGrid() -> vec3u { return (world.cells + TILE - 1u) / TILE; }
fn tileCount() -> u32 { let g = tileGrid(); return g.x * g.y * g.z; }
fn tileAt(n: u32) -> vec3u { let g = tileGrid(); let t = tiles[n]; return vec3u(t % g.x, (t / g.x) % g.y, t / (g.x * g.y)) * TILE; }
