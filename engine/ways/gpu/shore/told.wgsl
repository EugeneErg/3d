// Что видеокарта рассказывает процессору в конце кадра: кто застыл сам по себе и что стало с каждой точкой тела.
struct Stray { at: vec3f, kind: u32, speed: vec3f, mate: u32, bulk: f32, warm: f32, wall: u32, spare: u32 } // место и скорость; вещество; номер частицы; объём, м³; температура, К; у стенки ли
const STRAYS = 4096u; // больше за кадр не называем: остальные подождут следующего
struct Told { many: atomic<u32>, spare0: u32, spare1: u32, spare2: u32, stray: array<Stray, STRAYS>, state: array<vec2f> } // state: сколько твёрдого осталось, м³ (меньше нуля – растаяла), и температура, К
@group(0) @binding(2) var<storage, read_write> mixes: array<Mix>;
@group(0) @binding(3) var<storage, read_write> place: array<vec4f>;
@group(0) @binding(4) var<storage, read_write> motion: array<vec4f>;
@group(0) @binding(5) var<storage, read_write> told: Told;
// Сколько места занимает само вещество частицы, без того, что на неё село.
fn ownBulk(m: ptr<function, Mix>, t: f32) -> f32 { let k = chief(m); return (*m).kg[k] * takes(k, t, settled(m, k, t)); }
