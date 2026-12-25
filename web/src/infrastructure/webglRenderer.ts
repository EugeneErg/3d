import { pieceSize } from "../application/ports.ts";
import type { Pieces } from "../application/ports.ts";
import type { Scene } from "../domain/scene.ts";
import type { Substance } from "../domain/substance.ts";
import type { Vector } from "../domain/vector.ts";
import { add, cross, scale, unit } from "../domain/vector.ts";
import type { Program, Target } from "./gl.ts";
import { program, target } from "./gl.ts";
import * as shader from "./shaders.ts";

export interface View {
  readonly position: Vector;
  readonly forward: Vector;
  readonly right: Vector;
  readonly up: Vector;
  spread(aspect: number): readonly [number, number];
}

const sun = unit([0.45, 1, 0.55]);
const sunRight = unit(cross([0, 0, 1], sun)), sunUp = cross(sun, sunRight);
const sunSpread = 1.7, shadowSize = 1024;

/** Draws pieces of matter as one smooth surface. */
export class WebglRenderer {
  private readonly gl: WebGL2RenderingContext;
  private readonly canvas: HTMLCanvasElement;
  private readonly splat: Program;
  private readonly smooth: Program;
  private readonly final: Program;
  private readonly edge: Program;
  private readonly buffer: WebGLBuffer;
  private readonly edges: WebGLBuffer;
  private readonly shadow: Target;
  private front: Target | null = null;
  private back: Target | null = null;

  constructor(canvas: HTMLCanvasElement) {
    const gl = canvas.getContext("webgl2", { antialias: false, alpha: false, powerPreference: "high-performance" });
    if (!gl || !gl.getExtension("EXT_color_buffer_float")) throw new Error("Нужен браузер с WebGL 2");
    this.gl = gl;
    this.canvas = canvas;
    this.splat = program(gl, shader.splatVertex, shader.splatFragment);
    this.smooth = program(gl, shader.screenVertex, shader.smoothFragment);
    this.final = program(gl, shader.screenVertex, shader.finalFragment);
    this.edge = program(gl, shader.edgeVertex, shader.edgeFragment);
    this.buffer = gl.createBuffer()!;
    this.edges = gl.createBuffer()!;
    gl.bindBuffer(gl.ARRAY_BUFFER, this.edges);
    gl.bufferData(gl.ARRAY_BUFFER, new Float32Array(boxEdges()), gl.STATIC_DRAW);
    this.shadow = target(gl, shadowSize, shadowSize, [[gl.R32F, gl.RED, gl.FLOAT], [gl.RGBA8, gl.RGBA, gl.UNSIGNED_BYTE]], true);
  }

  draw(scene: Scene, pieces: Pieces, substances: readonly Substance[], view: View): void {
    const { gl } = this, radius = scene.grain * 0.52;
    this.fit();
    const front = this.front!, back = this.back!, spread = view.spread(front.width / front.height);
    const sunEye = add(scale(scene.vessel, 0.5), scale(sun, 5));

    gl.bindBuffer(gl.ARRAY_BUFFER, this.buffer);
    gl.bufferData(gl.ARRAY_BUFFER, pieces.data, gl.STREAM_DRAW);
    gl.enableVertexAttribArray(0);
    gl.vertexAttribPointer(0, 4, gl.FLOAT, false, pieceSize * 4, 0);
    gl.enableVertexAttribArray(1);
    gl.vertexAttribPointer(1, 1, gl.FLOAT, false, pieceSize * 4, 16);
    gl.enable(gl.DEPTH_TEST);
    this.splat.use();
    gl.uniform1f(this.splat.at("radius"), radius);
    this.look(this.splat, sunEye, sunRight, sunUp, scale(sun, -1), [sunSpread, sunSpread]);
    this.scatter(this.shadow, pieces.count, shadowSize / 2 / sunSpread, 1);
    this.look(this.splat, view.position, view.right, view.up, view.forward, spread);
    this.scatter(front, pieces.count, front.height / 2 / spread[1], 0);
    gl.disable(gl.DEPTH_TEST);
    gl.disableVertexAttribArray(0);
    gl.disableVertexAttribArray(1);

    this.smooth.use();
    gl.uniform1f(this.smooth.at("pixels"), front.height / 2 / spread[1]);
    for (const wide of [2.6, 1.6, 0.8]) {
      gl.uniform1f(this.smooth.at("radius"), radius * wide);
      this.blur(front, back, 1, 0);
      this.blur(back, front, 0, 1);
    }

    gl.bindFramebuffer(gl.FRAMEBUFFER, null);
    gl.viewport(0, 0, this.canvas.width, this.canvas.height);
    this.final.use();
    this.look(this.final, view.position, view.right, view.up, view.forward, spread);
    for (const [name, v] of [["vessel", scene.vessel], ["sun", sun], ["sunRight", sunRight], ["sunUp", sunUp], ["sunEye", sunEye]] as const)
      gl.uniform3f(this.final.at(name), ...v);
    gl.uniform1f(this.final.at("sunSpread"), sunSpread);
    gl.uniform1f(this.final.at("grain"), scene.grain);
    gl.uniform3fv(this.final.at("palette"), Float32Array.from({ length: 48 }, (_, i) => substances[Math.floor(i / 3)]?.color[i % 3] ?? 0));
    this.bind(this.final, "surface", 0, front.textures[0]);
    this.bind(this.final, "substance", 1, front.textures[1]);
    this.bind(this.final, "shadow", 2, this.shadow.textures[0]);
    gl.drawArrays(gl.TRIANGLES, 0, 3);

    this.edge.use();
    this.look(this.edge, view.position, view.right, view.up, view.forward, spread);
    gl.uniform3f(this.edge.at("vessel"), ...scene.vessel);
    this.bind(this.edge, "surface", 0, front.textures[0]);
    gl.bindBuffer(gl.ARRAY_BUFFER, this.edges);
    gl.enableVertexAttribArray(0);
    gl.vertexAttribPointer(0, 3, gl.FLOAT, false, 0, 0);
    gl.enable(gl.BLEND);
    gl.blendFunc(gl.SRC_ALPHA, gl.ONE_MINUS_SRC_ALPHA);
    gl.drawArrays(gl.LINES, 0, 24);
    gl.disable(gl.BLEND);
    gl.disableVertexAttribArray(0);
  }

  private look(p: Program, eye: Vector, right: Vector, up: Vector, forward: Vector, spread: readonly [number, number]): void {
    const { gl } = this;
    for (const [name, v] of [["eye", eye], ["right", right], ["up", up], ["forward", forward]] as const) gl.uniform3f(p.at(name), ...v);
    gl.uniform2f(p.at("spread"), ...spread);
  }

  private scatter(to: Target, count: number, pixels: number, parallel: number): void {
    const { gl } = this;
    gl.bindFramebuffer(gl.FRAMEBUFFER, to.framebuffer);
    gl.drawBuffers([gl.COLOR_ATTACHMENT0, gl.COLOR_ATTACHMENT1]);
    gl.viewport(0, 0, to.width, to.height);
    gl.clearBufferfv(gl.COLOR, 0, [99, 0, 0, 0]);
    gl.clearBufferfv(gl.COLOR, 1, [0, 0, 0, 0]);
    gl.clearBufferfv(gl.DEPTH, 0, [1]);
    gl.uniform1f(this.splat.at("pixels"), pixels);
    gl.uniform1f(this.splat.at("parallel"), parallel);
    gl.drawArrays(gl.POINTS, 0, count);
  }

  private blur(from: Target, to: Target, x: number, y: number): void {
    const { gl } = this;
    gl.bindFramebuffer(gl.FRAMEBUFFER, to.framebuffer);
    gl.drawBuffers([gl.COLOR_ATTACHMENT0]);
    gl.viewport(0, 0, to.width, to.height);
    gl.uniform2i(this.smooth.at("along"), x, y);
    this.bind(this.smooth, "source", 0, from.textures[0]);
    gl.drawArrays(gl.TRIANGLES, 0, 3);
  }

  private bind(p: Program, name: string, unitIndex: number, texture: WebGLTexture): void {
    const { gl } = this;
    gl.activeTexture(gl.TEXTURE0 + unitIndex);
    gl.bindTexture(gl.TEXTURE_2D, texture);
    gl.uniform1i(p.at(name), unitIndex);
  }

  private fit(): void {
    const { gl, canvas } = this, ratio = Math.min(devicePixelRatio || 1, 1.5);
    const w = Math.max(16, Math.round(canvas.clientWidth * ratio)), h = Math.max(16, Math.round(canvas.clientHeight * ratio));
    if (this.front && canvas.width === w && canvas.height === h) return;
    canvas.width = w;
    canvas.height = h;
    this.front?.dispose();
    this.back?.dispose();
    this.front = target(gl, w, h, [[gl.R32F, gl.RED, gl.FLOAT], [gl.RGBA8, gl.RGBA, gl.UNSIGNED_BYTE]], true);
    this.back = target(gl, w, h, [[gl.R32F, gl.RED, gl.FLOAT]], false);
  }
}

function boxEdges(): number[] {
  const out: number[] = [];
  for (let axis = 0; axis < 3; axis++)
    for (let side = 0; side < 4; side++)
      for (const end of [0, 1]) {
        const p = [0, 0, 0];
        p[axis] = end;
        p[(axis + 1) % 3] = side & 1;
        p[(axis + 2) % 3] = side >> 1;
        out.push(...p);
      }
  return out;
}
