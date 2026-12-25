import type { Vector } from "../domain/vector.ts";
import { add, cross, dot, scale, unit } from "../domain/vector.ts";

/** A viewer walking around a point. */
export class OrbitCamera {
  yaw = 0.5;
  pitch = 0.35;
  distance = 3.4;
  readonly target: Vector;

  constructor(target: Vector) {
    this.target = target;
  }

  turn(dx: number, dy: number): void {
    this.yaw -= dx;
    this.pitch = Math.min(1.45, Math.max(0.03, this.pitch + dy));
  }
  zoom(factor: number): void {
    this.distance = Math.min(8, Math.max(1.2, this.distance * factor));
  }

  get forward(): Vector {
    const c = Math.cos(this.pitch);
    return [Math.sin(this.yaw) * c, -Math.sin(this.pitch), -Math.cos(this.yaw) * c];
  }
  get right(): Vector { return unit(cross(this.forward, [0, 1, 0])); }
  get up(): Vector { return cross(this.right, this.forward); }
  get position(): Vector { return add(this.target, scale(this.forward, -this.distance)); }

  /** Half-size of the view at distance 1. */
  spread(aspect: number): readonly [number, number] {
    const vertical = aspect > 1 ? 0.42 : 0.42 * Math.min(1.7, 1 / aspect);
    return [vertical * aspect, vertical];
  }

  /** Direction of the ray through a point of the screen, both coordinates from -1 to 1. */
  ray(x: number, y: number, aspect: number): Vector {
    const [w, h] = this.spread(aspect);
    return unit(add(add(this.forward, scale(this.right, x * w)), scale(this.up, y * h)));
  }
}

/** The piece of matter closest to the viewer along the ray, if any. */
export function pick(from: Vector, ray: Vector, count: number, data: Float32Array, reach: number): Vector | null {
  let best = Infinity, found: Vector | null = null;
  for (let i = 0; i < count; i++) {
    const p: Vector = [data[i * 4], data[i * 4 + 1], data[i * 4 + 2]], m = add(p, scale(from, -1)), t = dot(m, ray);
    if (t > 0 && t < best && dot(m, m) - t * t < reach * reach) { best = t; found = p; }
  }
  return found;
}
