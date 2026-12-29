// Одно дело за раз: над всеми касаниями или над всеми телами.
override task = 0u; override over = 0u; // над чем: 0 – касания, 1 – тела
@compute @workgroup_size(64) fn main(@builtin(global_invocation_id) id: vec3u) { if (over == 0) { borne(id.x, task); } else { moved(id.x, task); } }
