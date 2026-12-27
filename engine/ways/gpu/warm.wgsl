// Масштаб тепла взят с запасом: счётчик не переполнится и при двух тысячах частиц в клетке.
// Частицы говорят клетке, сколько в ней вещества и тепла.
@group(0) @binding(1) var<storage, read_write> place: array<vec4f>;
@group(0) @binding(3) var<storage, read_write> pile: array<atomic<i32>>;
@group(0) @binding(6) var<storage, read_write> stuff: array<vec4f>;
@compute @workgroup_size(64) fn main(@builtin(global_invocation_id) id: vec3u) {
  if (id.x >= world.count) { return; }
  if (place[id.x].y < -500) { stuff[id.x].y = 0; return; } // вылилась за край мира
  let i = node(cellOf(place[id.x].xyz)) * 24u; let s = stuff[id.x];
  atomicAdd(&pile[i + 12u], i32(round(s.y * 8192f)));
  atomicAdd(&pile[i + 13u], i32(round(s.y * s.x / 1000 * 1024f)));
}
