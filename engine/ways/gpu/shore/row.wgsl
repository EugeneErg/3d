// Тело – строка в таблице кусков, в мерах сетки: клетки, шаги, частицы налитого.
@compute @workgroup_size(64) fn main(@builtin(global_invocation_id) id: vec3u) {
  let i = id.x; if (i >= points.hulks) { return; } let b = halfway(i);
  let h = world.size; let pace = world.dt / h; let grain = world.whole / world.rest; let u = turned(b.turn, vec3f(1, 0, 0)); let v = turned(b.turn, vec3f(0, 1, 0)); let w = turned(b.turn, vec3f(0, 0, 1));
  // Обращённый момент инерции из осей тела – в оси мира.
  let turn = mat3x3f(u, v, w); let own = mat3x3f(vec3f(b.ease.x, b.skew.x, b.skew.y), vec3f(b.skew.x, b.ease.y, b.skew.z), vec3f(b.skew.y, b.skew.z, b.ease.z)); let lazy = turn * own * transpose(turn) * (grain * h * h);
  let free = b.light > 0; atomicStore(&clump[body(i, HOME)], 0); atomicStore(&clump[body(i, FIRM)], select(1, 0, free)); store3(i, COM, b.at / h); store3(i, SPEED, b.speed * pace); store3(i, SPIN, b.spin * world.dt); keep_(i, KG, select(HEAVY, 1 / (b.light * grain), free)); keep_(i, WEIGHT, select(1f, densityOf(b), free)); // стоящему важно лишь, что он есть (weightOf)
  store3(i, LAZY, vec3f(lazy[0].x, lazy[1].y, lazy[2].z)); store3(i, LAZY + 3u, vec3f(lazy[1].x, lazy[2].y, lazy[2].x)); for (var k = GIVEN; k < LEAN; k++) { keep_(i, k, 0); } for (var k = START; k < TIES; k++) { keep_(i, k, 0); }
  // Опора: всё, что ускоряет тело, кроме воды и тяжести. Без неё лежащее тело каждый шаг «падало» бы и гнало из-под себя воду.
  store3(i, PROP, (b.drive - pull(b.at)) * world.dt * pace);
}
