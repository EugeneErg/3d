// Кусок отвечает на толчок целиком (Batty и др., 2007).
const FINELY = 131072f;
fn total(r: u32, k: u32) -> f32 { return f32(atomicExchange(&clump[slot(r, k)], 0)) / FINELY; }
@compute @workgroup_size(4, 4, 4) fn main(@builtin(global_invocation_id) c: vec3u) {
  if (any(c >= world.cells)) { return; }
  let r = node(c); if (number(r) != i32(r) + 1) { return; } let weight = weightOf(number(r)); if (weight == 0) { return; }
  let push = vec3f(total(r, LEAN), total(r, LEAN + 1u), total(r, LEAN + 2u)); let turn = vec3f(total(r, LEAN + 3u), total(r, LEAN + 4u), total(r, LEAN + 5u));
  if (weight == HEAVY) { return; }
  store3(r, GIVEN, push / float(r, KG)); store3(r, GIVEN + 3u, eased(r, turn));
}
