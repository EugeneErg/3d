/** Читает числа из памяти видеокарты. size – сколько байт, иначе всё. */
export async function read(gpu: GPUDevice, from: GPUBuffer, size = from.size): Promise<ArrayBuffer> {
  const out = gpu.createBuffer({ size, usage: GPUBufferUsage.COPY_DST | GPUBufferUsage.MAP_READ }), e = gpu.createCommandEncoder();
  e.copyBufferToBuffer(from, 0, out, 0, size); gpu.queue.submit([e.finish()]); await out.mapAsync(GPUMapMode.READ); const raw = out.getMappedRange().slice(0); out.destroy(); return raw;
}
