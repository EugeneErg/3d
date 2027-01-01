// Нить у частицы струи. Наклонов скорости у такой частицы нет, и на их месте (motion, три строки) записано, какова нить рядом с ней. Единственное место, где сказано, что где лежит: пишет закон струи, читают перенос и картинка.
const THREAD_OFF = 1u; const THREAD_WIDE = 6u; const THREAD_UP = 7u; // где в двенадцати числах сдвиг, радиус и up: при рождении их кладёт parcel
struct Thread {
  v: vec3f, off: vec3f,  // скорость; насколько частица в стороне от оси, м
  down: f32, wide: f32, up: f32, // докуда нить ниже неё, м, ноль – здесь свободный конец, меньше нуля – частица уже в луже, но нить от носика ещё держит её; радиус, м; докуда нить выше неё, м, меньше нуля – частица ещё в кране
  way: vec3f, next: f32, // куда нить летит; во сколько раз она толще у следующей частицы
}
const RESTS = -1f;
fn threadOf(a: vec4f, b: vec4f, c: vec4f) -> Thread { let l = max(length(c.yzw), 1e-6); return Thread(vec3f(a.x, b.x, c.x), a.yzw, b.y, b.z, b.w, c.yzw / l, l); }
fn threadRow(t: Thread, row: u32) -> vec4f { if (row == 0) { return vec4f(t.v.x, t.off); } if (row == 1) { return vec4f(t.v.y, t.down, t.wide, t.up); } return vec4f(t.v.z, t.way * t.next); }
