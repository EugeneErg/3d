// Общее для страниц: камера под пальцами и место подписи на экране.
import type { OrbitCamera } from "../../../web/src/ui/orbitCamera.ts";

export function walk(canvas: HTMLCanvasElement, camera: OrbitCamera): void {
  const fingers = new Map<number, PointerEvent>();
  canvas.onpointerdown = (e) => { fingers.set(e.pointerId, e); canvas.setPointerCapture(e.pointerId); };
  canvas.onpointermove = (e) => {
    const old = fingers.get(e.pointerId);
    if (!old) return;
    const second = [...fingers.values()].find((f) => f.pointerId !== e.pointerId);
    if (second) camera.zoom(Math.hypot(old.clientX - second.clientX, old.clientY - second.clientY) / Math.max(1, Math.hypot(e.clientX - second.clientX, e.clientY - second.clientY)));
    else camera.turn((e.clientX - old.clientX) * 0.006, (e.clientY - old.clientY) * 0.006);
    fingers.set(e.pointerId, e);
  };
  canvas.onpointercancel = canvas.onpointerup = (e) => { fingers.delete(e.pointerId); };
  canvas.onwheel = (e) => { e.preventDefault(); camera.zoom(Math.exp(e.deltaY * 0.001)); };
}
/** Место точки на экране – для подписи под ней. */
export function where(canvas: HTMLCanvasElement, camera: OrbitCamera, point: readonly [number, number, number]): string {
  const w = canvas.clientWidth, h = canvas.clientHeight, [sx, sy] = camera.spread(w / h), eye = camera.position;
  const dot = (a: readonly number[], b: readonly number[]): number => a[0]! * b[0]! + a[1]! * b[1]! + a[2]! * b[2]!;
  const d = [point[0] - eye[0]!, point[1] - eye[1]!, point[2] - eye[2]!], far = dot(d, camera.forward);
  return `translate(-50%,0) translate(${(w / 2) * (1 + dot(d, camera.right) / far / sx)}px,${(h / 2) * (1 - dot(d, camera.up) / far / sy)}px)`;
}
