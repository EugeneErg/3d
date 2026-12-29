// Насколько вырос объём каждой части сейчас. Нужно только почти несжимаемому: там давление общее с соседями, и опоздай оно на шаг – тело раскачается само.
@group(0) @binding(1) var<storage, read> parts: array<Part>;
@group(0) @binding(2) var<storage, read> slots: array<vec4u>;
@group(0) @binding(3) var<storage, read> shift: array<vec4f>;
@group(0) @binding(5) var<storage, read_write> force: array<vec4f>;
@compute @workgroup_size(64) fn main(@builtin(global_invocation_id) id: vec3u) {
  let i = id.x; if (i >= arrayLength(&parts)) { return; } let s = slots[i]; let g = parts[i].rest; let o = shift[s.x].xyz;
  let grows = growthOf(outer(shift[s.y].xyz - o, g[0].xyz) + outer(shift[s.z].xyz - o, g[1].xyz) + outer(shift[s.w].xyz - o, g[2].xyz)); for (var k = 0; k < 4; k++) { force[s[k]].w = g[0].w * grows; }
}
