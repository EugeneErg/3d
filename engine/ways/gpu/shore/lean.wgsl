// Давление толкает тело: каждую его точку – по её объёму.
@compute @workgroup_size(64) fn main(@builtin(global_invocation_id) id: vec3u) { let p = id.x; if (p >= points.many) { return; } let m = markOf(p); if (m.inside && m.bulk > 0 && !mote(hulks[m.r])) { nudge(m.x, m.bulk, m.r); } }
