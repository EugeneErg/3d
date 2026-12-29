struct Ball { at: vec3f, a: f32, speed: vec3f, b: f32, kick: array<atomic<i32>, 4> }
@group(0) @binding(8) var<storage, read_write> ball: Ball;
@compute @workgroup_size(1) fn main() { ball.at += ball.speed * world.dt; var k = vec3f(0); for (var a = 0; a < 3; a++) { k[a] = f32(atomicExchange(&ball.kick[a], 0)) / 1048576; } ball.speed -= k / world.heavy; }
