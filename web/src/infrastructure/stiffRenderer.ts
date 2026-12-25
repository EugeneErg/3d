import type { View } from "../application/ports.ts";
import { type Optics, type Stuff, water as waterOptics } from "../domain/stiff.ts";
import type { Vector } from "../domain/vector.ts";
import { add, cross, dot, scale, unit } from "../domain/vector.ts";
import type { Program, Target } from "./gl.ts";
import { program, target } from "./gl.ts";
import * as shader from "./stiffShaders.ts";
import { ballSize, cornerSize, type Block, type Shapes, type Skin } from "./stiffEngine.ts";

const sun = unit([0.42, 1, 0.55]);
const sunRight = unit(cross([0, 0, 1], sun)), sunUp = cross(sun, sunRight);
const sunSpread = 1.6, shadowSize = 1536, reliefSize = 512, reliefEye = 5;
const looks: Record<Stuff["look"], number> = { rock: 0, clear: 1, metal: 2, sand: 3, wood: 4, rope: 5, rubber: 6, mirror: 7 };
/** Water has no number among the substances of a scene: it takes the last one. */
const waterLook = 15;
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
  /** Rays spread from one point instead of running side by side. */
  readonly point?: boolean;
}
/** From where a picture is taken; what lies behind the plane is left out. */
interface Seat {
  readonly position: Vector;
  readonly right: Vector;
  readonly up: Vector;
  readonly forward: Vector;
  readonly cut: readonly [number, number, number, number];
}
const uncut = [0, 0, 0, 1] as const;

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
  private readonly programs: Record<"solid" | "clearShadow" | "clearFront" | "clearBack" | "clear" | "crumb" | "sphere" | "sand" | "ground" | "pane" | "dropDepth" | "smooth" | "drops", Program>;
  private readonly cornerBuffer: WebGLBuffer;
  private readonly ballBuffer: WebGLBuffer;
  private readonly dropBuffer: WebGLBuffer;
  private readonly stoneBuffer: WebGLBuffer;
  private readonly shadow: DepthMap;
  /** Heights of the scene seen from above and from below: between them there is matter that hides the sky. */
  private readonly above: DepthMap;
  private readonly below: DepthMap;
  private picture: Picture | null = null;
  private front: Target | null = null;
  private back: Target | null = null;
  private rear: Target | null = null;
  /** The scene as the largest mirror throws it back. */
  private twin: Picture | null = null;
  /** A small lamp over the vessel instead of the sun. */
  lamp = false;
  /** Skins of water and ice are sent only when they change. */
  private readonly waterSkin: { readonly buffer: WebGLBuffer; number: number };
  private readonly duneSkin: { readonly buffer: WebGLBuffer; number: number };
  private readonly iceSkin: { readonly buffer: WebGLBuffer; number: number };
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
      ground: make(shader.screenVertex, shader.groundFragment), pane: make(shader.screenVertex, shader.paneFragment), dropDepth: make(shader.dropVertex, shader.dropDepthFragment),  smooth: make(shader.screenVertex, shader.smoothFragment),
      drops: make(shader.screenVertex, shader.dropsFragment),
    };
    [this.cornerBuffer, this.ballBuffer, this.dropBuffer, this.stoneBuffer] = Array.from({ length: 4 }, () => gl.createBuffer()!) as [WebGLBuffer, WebGLBuffer, WebGLBuffer, WebGLBuffer];
    gl.bindBuffer(gl.ARRAY_BUFFER, this.stoneBuffer);
    gl.bufferData(gl.ARRAY_BUFFER, stone(), gl.STATIC_DRAW);
    this.waterSkin = { buffer: gl.createBuffer()!, number: -1 };
    this.duneSkin = { buffer: gl.createBuffer()!, number: -1 };
    this.iceSkin = { buffer: gl.createBuffer()!, number: -1 };
    this.shadow = this.depthMap(shadowSize);
    this.above = this.depthMap(reliefSize);
    this.below = this.depthMap(reliefSize);
  }

  draw(scene: Place, shapes: Shapes, stuffs: readonly Stuff[], view: View): void {
    this.fit();
    const eye: Seat = { position: view.position, right: view.right, up: view.up, forward: view.forward, cut: uncut };
    const plane = largestMirror(shapes.corners, stuffs, view.position);
    let twin: Seat | null = null;
    if (plane) {
      const { normal, distance } = plane, turn = (v: Vector): Vector => add(v, scale(normal, -2 * dot(v, normal)));
      twin = { position: add(turn(eye.position), scale(normal, 2 * distance)), right: turn(eye.right), up: turn(eye.up), forward: turn(eye.forward), cut: [...normal, -distance - 0.002] };
      this.paint(scene, shapes, stuffs, view, twin, null);
      const { gl, width, height } = this;
      this.twin ??= this.makePicture(width, height);
      for (const [mask, buffer] of [[gl.COLOR_BUFFER_BIT, gl.NEAREST], [gl.DEPTH_BUFFER_BIT, gl.NEAREST]] as const) {
        gl.bindFramebuffer(gl.READ_FRAMEBUFFER, this.picture!.one);
        gl.bindFramebuffer(gl.DRAW_FRAMEBUFFER, this.twin.one);
        gl.blitFramebuffer(0, 0, width, height, 0, 0, width, height, mask, buffer);
      }
    }
    this.paint(scene, shapes, stuffs, view, eye, twin);
  }
  private paint(scene: Place, shapes: Shapes, stuffs: readonly Stuff[], view: View, eye: Seat, twin: Seat | null): void {
    const last = eye.cut === uncut;
    const { gl, programs, width, height } = this, spread = view.spread(width / height), { balls } = shapes;
    const lamp = this.lamp && !scene.space;
    const sunEye: Vector = lamp ? [scene.vessel[0] * 0.62, scene.vessel[1] + 0.32, scene.vessel[2] * 0.6] : add(scale(scene.vessel, 0.5), scale(sun, 5));
    const groups = split(balls, stuffs);
    gl.bindBuffer(gl.ARRAY_BUFFER, this.cornerBuffer);
    gl.bufferData(gl.ARRAY_BUFFER, shapes.corners, gl.STREAM_DRAW);
    gl.bindBuffer(gl.ARRAY_BUFFER, this.ballBuffer);
    gl.bufferData(gl.ARRAY_BUFFER, groups.data, gl.STREAM_DRAW);

    this.send(this.waterSkin, shapes.water);
    this.send(this.iceSkin, shapes.ice);
    this.send(this.duneSkin, shapes.dune);
    const [w, , d] = scene.vessel, middle: Vector = [w / 2, 0, d / 2], wide = Math.max(w, d) / 2 + 0.25;
    const fromSun: Lookout = lamp ? { position: sunEye, right: [1, 0, 0], up: [0, 0, 1], forward: [0, -1, 0], spread: 1.9, size: shadowSize, point: true } : { position: sunEye, right: sunRight, up: sunUp, forward: scale(sun, -1), spread: sunSpread, size: shadowSize };
    const fromAbove: Lookout = { position: add(middle, [0, reliefEye, 0]), right: [1, 0, 0], up: [0, 0, 1], forward: [0, -1, 0], spread: wide, size: reliefSize };
    const fromBelow: Lookout = { position: add(middle, [0, -reliefEye, 0]), right: [1, 0, 0], up: [0, 0, -1], forward: [0, 1, 0], spread: wide, size: reliefSize };
    const setup = (p: Program, from: Lookout | null) => {
      p.use();
      const v = from ?? eye;
      for (const [name, value] of [["eye", v.position], ["right", v.right], ["up", v.up], ["forward", v.forward], ["sun", sun], ["sunRight", fromSun.right], ["sunUp", fromSun.up], ["sunForward", fromSun.forward], ["sunEye", sunEye], ["vessel", scene.vessel]] as const)
        gl.uniform3f(p.at(name), ...value);
      gl.uniform2f(p.at("spread"), ...(from ? ([from.spread, from.spread] as const) : spread));
      gl.uniform1f(p.at("parallel"), Number(!!from && !from.point));
      gl.uniform1f(p.at("plain"), Number(!!from));
      gl.uniform1f(p.at("lamp"), Number(lamp));
      gl.uniform1f(p.at("panes"), Number(!scene.space));
      gl.uniform4f(p.at("cut"), ...(from ? uncut : eye.cut));
      gl.uniform1f(p.at("space"), Number(!!scene.space));
      gl.uniform1f(p.at("dark"), Number(!!scene.space));
      gl.uniform4f(p.at("plan"), middle[0], middle[2], wide, reliefEye);
      gl.uniform1f(p.at("sunSpread"), fromSun.spread);
      gl.uniform1f(p.at("pixels"), from ? from.size / 2 / from.spread : height / 2 / spread[1]);
      gl.uniform3fv(p.at("colors"), Float32Array.from({ length: 48 }, (_, i) => stuffs[Math.floor(i / 3)]?.color[i % 3] ?? 0.5));
      gl.uniform1iv(p.at("looks"), Int32Array.from({ length: 16 }, (_, i) => looks[stuffs[i]?.look ?? "rock"]));
      const grown = stuffs.find((s) => s.structure)?.structure;
      gl.uniform1f(p.at("crystalSize"), grown?.grain ?? 0.007);
      gl.uniform1fv(p.at("shares"), Array.from({ length: 4 }, (_, i) => grown?.minerals[i]?.share ?? 0));
      gl.uniform3fv(p.at("minerals"), Array.from({ length: 4 }, (_, i) => grown?.minerals[i]?.color ?? [0.5, 0.5, 0.5]).flat());
      gl.uniform3f(p.at("place"), 0, 0, 0);
      gl.uniform4f(p.at("turn"), 1, 0, 0, 0);
      if (from) return;
      gl.uniform1f(p.at("mirrors"), Number(!!twin));
      if (twin && this.twin) {
        for (const [name, value] of [["twinEye", twin.position], ["twinRight", twin.right], ["twinUp", twin.up], ["twinForward", twin.forward]] as const) gl.uniform3f(p.at(name), ...value);
        this.bind(p, "twin", 7, this.twin.color);
        this.bind(p, "twinDepth", 8, this.twin.depth);
      }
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
      if (clear && shapes.ice) for (const block of shapes.ice.blocks) this.skin(p, this.iceSkin.buffer, block);
      if (!clear && shapes.dune) for (const block of shapes.dune.blocks) this.skin(p, this.duneSkin.buffer, block);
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
    if (!scene.space && last) {  // the far walls of the vessel
      setup(programs.pane, null);
      gl.enable(gl.BLEND);
      gl.blendFunc(gl.ONE, gl.ONE_MINUS_SRC_ALPHA);
      gl.depthMask(false);
      gl.drawArrays(gl.TRIANGLES, 0, 3);
      gl.depthMask(true);
      gl.disable(gl.BLEND);
    }
    const settle = () => {
      gl.bindFramebuffer(gl.READ_FRAMEBUFFER, picture.many);
      gl.bindFramebuffer(gl.DRAW_FRAMEBUFFER, picture.one);
      gl.blitFramebuffer(0, 0, width, height, 0, 0, width, height, gl.COLOR_BUFFER_BIT, gl.NEAREST);
      gl.blitFramebuffer(0, 0, width, height, 0, 0, width, height, gl.DEPTH_BUFFER_BIT, gl.NEAREST);
    };
    settle();
    // Clear matter is seen through its near side: one ray bends there, crosses to the far side and bends again or is mirrored.
    const look = (p: Program, liquid: boolean) => {
      const each = <T>(f: (o: Optics) => T, none: T) => Array.from({ length: 16 }, (_, i) => (i === waterLook ? f(waterOptics) : stuffs[i]?.optics ? f(stuffs[i]!.optics!) : none));
      gl.uniform3fv(p.at("absorb"), each((o) => o.absorption, [0, 0, 0] as Vector).flat());
      gl.uniform1fv(p.at("refraction"), each((o) => o.index, 1));
      gl.uniform1fv(p.at("haze"), each((o) => o.haze, 0));
      gl.uniform3f(p.at("glow"), ...waterOptics.glow);
      gl.uniform1f(p.at("liquid"), Number(liquid));
      this.bind(p, "picture", 1, picture.color);
      this.bind(p, "depthMap", 2, picture.depth);
      this.bind(p, "back", 3, this.rear!.textures[0]!);
      this.bind(p, "wet", 4, this.front!.textures[0]!);
    };
    const wet = shapes.water && shapes.water.corners.length ? { first: 0, count: shapes.water.corners.length / 6, at: [0, 0, 0], turn: [1, 0, 0, 0], stuff: waterLook } as const satisfies Block : null;
    const surface = (p: Program, liquid: boolean) => {
      setup(p, null);
      gl.uniform1i(p.at("clear"), 1);
      gl.uniform1iv(p.at("looks"), Int32Array.from({ length: 16 }, () => 1));
      if (liquid) look(p, true);
      this.skin(p, this.waterSkin.buffer, wet!);
    };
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
      facets(programs.clear, null, true, () => look(programs.clear, false));
      this.unbind();
      settle();
    }

    if (wet) {
      gl.bindFramebuffer(gl.FRAMEBUFFER, this.rear!.framebuffer);
      gl.clearBufferfv(gl.COLOR, 0, [0, 1, 0, 0]);
      gl.clearBufferfv(gl.DEPTH, 0, [0]);
      gl.depthFunc(gl.GREATER);
      surface(programs.clearBack, false);
      gl.depthFunc(gl.LEQUAL);
      gl.bindFramebuffer(gl.FRAMEBUFFER, picture.many);
      surface(programs.clear, true);
      this.unbind();
      settle();
    }

    if (last) this.drops(shapes, setup);
  }

  private send(skin: { readonly buffer: WebGLBuffer; number: number }, shape: Skin | undefined): void {
    if (!shape || shape.number === skin.number) return;
    skin.number = shape.number;
    this.gl.bindBuffer(this.gl.ARRAY_BUFFER, skin.buffer);
    this.gl.bufferData(this.gl.ARRAY_BUFFER, shape.corners, this.gl.STREAM_DRAW);
  }
  /** A smooth surface: part of a buffer of positions and normals, moved and turned as a whole. */
  private skin(p: Program, buffer: WebGLBuffer, { first, count, at, turn, stuff }: Block): void {
    const { gl } = this;
    gl.uniform3f(p.at("place"), ...at);
    gl.uniform4f(p.at("turn"), ...turn);
    gl.bindBuffer(gl.ARRAY_BUFFER, buffer);
    this.attributes([[0, 3], [1, 3]], 6, 0, 0);
    this.attributes([[2, 3]], 6, 0, 0);
    gl.vertexAttrib1f(3, stuff);
    gl.vertexAttrib1f(4, 273);
    gl.drawArrays(gl.TRIANGLES, first, count);
    this.release(3);
  }

  /** Lone drops as balls of their true volume, and the finished picture to the screen. */
  private drops(shapes: Shapes, setup: (p: Program, from: Lookout | null) => void): void {
    const { gl, programs, width, height } = this, front = this.front!, picture = this.picture!, loose = shapes.water?.loose;
    gl.bindFramebuffer(gl.FRAMEBUFFER, front.framebuffer);
    gl.viewport(0, 0, width, height);
    gl.clearBufferfv(gl.COLOR, 0, [99, 0, 0, 0]);
    if (loose?.length) {
      gl.clearBufferfv(gl.DEPTH, 0, [1]);
      gl.bindBuffer(gl.ARRAY_BUFFER, this.dropBuffer);
      gl.bufferData(gl.ARRAY_BUFFER, loose, gl.STREAM_DRAW);
      this.attributes([[0, 4]], 4, 0, 0);
      setup(programs.dropDepth, null);
      this.bind(programs.dropDepth, "depthMap", 1, picture.depth);
      gl.drawArrays(gl.POINTS, 0, loose.length / 4);
      this.release(1);
    }
    gl.disable(gl.DEPTH_TEST);
    gl.bindFramebuffer(gl.FRAMEBUFFER, null);
    gl.viewport(0, 0, width, height);
    setup(programs.drops, null);
    this.bind(programs.drops, "picture", 1, picture.color);
    this.bind(programs.drops, "drops", 2, front.textures[0]!);
    this.bind(programs.drops, "depthMap", 4, picture.depth);
    gl.drawArrays(gl.TRIANGLES, 0, 3);
    this.unbind();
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
    for (let i = 0; i < 9; i++) { gl.activeTexture(gl.TEXTURE0 + i); gl.bindTexture(gl.TEXTURE_2D, null); }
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
    this.twin?.dispose();
    this.twin = null;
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

/** The plane of the largest silvered face the viewer can look into. */
function largestMirror(corners: Float32Array, stuffs: readonly Stuff[], eye: Vector): { normal: Vector; distance: number } | null {
  if (!stuffs.some((s) => s.look === "mirror")) return null;
  const faces = new Map<string, { area: number; normal: Vector; distance: number }>();
  for (let i = 0; i < corners.length; i += cornerSize * 3) {
    if (stuffs[Math.floor(corners[i + 9]!)]?.look !== "mirror") continue;
    const p = (k: number, o: number): Vector => [corners[i + k * cornerSize + o]!, corners[i + k * cornerSize + o + 1]!, corners[i + k * cornerSize + o + 2]!];
    const [r0, r1, r2] = [p(0, 6), p(1, 6), p(2, 6)];
    if (r0[2] <= 0 || Math.abs(r0[2] - r1[2]) + Math.abs(r0[2] - r2[2]) > 1e-4) continue;  // only the front of the sheet
    const [a, b, c] = [p(0, 0), p(1, 0), p(2, 0)], normal = p(0, 3), distance = dot(a, normal), side = cross(add(b, scale(a, -1)), add(c, scale(a, -1)));
    if (dot(eye, normal) - distance < 0.01) continue;
    const key = [...normal.map((v) => Math.round(v * 40)), Math.round(distance * 100)].join(), found = faces.get(key), area = Math.hypot(...side);
    if (found) found.area += area; else faces.set(key, { area, normal, distance });
  }
  let best: { area: number; normal: Vector; distance: number } | null = null;
  for (const f of faces.values()) if (!best || f.area > best.area) best = f;
  return best;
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
