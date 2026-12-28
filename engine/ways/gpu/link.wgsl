// В каждой клетке – цепочка её твёрдых частиц: по ней кусок находит соседа.
@compute @workgroup_size(64) fn main(@builtin(global_invocation_id) id: vec3u) {
  let p = id.x; if (piece(p) <= 0) { return; } atomicStore(&touch[note(p, 0u)], atomicExchange(&touch[first(node(cellOf(place[p].xyz)))], i32(p) + 1));
}
