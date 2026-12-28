import { CELL } from "../../world/records";
import { HOMES, SLOTS, type Memory } from "./memory";
import { HEAT } from "./parcel";
import type { Pipes } from "./pipes";
import type { Units } from "./units";

/** Сверка: по каждому веществу и теплу – сколько его в жидкости, газе, стенках, плёнке, тумане и снаружи, кг и Дж; given – сколько долили после начала. */
export interface Audit { homes: number[][]; given: number[] }

/** Складывает всё, что где лежит. Мир не меняет. */
export async function audit(gpu: GPUDevice, pipes: Pipes, memory: Memory, units: Units, count: number, given: number[]): Promise<Audit> {
  const { sums, store, nodes, tasks } = memory;
  const out = gpu.createBuffer({ size: sums.size + 48, usage: GPUBufferUsage.COPY_DST | GPUBufferUsage.MAP_READ }), e = gpu.createCommandEncoder();
  e.clearBuffer(sums);
  const pass = e.beginComputePass();
  pass.setBindGroup(0, tasks.audit);
  [count, nodes].forEach((n, i) => { const g = Math.ceil(n / 64), wide = Math.max(1, Math.min(g, 1024)); pass.setPipeline(pipes.audit[i]!); pass.dispatchWorkgroups(wide, Math.ceil(g / wide)); });
  pass.end();
  e.copyBufferToBuffer(sums, 0, out, 0, sums.size); e.copyBufferToBuffer(store, (nodes - 1) * CELL * 4, out, sums.size, 48);
  gpu.queue.submit([e.finish()]); await out.mapAsync(GPUMapMode.READ);
  const raw = out.getMappedRange(), n = new Int32Array(raw, 0, HOMES * SLOTS), beyond = new Float32Array(raw, sums.size, SLOTS);
  const homes = Array.from({ length: HOMES }, (_, h) => Array.from({ length: SLOTS }, (_, k) => n[h * SLOTS + k]! * (k === HEAT ? units.sumJoule : units.sumKg)));
  homes.push([...beyond]); out.destroy();
  return { homes, given: [...given] };
}
