import type { View } from "../application/ports.ts";
import { type Stuff, water as waterOptics } from "../domain/stiff.ts";
import type { Vector } from "../domain/vector.ts";
import { add, cross, scale, unit } from "../domain/vector.ts";
import type { Program, Target } from "./gl.ts";
import { program, target } from "./gl.ts";
import * as shader from "./stiffShaders.ts";
import { ballSize, cornerSize, type Film, type Shapes } from "./stiffEngine.ts";

const sun = unit([0.42, 1, 0.55]);
const sunRight = unit(cross([0, 0, 1], sun)), sunUp = cross(sun, sunRight);
const sunSpread = 1.6, shadowSize = 1536, reliefSize = 512, reliefEye = 5;
const looks: Record<Stuff["look"], number> = { rock: 0, clear: 1, metal: 2, sand: 3, wood: 4, rope: 5, rubber: 6 };
const finePerGrain = 12, big = 0.05;

interface DepthMap {
  readonly framebuffer: WebGLFramebuffer;
  readonly texture: WebGLTexture;
}
/** Where parallel rays come from when a depth map is drawn. */
interface Lookout {
  readonly position: Vector;
  readonly right: Vector;
  readonly up: Vector;
  readonly forward: Vector;
  readonly spread: number;
  readonly size: number;
}

/** What the renderer has to know of a scene. */
export interface Place {
  readonly vessel: Vector;
  readonly waterCell?: number;
  readonly space?: boolean;
}

interface Picture {
  readonly many: WebGLFramebuffer;
  readonly one: WebGLFramebuffer;
  readonly color: WebGLTexture;
  readonly depth: WebGLTexture;
  readonly dispose: () => void;
}

/** Draws faceted bodies, grains and transparent water. */
export class StiffRenderer {
  private readonly gl: WebGL2RenderingContext;
  private readonly canvas: HTMLCanvasElement;
  private readonly programs: Record<"solid" | "clearShadow" | "clearFront" | "clearBack" | "clear" | "crumb" | "sphere" | "sand" | "ground" | "dropDepth" | "smooth" | "water" | "wire", Program>;
  private readonly cornerBuffer: WebGLBuffer;
  private readonly ballBuffer: WebGLBuffer;
  private readonly dropBuffer: WebGLBuffer;
  private readonly stoneBuffer: WebGLBuffer;
  private readonly wireBuffer: WebGLBuffer;
  private readonly shadow: DepthMap;
  /** Heights of the scene seen from above and from below: between them there is matter that hides the sky. */
  private readonly above: DepthMap;
  private readonly below: DepthMap;
  private picture: Picture | null = null;
  private front: Target | null = null;
  private back: Target | null = null;
  private rear: Target | null = null;
  private readonly film: WebGLTexture;
  private filmed = -1;
  private width = 0;
  private height = 0;

  constructor(gl: WebGL2RenderingContext, canvas: HTMLCanvasElement) {
    this.gl = gl;
    this.canvas = canvas;
    const make = (v: string, f: string) => program(gl, v, f);
    this.programs = {
      solid: make(shader.solidVertex, shader.solidFragment), clearShadow: make(shader.solidVertex, shader.clearShadowFragment),
      clearFront: make(shader.solidVertex, shader.clearFrontFragment), clearBack: make(shader.solidVertex, shader.clearBackFragment), clear: make(shader.solidVertex, shader.clearFragment), crumb: make(shader.crumbVertex, shader.solidFragment),
      sphere: make(shader.sphereVertex, shader.sphereFragment), sand: make(shader.sandVertex, shader.sandFragment),
      ground: make(shader.screenVertex, shader.groundFragment), dropDepth: make(shader.dropVertex, shader.dropDepthFragment),  smooth: make(shader.screenVertex, shader.smoothFragment),
      water: make(shader.screenVertex, shader.waterFragment), wire: make(shader.wireVertex, shader.wireFragment),
    };
    [this.cornerBuffer, this.ballBuffer, this.dropBuffer, this.stoneBuffer, this.wireBuffer] = Array.from({ length: 5 }, () => gl.createBuffer()!) as [WebGLBuffer, WebGLBuffer, WebGLBuffer, WebGLBuffer, WebGLBuffer];
    gl.bindBuffer(gl.ARRAY_BUFFER, this.stoneBuffer);
    gl.bufferData(gl.ARRAY_BUFFER, stone(), gl.STATIC_DRAW);
    gl.bindBuffer(gl.ARRAY_BUFFER, this.wireBuffer);
    gl.bufferData(gl.ARRAY_BUFFER, new Float32Array(wires), gl.STATIC_DRAW);
    this.film = gl.createTexture()!;
    gl.activeTexture(gl.TEXTURE7);
    gl.bindTexture(gl.TEXTURE_3D, this.film);
    gl.texImage3D(gl.TEXTURE_3D, 0, gl.R8, 1, 1, 1, 0, gl.RED, gl.UNSIGNED_BYTE, new Uint8Array(1));
    gl.texParameteri(gl.TEXTURE_3D, gl.TEXTURE_MIN_FILTER, gl.LINEAR_MIPMAP_NEAREST);
    gl.texParameteri(gl.TEXTURE_3D, gl.TEXTURE_MAG_FILTER, gl.LINEAR);
    for (const k of [gl.TEXTURE_WRAP_S, gl.TEXTURE_WRAP_T, gl.TEXTURE_WRAP_R]) gl.texParameteri(gl.TEXTURE_3D, k, gl.CLAMP_TO_EDGE);
    this.shadow = this.depthMap(shadowSize);
    this.above = this.depthMap(reliefSize);
    this.below = this.depthMap(reliefSize);
  }

  draw(scene: Place, shapes: Shapes, stuffs: readonly Stuff[], view: View): void {
    this.fit();
    const { gl, programs, width, height } = this, spread = view.spread(width / height), { balls } = shapes;
    const sunEye = add(scale(scene.vessel, 0.5), scale(sun, 5));
    const groups = split(balls, stuffs);
    gl.bindBuffer(gl.ARRAY_BUFFER, this.cornerBuffer);
    gl.bufferData(gl.ARRAY_BUFFER, shapes.corners, gl.STREAM_DRAW);
    gl.bindBuffer(gl.ARRAY_BUFFER, this.ballBuffer);
    gl.bufferData(gl.ARRAY_BUFFER, groups.data, gl.STREAM_DRAW);

    const [w, , d] = scene.vessel, middle: Vector = [w / 2, 0, d / 2], wide = Math.max(w, d) / 2 + 0.25;
    const fromSun: Lookout = { position: sunEye, right: sunRight, up: sunUp, forward: scale(sun, -1), spread: sunSpread, size: shadowSize };
    const fromAbove: Lookout = { position: add(middle, [0, reliefEye, 0]), right: [1, 0, 0], up: [0, 0, 1], forward: [0, -1, 0], spread: wide, size: reliefSize };
    const fromBelow: Lookout = { position: add(middle, [0, -reliefEye, 0]), right: [1, 0, 0], up: [0, 0, -1], forward: [0, 1, 0], spread: wide, size: reliefSize };
    const setup = (p: Program, from: Lookout | null) => {
      p.use();
      const v = from ?? view;
      for (const [name, value] of [["eye", v.position], ["right", v.right], ["up", v.up], ["forward", v.forward], ["sun", sun], ["sunRight", sunRight], ["sunUp", sunUp], ["sunEye", sunEye], ["vessel", scene.vessel]] as const)
        gl.uniform3f(p.at(name), ...value);
      gl.uniform2f(p.at("spread"), ...(from ? ([from.spread, from.spread] as const) : spread));
      gl.uniform1f(p.at("parallel"), Number(!!from));
      gl.uniform1f(p.at("space"), Number(!!scene.space));
      gl.uniform1f(p.at("dark"), Number(!!scene.space));
      gl.uniform4f(p.at("plan"), middle[0], middle[2], wide, reliefEye);
      gl.uniform1f(p.at("sunSpread"), sunSpread);
      gl.uniform1f(p.at("pixels"), from ? from.size / 2 / from.spread : height / 2 / spread[1]);
      gl.uniform3fv(p.at("colors"), Float32Array.from({ length: 48 }, (_, i) => stuffs[Math.floor(i / 3)]?.color[i % 3] ?? 0.5));
      gl.uniform1iv(p.at("looks"), Int32Array.from({ length: 16 }, (_, i) => looks[stuffs[i]?.look ?? "rock"]));
      const grown = stuffs.find((s) => s.structure)?.structure;
      gl.uniform1f(p.at("crystalSize"), grown?.grain ?? 0.007);
      gl.uniform1fv(p.at("shares"), Array.from({ length: 4 }, (_, i) => grown?.minerals[i]?.share ?? 0));
      gl.uniform3fv(p.at("minerals"), Array.from({ length: 4 }, (_, i) => grown?.minerals[i]?.color ?? [0.5, 0.5, 0.5]).flat());
      if (from) return;
      this.bind(p, "shadow", 0, this.shadow.texture);
      this.bind(p, "above", 5, this.above.texture);
      this.bind(p, "below", 6, this.below.texture);
    };
    const anyClear = stuffs.some((s) => s.look === "clear");
    const facets = (p: Program, from: Lookout | null, clear: boolean, more?: () => void) => {
      setup(p, from);
      gl.uniform1i(p.at("clear"), Number(clear));
      more?.();
      gl.bindBuffer(gl.ARRAY_BUFFER, this.cornerBuffer);
      this.attributes([[0, 3], [1, 3], [2, 3], [3, 1], [4, 1]], cornerSize, 0, 0);
      gl.drawArrays(gl.TRIANGLES, 0, shapes.corners.length / cornerSize);
      this.release(5);
    };
    const matter = (from: Lookout | null) => {
      facets(programs.solid, from, false);
      if (from === fromSun && anyClear) facets(programs.clearShadow, from, true);
      if (groups.crumbs[1]) {
        setup(programs.crumb, from);
        gl.bindBuffer(gl.ARRAY_BUFFER, this.stoneBuffer);
        this.attributes([[0, 3], [1, 3]], 6, 0, 0);
        this.ballAttributes(groups.crumbs[0]);
        gl.drawArraysInstanced(gl.TRIANGLES, 0, 60, groups.crumbs[1]);
        this.release(5);
      }
      if (groups.big[1]) {
        setup(programs.sphere, from);
        this.ballAttributes(groups.big[0]);
        gl.drawArraysInstanced(gl.TRIANGLE_STRIP, 0, 4, groups.big[1]);
        this.release(5);
      }
      if (groups.sand[1]) {
        setup(programs.sand, from);
        gl.uniform1f(programs.sand.at("share"), from ? 0.6 : 0.3);
        this.ballAttributes(groups.sand[0]);
        gl.drawArraysInstanced(gl.POINTS, 0, from ? 3 : finePerGrain, groups.sand[1]);
        this.release(5);
      }
    };

    gl.disable(gl.BLEND);
    gl.enable(gl.DEPTH_TEST);
    gl.depthFunc(gl.LEQUAL);
    this.unbind();
    for (const [map, from] of [[this.shadow, fromSun], [this.above, fromAbove], [this.below, fromBelow]] as const) {
      if (scene.space && from !== fromSun) continue;  // there is no sky to hide
      gl.bindFramebuffer(gl.FRAMEBUFFER, map.framebuffer);
      gl.viewport(0, 0, from.size, from.size);
      gl.clear(gl.DEPTH_BUFFER_BIT);
      matter(from);
    }

    const picture = this.picture!;
    gl.bindFramebuffer(gl.FRAMEBUFFER, picture.many);
    gl.viewport(0, 0, width, height);
    gl.clear(gl.DEPTH_BUFFER_BIT | gl.COLOR_BUFFER_BIT);
    setup(programs.ground, null);
    gl.drawArrays(gl.TRIANGLES, 0, 3);
    matter(null);
    setup(programs.wire, null);
    gl.bindBuffer(gl.ARRAY_BUFFER, this.wireBuffer);
    this.attributes([[0, 3]], 3, 0, 0);
    gl.enable(gl.BLEND);
    gl.blendFunc(gl.SRC_ALPHA, gl.ONE_MINUS_SRC_ALPHA);
    gl.depthMask(false);
    if (!scene.space) gl.drawArrays(gl.LINES, 0, wires.length / 3);
    gl.depthMask(true);
    gl.disable(gl.BLEND);
    this.release(1);
    const settle = () => {
      gl.bindFramebuffer(gl.READ_FRAMEBUFFER, picture.many);
      gl.bindFramebuffer(gl.DRAW_FRAMEBUFFER, picture.one);
      gl.blitFramebuffer(0, 0, width, height, 0, 0, width, height, gl.COLOR_BUFFER_BIT, gl.NEAREST);
      gl.blitFramebuffer(0, 0, width, height, 0, 0, width, height, gl.DEPTH_BUFFER_BIT, gl.NEAREST);
    };
    settle();
    if (anyClear) {
      const rear = this.rear!;
      gl.bindFramebuffer(gl.FRAMEBUFFER, rear.framebuffer);
      gl.clearBufferfv(gl.COLOR, 0, [0, 1, 0, 0]);
      gl.clearBufferfv(gl.DEPTH, 0, [0]);
      gl.depthFunc(gl.GREATER);
      facets(programs.clearBack, null, true);
      gl.depthFunc(gl.LEQUAL);
      gl.bindFramebuffer(gl.FRAMEBUFFER, this.front!.framebuffer);
      gl.clearBufferfv(gl.COLOR, 0, [99, 0, 0, 0]);
      gl.clearBufferfv(gl.DEPTH, 0, [1]);
      facets(programs.clearFront, null, true);
      gl.disable(gl.DEPTH_TEST);
      this.smoothen(spread, 0.03, [1.6, 1]);
      gl.enable(gl.DEPTH_TEST);
      gl.bindFramebuffer(gl.FRAMEBUFFER, picture.many);
      facets(programs.clear, null, true, () => {
        const p = programs.clear, each = <T>(f: (s: Stuff | undefined) => T) => Array.from({ length: 16 }, (_, i) => f(stuffs[i]));
        gl.uniform3fv(p.at("absorb"), each((s) => s?.optics?.absorption ?? [0, 0, 0]).flat());
        gl.uniform1fv(p.at("refraction"), each((s) => s?.optics?.index ?? 1));
        gl.uniform1fv(p.at("haze"), each((s) => s?.optics?.haze ?? 0));
        this.bind(p, "picture", 1, picture.color);
        this.bind(p, "depthMap", 2, picture.depth);
        this.bind(p, "back", 3, rear.textures[0]!);
        this.bind(p, "wet", 4, this.front!.textures[0]!);
      });
      this.unbind();
      settle();
    }

    this.water(scene, shapes, setup);
  }

  private water(scene: Place, shapes: Shapes, setup: (p: Program, from: Lookout | null) => void): void {
    const { gl, programs, width, height } = this, front = this.front!, picture = this.picture!, { film } = shapes, cell = scene.waterCell ?? 0;
    gl.bindFramebuffer(gl.FRAMEBUFFER, front.framebuffer);
    gl.viewport(0, 0, width, height);
    gl.clearBufferfv(gl.COLOR, 0, [99, 0, 0, 0]);
    if (film?.loose.length) {  // lone drops as balls of their true volume
      gl.clearBufferfv(gl.DEPTH, 0, [1]);
      gl.bindBuffer(gl.ARRAY_BUFFER, this.dropBuffer);
      gl.bufferData(gl.ARRAY_BUFFER, film.loose, gl.STREAM_DRAW);
      this.attributes([[0, 3]], 3, 0, 0);
      setup(programs.dropDepth, null);
      gl.uniform1f(programs.dropDepth.at("radius"), cell * 0.31);
      this.bind(programs.dropDepth, "depthMap", 1, picture.depth);
      gl.drawArrays(gl.POINTS, 0, film.loose.length / 3);
      this.release(1);
    }
    if (film && film.sides[0] && film.number !== this.filmed) this.pour(film);
    gl.disable(gl.DEPTH_TEST);
    gl.bindFramebuffer(gl.FRAMEBUFFER, null);
    gl.viewport(0, 0, width, height);
    const p = programs.water;
    setup(p, null);
    gl.uniform1f(p.at("some"), Number(!!film?.sides[0]));
    gl.uniform1f(p.at("grain"), cell / 2);
    if (film) gl.uniform3f(p.at("tank"), film.sides[0] * cell / 2, film.sides[1] * cell / 2, film.sides[2] * cell / 2);
    gl.uniform3f(p.at("waterAbsorb"), ...waterOptics.absorption);
    this.bind(p, "picture", 1, picture.color);
    this.bind(p, "drops", 2, front.textures[0]!);
    this.bind(p, "depthMap", 4, picture.depth);
    gl.activeTexture(gl.TEXTURE7);
    gl.bindTexture(gl.TEXTURE_3D, this.film);
    gl.uniform1i(p.at("film"), 7);
    gl.drawArrays(gl.TRIANGLES, 0, 3);
    gl.bindTexture(gl.TEXTURE_3D, null);
    this.unbind();
  }
  /** Sends the field of water to the card. Its smaller copies let rays cross empty air in long steps. */
  private pour({ sides, full, number }: Film): void {
    const { gl } = this;
    this.filmed = number;
    gl.activeTexture(gl.TEXTURE7);
    gl.bindTexture(gl.TEXTURE_3D, this.film);
    gl.pixelStorei(gl.UNPACK_ALIGNMENT, 1);
    gl.texImage3D(gl.TEXTURE_3D, 0, gl.R8, ...sides, 0, gl.RED, gl.UNSIGNED_BYTE, full);
    gl.generateMipmap(gl.TEXTURE_3D);
  }

  /** Smooths the distances in `front`, keeping edges. */
  private smoothen(spread: readonly [number, number], radius: number, widths: readonly number[]): void {
    const { gl, height, width } = this, p = this.programs.smooth, front = this.front!, back = this.back!;
    p.use();
    gl.uniform1f(p.at("pixels"), height / 2 / spread[1]);
    gl.viewport(0, 0, width, height);
    for (const wide of widths) {
      gl.uniform1f(p.at("radius"), radius * wide);
      for (const [from, to, x, y] of [[front, back, 1, 0], [back, front, 0, 1]] as const) {
        gl.bindFramebuffer(gl.FRAMEBUFFER, to.framebuffer);
        gl.uniform2i(p.at("along"), x, y);
        this.bind(p, "source", 0, from.textures[0]!);
        gl.drawArrays(gl.TRIANGLES, 0, 3);
      }
    }
  }

  private ballAttributes(first: number): void {
    const { gl } = this;
    gl.bindBuffer(gl.ARRAY_BUFFER, this.ballBuffer);
    this.attributes([[2, 4], [3, 4], [4, 1]], ballSize, first, 1);
  }
  private attributes(list: readonly (readonly [index: number, size: number])[], stride: number, first: number, divisor: number): void {
    const { gl } = this;
    let offset = first * stride;
    for (const [index, size] of list) {
      gl.enableVertexAttribArray(index);
      gl.vertexAttribPointer(index, size, gl.FLOAT, false, stride * 4, offset * 4);
      gl.vertexAttribDivisor(index, divisor);
      offset += size;
    }
  }
  private release(count: number): void {
    for (let i = 0; i < count; i++) { this.gl.disableVertexAttribArray(i); this.gl.vertexAttribDivisor(i, 0); }
  }
  private bind(p: Program, name: string, slot: number, texture: WebGLTexture): void {
    const { gl } = this;
    gl.activeTexture(gl.TEXTURE0 + slot);
    gl.bindTexture(gl.TEXTURE_2D, texture);
    gl.uniform1i(p.at(name), slot);
  }
  private unbind(): void {
    const { gl } = this;
    for (let i = 0; i < 7; i++) { gl.activeTexture(gl.TEXTURE0 + i); gl.bindTexture(gl.TEXTURE_2D, null); }
  }
  private depthMap(size: number): DepthMap {
    const { gl } = this, texture = this.depthTexture(size, size), framebuffer = gl.createFramebuffer()!;
    gl.bindFramebuffer(gl.FRAMEBUFFER, framebuffer);
    gl.framebufferTexture2D(gl.FRAMEBUFFER, gl.DEPTH_ATTACHMENT, gl.TEXTURE_2D, texture, 0);
    gl.drawBuffers([gl.NONE]);
    return { framebuffer, texture };
  }
  private depthTexture(w: number, h: number): WebGLTexture {
    const { gl } = this, t = gl.createTexture()!;
    gl.bindTexture(gl.TEXTURE_2D, t);
    gl.texImage2D(gl.TEXTURE_2D, 0, gl.DEPTH_COMPONENT24, w, h, 0, gl.DEPTH_COMPONENT, gl.UNSIGNED_INT, null);
    for (const k of [gl.TEXTURE_MIN_FILTER, gl.TEXTURE_MAG_FILTER]) gl.texParameteri(gl.TEXTURE_2D, k, gl.NEAREST);
    for (const k of [gl.TEXTURE_WRAP_S, gl.TEXTURE_WRAP_T]) gl.texParameteri(gl.TEXTURE_2D, k, gl.CLAMP_TO_EDGE);
    return t;
  }

  private fit(): void {
    const { gl, canvas } = this, ratio = Math.min(devicePixelRatio || 1, 1.75);
    const w = Math.max(16, Math.round(canvas.clientWidth * ratio)), h = Math.max(16, Math.round(canvas.clientHeight * ratio));
    if (canvas.width !== w || canvas.height !== h) { canvas.width = w; canvas.height = h; }
    if (this.picture && this.width === w && this.height === h) return;
    this.width = w;
    this.height = h;
    this.picture?.dispose();
    for (const t of [this.front, this.back, this.rear]) t?.dispose();
    this.picture = this.makePicture(w, h);
    this.front = target(gl, w, h, [[gl.R32F, gl.RED, gl.FLOAT]], true);
    this.back = target(gl, w, h, [[gl.R32F, gl.RED, gl.FLOAT]], false);
    this.rear = target(gl, w, h, [[gl.RGBA16F, gl.RGBA, gl.HALF_FLOAT]], true);
  }
  /** Four samples per pixel for straight edges, then a plain copy that water can look through. */
  private makePicture(w: number, h: number): Picture {
    const { gl } = this, many = gl.createFramebuffer()!, one = gl.createFramebuffer()!;
    const buffers = ([[gl.RGBA8, gl.COLOR_ATTACHMENT0], [gl.DEPTH_COMPONENT24, gl.DEPTH_ATTACHMENT]] as const).map(([format, place]) => {
      const b = gl.createRenderbuffer()!;
      gl.bindFramebuffer(gl.FRAMEBUFFER, many);
      gl.bindRenderbuffer(gl.RENDERBUFFER, b);
      gl.renderbufferStorageMultisample(gl.RENDERBUFFER, Math.min(4, gl.getParameter(gl.MAX_SAMPLES) as number), format, w, h);
      gl.framebufferRenderbuffer(gl.FRAMEBUFFER, place, gl.RENDERBUFFER, b);
      return b;
    });
    const depth = this.depthTexture(w, h), color = gl.createTexture()!;
    gl.bindTexture(gl.TEXTURE_2D, color);
    gl.texImage2D(gl.TEXTURE_2D, 0, gl.RGBA8, w, h, 0, gl.RGBA, gl.UNSIGNED_BYTE, null);
    for (const k of [gl.TEXTURE_MIN_FILTER, gl.TEXTURE_MAG_FILTER]) gl.texParameteri(gl.TEXTURE_2D, k, gl.LINEAR);
    for (const k of [gl.TEXTURE_WRAP_S, gl.TEXTURE_WRAP_T]) gl.texParameteri(gl.TEXTURE_2D, k, gl.CLAMP_TO_EDGE);
    gl.bindFramebuffer(gl.FRAMEBUFFER, one);
    gl.framebufferTexture2D(gl.FRAMEBUFFER, gl.COLOR_ATTACHMENT0, gl.TEXTURE_2D, color, 0);
    gl.framebufferTexture2D(gl.FRAMEBUFFER, gl.DEPTH_ATTACHMENT, gl.TEXTURE_2D, depth, 0);
    return {
      many, one, color, depth,
      dispose: () => { buffers.forEach((b) => gl.deleteRenderbuffer(b)); gl.deleteTexture(depth); gl.deleteTexture(color); gl.deleteFramebuffer(many); gl.deleteFramebuffer(one); },
    };
  }
}

type Range = readonly [first: number, count: number];
/** Balls sorted by the way they are drawn: smooth spheres, angular crumbs, sand. */
function split(balls: Float32Array, stuffs: readonly Stuff[]): { data: Float32Array; big: Range; crumbs: Range; sand: Range } {
  const n = balls.length / ballSize, kind = new Uint8Array(n), count = [0, 0, 0];
  for (let i = 0; i < n; i++) {
    kind[i] = balls[i * ballSize + 3]! >= big || stuffs[balls[i * ballSize + 8]!]?.look === "metal" ? 0 : stuffs[balls[i * ballSize + 8]!]?.look === "sand" ? 2 : 1;
    count[kind[i]!]!++;
  }
  const first = [0, count[0]!, count[0]! + count[1]!], next = [...first], data = new Float32Array(balls.length);
  for (let i = 0; i < n; i++) data.set(balls.subarray(i * ballSize, (i + 1) * ballSize), next[kind[i]!]!++ * ballSize);
  return { data, big: [first[0]!, count[0]!], crumbs: [first[1]!, count[1]!], sand: [first[2]!, count[2]!] };
}

/** An icosahedron with its corners pushed about: position and flat normal. */
function stone(): Float32Array {
  const t = (1 + Math.sqrt(5)) / 2, push = [1, 0.82, 1.1, 0.9, 0.78, 1.05, 0.95, 1.12, 0.85, 1, 0.92, 1.08];
  const corner = ([[-1, t, 0], [1, t, 0], [-1, -t, 0], [1, -t, 0], [0, -1, t], [0, 1, t], [0, -1, -t], [0, 1, -t], [t, 0, -1], [t, 0, 1], [-t, 0, -1], [-t, 0, 1]] as Vector[])
    .map((c, i) => scale(unit(c), push[i]!));
  const face = [[0, 11, 5], [0, 5, 1], [0, 1, 7], [0, 7, 10], [0, 10, 11], [1, 5, 9], [5, 11, 4], [11, 10, 2], [10, 7, 6], [7, 1, 8], [3, 9, 4], [3, 4, 2], [3, 2, 6], [3, 6, 8], [3, 8, 9], [4, 9, 5], [2, 4, 11], [6, 2, 10], [8, 6, 7], [9, 8, 1]];
  return Float32Array.from(face.flatMap(([a, b, c]) => {
    const p = [corner[a!]!, corner[b!]!, corner[c!]!] as const, n = unit(cross(add(p[1], scale(p[0], -1)), add(p[2], scale(p[0], -1))));
    return p.flatMap((v) => [...v, ...n]);
  }));
}

const wires = [0, 1, 2].flatMap((axis) => [0, 1, 2, 3].flatMap((side) => [0, 1].flatMap((end) => {
  const p = [0, 0, 0];
  p[axis] = end;
  p[(axis + 1) % 3] = side & 1;
  p[(axis + 2) % 3] = side >> 1;
  return p;
})));
