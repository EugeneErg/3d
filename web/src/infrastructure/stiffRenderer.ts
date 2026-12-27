import type { View } from "../application/ports.ts";
import { type Optics, type Stuff, water as waterOptics } from "../domain/stiff.ts";
import type { Vector } from "../domain/vector.ts";
import { add, cross, scale, unit } from "../domain/vector.ts";
import type { Program, Target } from "./gl.ts";
import { program, target } from "./gl.ts";
import { regions, type Region, silvered, uncut } from "./mirrors.ts";
import * as shader from "./stiffShaders.ts";
import { ballSize, cornerSize, solidSize, type Block, type Film, type Shapes, type Skin } from "./stiffEngine.ts";

const sun = unit([0.42, 1, 0.55]);
const sunRight = unit(cross([0, 0, 1], sun)), sunUp = cross(sun, sunRight);
const sunSpread = 1.6, shadowSize = 1536, reliefSize = 512, floorSkySize = 384, reliefEye = 5;
const looks: Record<Stuff["look"], number> = { rock: 0, clear: 1, metal: 2, sand: 3, wood: 4, rope: 5, rubber: 6, mirror: 7, wax: 8, coal: 9 };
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
  private readonly programs: Record<"solid" | "clearShadow" | "clearFront" | "clearBack" | "clear" | "crumb" | "sphere" | "sand" | "ground" | "pane" | "dropDepth" | "smooth" | "drops" | "mark" | "tone" | "gas" | "film" | "floorSky" | "windowGround" | "windowPane" | "floor" | "solidDepth" | "crumbDepth", Program>;
  private readonly cornerBuffer: WebGLBuffer;
  private readonly silverBuffer: WebGLBuffer;
  private readonly roundBuffer: WebGLBuffer;
  private readonly ballBuffer: WebGLBuffer;
  private readonly dropBuffer: WebGLBuffer;
  private readonly stoneBuffer: WebGLBuffer;
  /** Bodies as planes, for the rays of mirrors. */
  private readonly solids: WebGLTexture;
  private readonly warmths: WebGLTexture;
  private readonly warmBoxes: WebGLTexture;
  private readonly shadow: DepthMap;
  /** Heights of the scene seen from above and from below: between them there is matter that hides the sky. */
  private readonly floorSky: Target;
  private readonly gas: WebGLTexture;
  private gasNumber = 0;
  private readonly film: WebGLTexture;
  private filmNumber = 0;
  private readonly above: DepthMap;
  private readonly below: DepthMap;
  private picture: Picture | null = null;
  private front: Target | null = null;
  private back: Target | null = null;
  private rear: Target | null = null;
  /** A small lamp over the vessel instead of the sun. */
  lamp = false;
  /** Skins of water and ice are sent only when they change. */
  private readonly waterSkin: { readonly buffer: WebGLBuffer; number: number };
  private readonly duneSkin: { readonly buffer: WebGLBuffer; number: number };
  private readonly iceNames: WebGLBuffer;
  private readonly poses: WebGLTexture;
  private iceCorners = 0;
  private named = "";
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
      gas: make(shader.screenVertex, shader.gasFragment), film: make(shader.screenVertex, shader.filmFragment), floorSky: make(shader.screenVertex, shader.floorSkyFragment), ground: make(shader.screenVertex, shader.farGroundFragment), pane: make(shader.screenVertex, shader.farPaneFragment), dropDepth: make(shader.dropVertex, shader.dropDepthFragment),  smooth: make(shader.screenVertex, shader.smoothFragment),
      drops: make(shader.screenVertex, shader.dropsFragment), mark: make(shader.solidVertex, shader.markFragment), tone: make(shader.screenVertex, shader.toneFragment),
      windowGround: make(shader.windowVertex, shader.windowGroundFragment), windowPane: make(shader.windowVertex, shader.windowPaneFragment), floor: make(shader.floorVertex, shader.floorFragment),
      solidDepth: make(shader.solidVertex, shader.depthFragment), crumbDepth: make(shader.crumbVertex, shader.depthFragment),
    };
    [this.cornerBuffer, this.ballBuffer, this.dropBuffer, this.stoneBuffer, this.silverBuffer, this.roundBuffer] = Array.from({ length: 6 }, () => gl.createBuffer()!) as [WebGLBuffer, WebGLBuffer, WebGLBuffer, WebGLBuffer, WebGLBuffer, WebGLBuffer];
    gl.bindBuffer(gl.ARRAY_BUFFER, this.stoneBuffer);
    gl.bufferData(gl.ARRAY_BUFFER, stone(), gl.STATIC_DRAW);
    gl.bindBuffer(gl.ARRAY_BUFFER, this.roundBuffer);
    gl.bufferData(gl.ARRAY_BUFFER, round, gl.STATIC_DRAW);
    this.waterSkin = { buffer: gl.createBuffer()!, number: -1 };
    this.duneSkin = { buffer: gl.createBuffer()!, number: -1 };
    this.iceSkin = { buffer: gl.createBuffer()!, number: -1 };
    this.iceNames = gl.createBuffer()!;
    this.poses = gl.createTexture()!;
    this.solids = gl.createTexture()!;
    this.warmths = gl.createTexture()!;
    this.warmBoxes = gl.createTexture()!;
    this.gas = gl.createTexture()!;
    this.film = gl.createTexture()!;
    this.shadow = this.depthMap(shadowSize);
    this.above = this.depthMap(reliefSize);
    this.below = this.depthMap(reliefSize);
    this.floorSky = target(gl, floorSkySize, floorSkySize, [[gl.R8, gl.RED, gl.UNSIGNED_BYTE]], false);
    gl.bindTexture(gl.TEXTURE_2D, this.floorSky.textures[0]!);
    for (const k of [gl.TEXTURE_MIN_FILTER, gl.TEXTURE_MAG_FILTER]) gl.texParameteri(gl.TEXTURE_2D, k, gl.LINEAR);
  }

  draw(scene: Place, shapes: Shapes, stuffs: readonly Stuff[], view: View): void {
    this.fit();
    this.paint(scene, shapes, stuffs, view);
  }
  private paint(scene: Place, shapes: Shapes, stuffs: readonly Stuff[], view: View): void {
    const { gl, programs, width, height } = this, spread = view.spread(width / height), { balls } = shapes;
    const lamp = this.lamp && !scene.space;
    const sunEye: Vector = lamp ? [scene.vessel[0] * 0.62, scene.vessel[1] + 0.32, scene.vessel[2] * 0.6] : add(scale(scene.vessel, 0.5), scale(sun, 5));
    const groups = split(balls, stuffs);
    gl.bindBuffer(gl.ARRAY_BUFFER, this.cornerBuffer);
    const { plain, silver, mirrors } = silvered(joined(shapes.corners, clearCrumbs(balls, stuffs)), stuffs);
    gl.bufferData(gl.ARRAY_BUFFER, plain, gl.STREAM_DRAW);
    gl.bindBuffer(gl.ARRAY_BUFFER, this.silverBuffer);
    gl.bufferData(gl.ARRAY_BUFFER, silver, gl.STREAM_DRAW);
    const windows = regions(view, spread, silver, mirrors, width * height);
    let region = windows[0]!;  // where we are looking from now
    gl.bindBuffer(gl.ARRAY_BUFFER, this.ballBuffer);
    gl.bufferData(gl.ARRAY_BUFFER, groups.data, gl.STREAM_DRAW);

    if (shapes.warmth) this.unevenWarmth(shapes.warmth);
    const bodies = largest(shapes.solids), solidRows = (bodies?.length ?? 0) / solidSize;
    if (solidRows) {
      gl.activeTexture(gl.TEXTURE7);
      gl.bindTexture(gl.TEXTURE_2D, this.solids);
      gl.texImage2D(gl.TEXTURE_2D, 0, gl.RGBA32F, solidSize / 4, solidRows, 0, gl.RGBA, gl.FLOAT, bodies!);
      for (const k of [gl.TEXTURE_MIN_FILTER, gl.TEXTURE_MAG_FILTER]) gl.texParameteri(gl.TEXTURE_2D, k, gl.NEAREST);
    }
    this.send(this.waterSkin, shapes.water);
    this.sendLumps(shapes.ice);
    this.send(this.duneSkin, shapes.dune);
    const [w, , d] = scene.vessel, middle: Vector = [w / 2, 0, d / 2], wide = Math.max(w, d) / 2 + 0.25;
    const fromSun: Lookout = lamp ? { position: sunEye, right: [1, 0, 0], up: [0, 0, 1], forward: [0, -1, 0], spread: 1.9, size: shadowSize, point: true } : { position: sunEye, right: sunRight, up: sunUp, forward: scale(sun, -1), spread: sunSpread, size: shadowSize };
    const fromAbove: Lookout = { position: add(middle, [0, reliefEye, 0]), right: [1, 0, 0], up: [0, 0, 1], forward: [0, -1, 0], spread: wide, size: reliefSize };
    const fromBelow: Lookout = { position: add(middle, [0, -reliefEye, 0]), right: [1, 0, 0], up: [0, 0, -1], forward: [0, 1, 0], spread: wide, size: reliefSize };
    // Most of what a program must know is the same in every window: it is told once.
    const bounces = () => [3, 1][region.depth] ?? 0;  // deep in a mirror a round one is seen small
    const told = new Set<Program>(), forget = () => { this.unbind(); told.clear(); };
    const setup = (p: Program, from: Lookout | null) => {
      p.use();
      gl.vertexAttrib1f(5, -1);
      const v = from ?? region.seat;
      if (!from && told.has(p)) {
        for (const [name, value] of [["eye", v.position], ["right", v.right], ["up", v.up], ["forward", v.forward]] as const) gl.uniform3f(p.at(name), ...value);
        gl.uniform4f(p.at("cut"), ...region.cut);
        gl.uniform1i(p.at("bounces"), bounces());
        gl.uniform3f(p.at("place"), 0, 0, 0);
        gl.uniform4f(p.at("turn"), 1, 0, 0, 0);
        return;
      }
      if (from) told.delete(p); else told.add(p);
      gl.uniform4f(p.at("cut"), ...(from ? uncut : region.cut));
      gl.uniform1i(p.at("bounces"), bounces());
      gl.uniform1i(p.at("traced"), 1);
      for (const [name, value] of [["eye", v.position], ["right", v.right], ["up", v.up], ["forward", v.forward], ["sun", sun], ["sunRight", fromSun.right], ["sunUp", fromSun.up], ["sunForward", fromSun.forward], ["sunEye", sunEye], ["vessel", scene.vessel]] as const)
        gl.uniform3f(p.at(name), ...value);
      gl.uniform2f(p.at("spread"), ...(from ? ([from.spread, from.spread] as const) : spread));
      gl.uniform1f(p.at("parallel"), Number(!!from && !from.point));
      gl.uniform1f(p.at("plain"), Number(!!from));
      gl.uniform1f(p.at("lamp"), Number(lamp));
      const [fx, fy, fz, watts] = shapes.fire ?? [0, 0, 0, 0];
      gl.uniform4f(p.at("flame"), fx, fy, fz, watts * (lamp ? 1.2e-5 : 6e-7));
      gl.uniform1f(p.at("panes"), Number(!scene.space));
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
      gl.uniform1i(p.at("poses"), 9);
      if (from) return;
      gl.uniform1i(p.at("warmths"), 11);
      gl.uniform1i(p.at("warmBoxes"), 12);
      gl.uniform1i(p.at("solidCount"), solidRows);
      this.bind(p, "solids", 7, this.solids);
      this.bind(p, "shadow", 0, this.shadow.texture);
      this.bind(p, "above", 5, this.above.texture);
      this.bind(p, "below", 6, this.below.texture);
      if (p !== programs.floorSky) this.bind(p, "floorSky", 8, this.floorSky.textures[0]!);
    };
    const anyClear = stuffs.some((s) => s.look === "clear");
    const facets = (p: Program, from: Lookout | null, clear: boolean, more?: () => void) => {
      setup(p, from);
      gl.uniform1i(p.at("clear"), Number(clear));
      more?.();
      gl.bindBuffer(gl.ARRAY_BUFFER, this.cornerBuffer);
      this.attributes([[0, 3], [1, 3], [2, 3], [3, 1], [4, 1]], cornerSize, 0, 0);
      gl.drawArrays(gl.TRIANGLES, 0, plain.length / cornerSize);
      if (!clear && mirrors.length) {
        gl.bindBuffer(gl.ARRAY_BUFFER, this.silverBuffer);
        this.attributes([[0, 3], [1, 3], [2, 3], [3, 1], [4, 1]], cornerSize, 0, 0);
        if (from) gl.drawArrays(gl.TRIANGLES, 0, silver.length / cornerSize);
        else {
          // a face that opens a window will be painted there, the rest is followed by rays
          const open = new Set(region.inner.map((i) => windows[i]!.mirror)), rest = region.small.filter((i) => !open.has(i)).sort((a, b) => a - b);
          const each = (list: readonly number[], traced: number) => {
            gl.uniform1i(p.at("traced"), traced);
            for (let i = 0, j = 0; i < list.length; i = j) {
              for (j = i + 1; j < list.length && list[j] === list[j - 1]! + 1;) j++;
              const { first } = mirrors[list[i]!]!, { first: last, count } = mirrors[list[j - 1]!]!;
              gl.drawArrays(gl.TRIANGLES, first, last + count - first);
            }
          };
          each([...open].sort((a, b) => a - b), 0);
          each(rest, region.depth < 2 ? 1 : 0);
          gl.uniform1i(p.at("traced"), 1);
        }
      }
      this.release(5);
      if (clear && shapes.ice?.blocks.length) this.lumps(p);
      if (!clear && shapes.dune) for (const block of shapes.dune.blocks) this.skin(p, this.duneSkin.buffer, block);
    };
    const matter = (from: Lookout | null) => {
      facets(from ? programs.solidDepth : programs.solid, from, false);
      if (from === fromSun && anyClear) facets(programs.clearShadow, from, true);
      if (groups.crumbs[1]) {
        setup(from ? programs.crumbDepth : programs.crumb, from);
        gl.bindBuffer(gl.ARRAY_BUFFER, this.stoneBuffer);
        this.attributes([[0, 3], [1, 3]], 6, 0, 0);
        this.ballAttributes(groups.crumbs[0]);
        gl.drawArraysInstanced(gl.TRIANGLES, 0, 60, groups.crumbs[1]);
        this.release(6);
      }
      if (groups.big[1]) {
        setup(programs.sphere, from);
        gl.bindBuffer(gl.ARRAY_BUFFER, this.roundBuffer);
        this.attributes([[0, 3]], 3, 0, 0);
        this.ballAttributes(groups.big[0]);
        gl.drawArraysInstanced(gl.TRIANGLES, 0, round.length / 3, groups.big[1]);
        this.release(6);
      }
      if (groups.sand[1]) {
        setup(programs.sand, from);
        gl.uniform1f(programs.sand.at("share"), from ? 0.6 : 0.3);
        this.ballAttributes(groups.sand[0]);
        gl.drawArraysInstanced(gl.POINTS, 0, from ? 3 : finePerGrain, groups.sand[1]);
        this.release(6);
      }
    };

    gl.disable(gl.BLEND);
    gl.enable(gl.DEPTH_TEST);
    gl.depthFunc(gl.LEQUAL);
    forget();
    for (const [map, from] of [[this.shadow, fromSun], [this.above, fromAbove], [this.below, fromBelow]] as const) {
      if (scene.space && from !== fromSun) continue;  // there is no sky to hide
      gl.bindFramebuffer(gl.FRAMEBUFFER, map.framebuffer);
      gl.viewport(0, 0, from.size, from.size);
      gl.clear(gl.DEPTH_BUFFER_BIT);
      matter(from);
    }
    gl.disable(gl.DEPTH_TEST);
    gl.bindFramebuffer(gl.FRAMEBUFFER, this.floorSky.framebuffer);
    gl.viewport(0, 0, floorSkySize, floorSkySize);
    setup(programs.floorSky, null);
    gl.drawArrays(gl.TRIANGLES, 0, 3);
    gl.enable(gl.DEPTH_TEST);

    const wet = shapes.water && shapes.water.corners.length ? { first: 0, count: shapes.water.corners.length / 6, at: [0, 0, 0], turn: [1, 0, 0, 0], stuff: waterLook } as const satisfies Block : null;
    const picture = this.picture!, mirrored = windows.length > 1;
    const enter = (r: Region) => {
      region = r;
      if (!mirrored) return;
      const [x0, y0, x1, y1] = r.window, left = Math.max(0, Math.floor((x0 + 1) / 2 * width) - 2), low = Math.max(0, Math.floor((y0 + 1) / 2 * height) - 2);
      gl.scissor(left, low, Math.min(width, Math.ceil((x1 + 1) / 2 * width) + 2) - left, Math.min(height, Math.ceil((y1 + 1) / 2 * height) + 2) - low);
    };
    const blend = (on: boolean) => { if (on) { gl.enable(gl.BLEND); gl.blendFunc(gl.ONE, gl.ONE_MINUS_SRC_ALPHA); } else gl.disable(gl.BLEND); };
    // A picture painted on a mirror itself, at the greatest depth.
    const onGlass = (p: Program, first: number, count: number) => {
      setup(p, null);
      gl.bindBuffer(gl.ARRAY_BUFFER, this.silverBuffer);
      this.attributes([[0, 3]], cornerSize, 0, 0);
      gl.depthRange(1, 1);
      gl.drawArrays(gl.TRIANGLES, first, count);
      gl.depthRange(0, 1);
      this.release(1);
    };
    const only = (r: Region) => { gl.stencilFunc(gl.EQUAL, windows.indexOf(r), 0x7f); gl.stencilOp(gl.KEEP, gl.KEEP, gl.KEEP); };
    const faces = (list: readonly number[]) => {
      setup(programs.mark, null);
      gl.uniform1i(programs.mark.at("clear"), 0);
      gl.bindBuffer(gl.ARRAY_BUFFER, this.silverBuffer);
      this.attributes([[0, 3], [1, 3], [2, 3], [3, 1], [4, 1]], cornerSize, 0, 0);
      for (const i of list) { const m = mirrors[windows[i]!.mirror]!; gl.drawArrays(gl.TRIANGLES, m.first, m.count); }
      this.release(5);
    };
    gl.bindFramebuffer(gl.FRAMEBUFFER, picture.many);
    gl.viewport(0, 0, width, height);
    gl.clear(gl.DEPTH_BUFFER_BIT | gl.COLOR_BUFFER_BIT | gl.STENCIL_BUFFER_BIT);
    if (mirrored) { gl.enable(gl.STENCIL_TEST); gl.enable(gl.SCISSOR_TEST); }
    for (const r of windows) {
      enter(r);
      only(r);
      if (r.depth) {  // the picture begins anew in this window
        const { first, count } = mirrors[r.mirror]!;
        gl.colorMask(false, false, false, false);
        gl.depthFunc(gl.ALWAYS);
        onGlass(programs.windowGround, first, count);
        gl.colorMask(true, true, true, true);
        gl.depthFunc(gl.LEQUAL);
      }
      matter(null);
      // Sky, floor and the far walls of the vessel come last, so nothing is computed under what hides them.
      const behind = (screen: Program, glass: Program) => {
        gl.depthMask(false);
        if (r.depth) { const { first, count } = mirrors[r.mirror]!; onGlass(glass, first, count); }
        else { gl.depthRange(1, 1); setup(screen, null); gl.drawArrays(gl.TRIANGLES, 0, 3); gl.depthRange(0, 1); }
        gl.depthMask(true);
      };
      behind(programs.ground, programs.windowGround);
      if (!scene.space) {
        blend(true);
        behind(programs.pane, programs.windowPane);
        blend(false);
        gl.colorMask(false, false, false, false);
        setup(programs.floor, null);
        gl.drawArrays(gl.TRIANGLES, 0, 3);
        gl.colorMask(true, true, true, true);
      }
      // Pixels where a mirror is seen pass to its window: first they are marked, while depth still tells what is in front.
      gl.colorMask(false, false, false, false);
      gl.depthMask(false);
      gl.enable(gl.POLYGON_OFFSET_FILL);
      gl.polygonOffset(-1, -2);
      for (const i of r.inner) {
        gl.depthFunc(gl.LEQUAL);
        gl.stencilFunc(gl.EQUAL, 0x80 | windows.indexOf(r), 0x7f);
        gl.stencilOp(gl.KEEP, gl.KEEP, gl.REPLACE);
        gl.stencilMask(0x80);
        faces([i]);
        gl.depthFunc(gl.ALWAYS);
        gl.stencilFunc(gl.NOTEQUAL, i, 0x80);
        gl.stencilMask(0xff);
        faces([i]);
      }
      gl.disable(gl.POLYGON_OFFSET_FILL);
      gl.colorMask(true, true, true, true);
      gl.depthMask(true);
      gl.depthFunc(gl.LEQUAL);
    }
    const settle = () => {
      gl.bindFramebuffer(gl.READ_FRAMEBUFFER, picture.many);
      gl.bindFramebuffer(gl.DRAW_FRAMEBUFFER, picture.one);
      gl.blitFramebuffer(0, 0, width, height, 0, 0, width, height, gl.COLOR_BUFFER_BIT, gl.NEAREST);
      gl.blitFramebuffer(0, 0, width, height, 0, 0, width, height, gl.DEPTH_BUFFER_BIT, gl.NEAREST);
    };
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
    const surface = (p: Program, liquid: boolean) => {
      setup(p, null);
      gl.uniform1i(p.at("clear"), 1);
      gl.uniform1iv(p.at("looks"), Int32Array.from({ length: 16 }, () => 1));
      if (liquid) look(p, true);
      this.skin(p, this.waterSkin.buffer, wet!);
    };
    const transparent = () => {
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
        forget();
        gl.enable(gl.DEPTH_TEST);
        gl.bindFramebuffer(gl.FRAMEBUFFER, picture.many);
        facets(programs.clear, null, true, () => look(programs.clear, false));
        forget();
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
        forget();
        settle();
      }
    };
    if (mirrored) {
      if (anyClear || wet) for (const r of [...windows].reverse()) if (r.depth === 1 || r.depth === 2) { enter(r); only(r); transparent(); }
      gl.bindFramebuffer(gl.FRAMEBUFFER, picture.many);
      // What a window shows is dimmed by every mirror on the way.
      gl.disable(gl.DEPTH_TEST);
      gl.enable(gl.BLEND);
      gl.blendFunc(gl.DST_COLOR, gl.ZERO);
      programs.tone.use();
      for (const r of windows.slice(1)) {
        enter(r);
        only(r);
        gl.uniform3f(programs.tone.at("tone"), 0.93 ** r.depth, 0.955 ** r.depth, 0.94 ** r.depth);
        gl.drawArrays(gl.TRIANGLES, 0, 3);
      }
      gl.disable(gl.BLEND);
      gl.enable(gl.DEPTH_TEST);
      // From here on mirrors are plain surfaces again, at their own distance.
      enter(windows[0]!);
      gl.disable(gl.SCISSOR_TEST);
      gl.colorMask(false, false, false, false);
      gl.stencilFunc(gl.NOTEQUAL, 0, 0x7f);
      gl.stencilOp(gl.KEEP, gl.KEEP, gl.KEEP);
      gl.depthFunc(gl.ALWAYS);
      gl.depthRange(1, 1);
      gl.drawArrays(gl.TRIANGLES, 0, 3);
      gl.depthRange(0, 1);
      gl.depthFunc(gl.LEQUAL);
      faces(windows[0]!.inner);
      gl.colorMask(true, true, true, true);
      gl.disable(gl.STENCIL_TEST);
    }
    transparent();
    this.drops(shapes, setup);
    const film = shapes.film?.() ?? null;
    if (film) this.glassFilm(film, scene.vessel, picture.depth, setup, forget, false);
    const gas = shapes.air?.(lamp ? sunEye : sun, lamp);
    if (gas) {
      forget();
      setup(programs.gas, null);
      this.bind(programs.gas, "depthMap", 2, picture.depth);
      gl.activeTexture(gl.TEXTURE10);
      gl.bindTexture(gl.TEXTURE_3D, this.gas);
      if (gas.number !== this.gasNumber) {
        this.gasNumber = gas.number;
        gl.texImage3D(gl.TEXTURE_3D, 0, gl.RGBA8, ...gas.size, 0, gl.RGBA, gl.UNSIGNED_BYTE, gas.cells);
        for (const k of [gl.TEXTURE_MIN_FILTER, gl.TEXTURE_MAG_FILTER]) gl.texParameteri(gl.TEXTURE_3D, k, gl.LINEAR);
        for (const k of [gl.TEXTURE_WRAP_S, gl.TEXTURE_WRAP_T, gl.TEXTURE_WRAP_R]) gl.texParameteri(gl.TEXTURE_3D, k, gl.CLAMP_TO_EDGE);
      }
      gl.uniform1i(programs.gas.at("gas"), 10);
      gl.uniform3f(programs.gas.at("block"), gas.size[0] * gas.cell, gas.size[1] * gas.cell, gas.size[2] * gas.cell);
      gl.bindFramebuffer(gl.FRAMEBUFFER, null);
      gl.disable(gl.DEPTH_TEST);
      gl.depthMask(false);
      blend(true);
      gl.drawArrays(gl.TRIANGLES, 0, 3);
      blend(false);
      gl.depthMask(true);
      gl.enable(gl.DEPTH_TEST);
      gl.activeTexture(gl.TEXTURE10);
      gl.bindTexture(gl.TEXTURE_3D, null);
      forget();
    }
    if (film) this.glassFilm(film, scene.vessel, picture.depth, setup, forget, true);
  }

  /** Droplets on the far walls are drawn before the air in the vessel, those on the near walls after it. */
  private glassFilm(film: Film, vessel: Vector, depth: WebGLTexture, setup: (p: Program, from: Lookout | null) => void, forget: () => void, near: boolean): void {
    const { gl } = this, p = this.programs.film, across = film.wide.reduce((a, b) => a + b);
    forget();
    setup(p, null);
    this.bind(p, "depthMap", 2, depth);
    this.bind(p, "film", 9, this.film);
    if (film.number !== this.filmNumber) {
      this.filmNumber = film.number;
      gl.pixelStorei(gl.UNPACK_ALIGNMENT, 1);
      gl.texImage2D(gl.TEXTURE_2D, 0, gl.RG8, across, film.high, 0, gl.RG, gl.UNSIGNED_BYTE, film.patches);
      gl.pixelStorei(gl.UNPACK_ALIGNMENT, 4);
      for (const k of [gl.TEXTURE_MIN_FILTER, gl.TEXTURE_MAG_FILTER]) gl.texParameteri(gl.TEXTURE_2D, k, gl.LINEAR);
      for (const k of [gl.TEXTURE_WRAP_S, gl.TEXTURE_WRAP_T]) gl.texParameteri(gl.TEXTURE_2D, k, gl.CLAMP_TO_EDGE);
    }
    gl.uniform3f(p.at("vessel"), ...vessel);
    gl.uniform4f(p.at("wide"), ...film.wide);
    gl.uniform2f(p.at("patch_"), film.side, film.high);
    gl.uniform1f(p.at("near_"), Number(near));
    gl.bindFramebuffer(gl.FRAMEBUFFER, null);
    gl.disable(gl.DEPTH_TEST);
    gl.depthMask(false);
    gl.enable(gl.BLEND);
    gl.blendFunc(gl.ONE, gl.ONE_MINUS_SRC_ALPHA);
    gl.drawArrays(gl.TRIANGLES, 0, 3);
    gl.disable(gl.BLEND);
    gl.depthMask(true);
    gl.enable(gl.DEPTH_TEST);
    forget();
  }

  private send(skin: { readonly buffer: WebGLBuffer; number: number }, shape: Skin | undefined): void {
    if (!shape || shape.number === skin.number) return;
    skin.number = shape.number;
    this.gl.bindBuffer(this.gl.ARRAY_BUFFER, skin.buffer);
    this.gl.bufferData(this.gl.ARRAY_BUFFER, shape.corners, this.gl.STREAM_DRAW);
  }
  /** Where every lump of ice is, and which lump each corner belongs to: then one call draws them all. */
  private sendLumps(ice: Shapes["ice"]): void {
    this.send(this.iceSkin, ice);
    if (!ice?.blocks.length) return;
    const { gl } = this, seats = new Float32Array(ice.blocks.length * 8);
    ice.blocks.forEach(({ at, turn, stuff }, i) => seats.set([...at, stuff, ...turn], i * 8));
    gl.activeTexture(gl.TEXTURE9);
    gl.bindTexture(gl.TEXTURE_2D, this.poses);
    gl.texImage2D(gl.TEXTURE_2D, 0, gl.RGBA32F, 2, ice.blocks.length, 0, gl.RGBA, gl.FLOAT, seats);
    for (const k of [gl.TEXTURE_MIN_FILTER, gl.TEXTURE_MAG_FILTER]) gl.texParameteri(gl.TEXTURE_2D, k, gl.NEAREST);
    const key = `${ice.number}/${ice.blocks.length}`;
    if (key === this.named) return;
    this.named = key;
    this.iceCorners = ice.corners.length / 6;
    const names = new Float32Array(this.iceCorners).fill(-2);
    ice.blocks.forEach(({ first, count }, i) => names.fill(i, first, first + count));
    gl.bindBuffer(gl.ARRAY_BUFFER, this.iceNames);
    gl.bufferData(gl.ARRAY_BUFFER, names, gl.STREAM_DRAW);
  }
  private lumps(p: Program): void {
    const { gl } = this;
    gl.activeTexture(gl.TEXTURE9);
    gl.bindTexture(gl.TEXTURE_2D, this.poses);
    gl.uniform1i(p.at("poses"), 9);
    gl.bindBuffer(gl.ARRAY_BUFFER, this.iceSkin.buffer);
    this.attributes([[0, 3], [1, 3]], 6, 0, 0);
    this.attributes([[2, 3]], 6, 0, 0);
    gl.bindBuffer(gl.ARRAY_BUFFER, this.iceNames);
    this.attributes([[5, 1]], 1, 0, 0);
    gl.vertexAttrib1f(4, 273);
    gl.drawArrays(gl.TRIANGLES, 0, this.iceCorners);
    this.release(3);
    gl.disableVertexAttribArray(5);
    gl.vertexAttrib1f(5, -1);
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
    this.attributes([[2, 4], [3, 4], [4, 1], [5, 1]], ballSize, first, 1);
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
  /** Blocks of cells lie one behind another in one texture; the shader keeps half a cell away from the next block. */
  private unevenWarmth(warmth: NonNullable<Shapes["warmth"]>): void {
    const { gl } = this, blocks = warmth.boxes.length / 8;
    gl.activeTexture(gl.TEXTURE11);
    gl.bindTexture(gl.TEXTURE_3D, this.warmths);
    if (!this.warmReady) {
      this.warmReady = true;
      gl.texStorage3D(gl.TEXTURE_3D, 1, gl.RG16F, 8, 8, 8 * 48);
      for (const k of [gl.TEXTURE_MIN_FILTER, gl.TEXTURE_MAG_FILTER]) gl.texParameteri(gl.TEXTURE_3D, k, gl.LINEAR);
      for (const k of [gl.TEXTURE_WRAP_S, gl.TEXTURE_WRAP_T, gl.TEXTURE_WRAP_R]) gl.texParameteri(gl.TEXTURE_3D, k, gl.CLAMP_TO_EDGE);
    }
    gl.texSubImage3D(gl.TEXTURE_3D, 0, 0, 0, 0, 8, 8, 8 * blocks, gl.RG, gl.FLOAT, warmth.cells);
    gl.activeTexture(gl.TEXTURE12);
    gl.bindTexture(gl.TEXTURE_2D, this.warmBoxes);
    gl.texImage2D(gl.TEXTURE_2D, 0, gl.RGBA32F, 2, blocks, 0, gl.RGBA, gl.FLOAT, warmth.boxes);
    for (const k of [gl.TEXTURE_MIN_FILTER, gl.TEXTURE_MAG_FILTER]) gl.texParameteri(gl.TEXTURE_2D, k, gl.NEAREST);
  }
  private warmReady = false;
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
    for (let i = 0; i < 10; i++) { gl.activeTexture(gl.TEXTURE0 + i); gl.bindTexture(gl.TEXTURE_2D, null); }
  }
  private depthMap(size: number): DepthMap {
    const { gl } = this, texture = this.depthTexture(size, size), framebuffer = gl.createFramebuffer()!;
    gl.bindFramebuffer(gl.FRAMEBUFFER, framebuffer);
    gl.framebufferTexture2D(gl.FRAMEBUFFER, gl.DEPTH_ATTACHMENT, gl.TEXTURE_2D, texture, 0);
    gl.drawBuffers([gl.NONE]);
    return { framebuffer, texture };
  }
  private depthTexture(w: number, h: number, marked = false): WebGLTexture {
    const { gl } = this, t = gl.createTexture()!;
    gl.bindTexture(gl.TEXTURE_2D, t);
    if (marked) gl.texImage2D(gl.TEXTURE_2D, 0, gl.DEPTH24_STENCIL8, w, h, 0, gl.DEPTH_STENCIL, gl.UNSIGNED_INT_24_8, null);
    else gl.texImage2D(gl.TEXTURE_2D, 0, gl.DEPTH_COMPONENT24, w, h, 0, gl.DEPTH_COMPONENT, gl.UNSIGNED_INT, null);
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
    const buffers = ([[gl.RGBA8, gl.COLOR_ATTACHMENT0], [gl.DEPTH24_STENCIL8, gl.DEPTH_STENCIL_ATTACHMENT]] as const).map(([format, place]) => {
      const b = gl.createRenderbuffer()!;
      gl.bindFramebuffer(gl.FRAMEBUFFER, many);
      gl.bindRenderbuffer(gl.RENDERBUFFER, b);
      gl.renderbufferStorageMultisample(gl.RENDERBUFFER, Math.min(4, gl.getParameter(gl.MAX_SAMPLES) as number), format, w, h);
      gl.framebufferRenderbuffer(gl.FRAMEBUFFER, place, gl.RENDERBUFFER, b);
      return b;
    });
    const depth = this.depthTexture(w, h, true), color = gl.createTexture()!;
    gl.bindTexture(gl.TEXTURE_2D, color);
    gl.texImage2D(gl.TEXTURE_2D, 0, gl.RGBA8, w, h, 0, gl.RGBA, gl.UNSIGNED_BYTE, null);
    for (const k of [gl.TEXTURE_MIN_FILTER, gl.TEXTURE_MAG_FILTER]) gl.texParameteri(gl.TEXTURE_2D, k, gl.LINEAR);
    for (const k of [gl.TEXTURE_WRAP_S, gl.TEXTURE_WRAP_T]) gl.texParameteri(gl.TEXTURE_2D, k, gl.CLAMP_TO_EDGE);
    gl.bindFramebuffer(gl.FRAMEBUFFER, one);
    gl.framebufferTexture2D(gl.FRAMEBUFFER, gl.COLOR_ATTACHMENT0, gl.TEXTURE_2D, color, 0);
    gl.framebufferTexture2D(gl.FRAMEBUFFER, gl.DEPTH_STENCIL_ATTACHMENT, gl.TEXTURE_2D, depth, 0);
    return {
      many, one, color, depth,
      dispose: () => { buffers.forEach((b) => gl.deleteRenderbuffer(b)); gl.deleteTexture(depth); gl.deleteTexture(color); gl.deleteFramebuffer(many); gl.deleteFramebuffer(one); },
    };
  }
}

/** The largest bodies are enough for rays: crumbs cost as much and are not seen. */
function largest(rows: Float32Array | undefined, most = 48): Float32Array | undefined {
  if (!rows || rows.length <= most * solidSize) return rows;
  const order = Array.from({ length: rows.length / solidSize }, (_, i) => i).sort((a, b) => rows[b * solidSize + 3]! - rows[a * solidSize + 3]!).slice(0, most), out = new Float32Array(most * solidSize);
  order.forEach((row, k) => out.set(rows.subarray(row * solidSize, (row + 1) * solidSize), k * solidSize));
  return out;
}

type Range = readonly [first: number, count: number];
/** Balls sorted by the way they are drawn: smooth spheres, angular crumbs, sand. */
function split(balls: Float32Array, stuffs: readonly Stuff[]): { data: Float32Array; big: Range; crumbs: Range; sand: Range } {
  const n = balls.length / ballSize, kind = new Uint8Array(n), count = [0, 0, 0];
  for (let i = 0; i < n; i++) {
    if (isClearCrumb(balls, i, stuffs)) { kind[i] = 3; continue; }  // drawn with the other clear matter
    const ashes = balls[i * ballSize + 8]! % 1 > 0.5;  // what is left of burnt matter is powder
    kind[i] = ashes ? 2 : balls[i * ballSize + 3]! >= big || stuffs[Math.floor(balls[i * ballSize + 8]!)]?.look === "metal" ? 0 : stuffs[Math.floor(balls[i * ballSize + 8]!)]?.look === "sand" ? 2 : 1;
    count[kind[i]!]!++;
  }
  const first = [0, count[0]!, count[0]! + count[1]!], next = [...first], data = new Float32Array(balls.length);
  for (let i = 0; i < n; i++) if (kind[i]! < 3) data.set(balls.subarray(i * ballSize, (i + 1) * ballSize), next[kind[i]!]!++ * ballSize);
  return { data, big: [first[0]!, count[0]!], crumbs: [first[1]!, count[1]!], sand: [first[2]!, count[2]!] };
}

const icosahedron = (() => {
  const t = (1 + Math.sqrt(5)) / 2;
  return ([[-1, t, 0], [1, t, 0], [-1, -t, 0], [1, -t, 0], [0, -1, t], [0, 1, t], [0, -1, -t], [0, 1, -t], [t, 0, -1], [t, 0, 1], [-t, 0, -1], [-t, 0, 1]] as Vector[]).map(unit);
})();
const icoFaces = [[0, 11, 5], [0, 5, 1], [0, 1, 7], [0, 7, 10], [0, 10, 11], [1, 5, 9], [5, 11, 4], [11, 10, 2], [10, 7, 6], [7, 1, 8], [3, 9, 4], [3, 4, 2], [3, 2, 6], [3, 6, 8], [3, 8, 9], [4, 9, 5], [2, 4, 11], [6, 2, 10], [8, 6, 7], [9, 8, 1]] as const;
/** 1280 triangles that touch a ball of radius one from outside. */
const round = (() => {
  let faces: (readonly [Vector, Vector, Vector])[] = icoFaces.map(([a, b, c]) => [icosahedron[a]!, icosahedron[b]!, icosahedron[c]!]);
  for (let k = 0; k < 3; k++) faces = faces.flatMap(([a, b, c]) => { const x = unit(add(a, b)), y = unit(add(b, c)), z = unit(add(c, a)); return [[a, x, z], [b, y, x], [c, z, y], [x, y, z]] as const; });
  const inside = Math.min(...faces.map(([a, b, c]) => { const n = unit(cross(add(b, scale(a, -1)), add(c, scale(a, -1)))); return Math.abs(n[0] * a[0] + n[1] * a[1] + n[2] * a[2]); }));
  return Float32Array.from(faces.flat().flatMap((p) => p.map((v) => v / inside)));
})();
/** A broken bit of ice or glass is as clear as the whole; only bits under 3 mm look white, as crushed ice does. */
function isClearCrumb(balls: Float32Array, i: number, stuffs: readonly Stuff[]): boolean {
  const r = balls[i * ballSize + 3]!;
  return r > 0.003 && stuffs[Math.floor(balls[i * ballSize + 8]!)]?.look === "clear";
}
function clearCrumbs(balls: Float32Array, stuffs: readonly Stuff[]): Float32Array {
  const list = Array.from({ length: balls.length / ballSize }, (_, i) => i).filter((i) => isClearCrumb(balls, i, stuffs)), out = new Float32Array(list.length * pebble.length / 6 * cornerSize);
  let o = 0;
  for (const i of list) {
    const [x, y, z, r, w, a, b, c, stuff, heat] = balls.subarray(i * ballSize, (i + 1) * ballSize) as unknown as [number, number, number, number, number, number, number, number, number, number];
    const m = [1 - 2 * (b * b + c * c), 2 * (a * b - w * c), 2 * (a * c + w * b), 2 * (a * b + w * c), 1 - 2 * (a * a + c * c), 2 * (b * c - w * a), 2 * (a * c - w * b), 2 * (b * c + w * a), 1 - 2 * (a * a + b * b)] as const;
    for (let k = 0; k < pebble.length; k += 6) {
      const p = pebble[k]!, q = pebble[k + 1]!, s = pebble[k + 2]!, n = pebble[k + 3]!, l = pebble[k + 4]!, t = pebble[k + 5]!;
      out[o++] = x + r * (m[0] * p + m[1] * q + m[2] * s); out[o++] = y + r * (m[3] * p + m[4] * q + m[5] * s); out[o++] = z + r * (m[6] * p + m[7] * q + m[8] * s);
      out[o++] = m[0] * n + m[1] * l + m[2] * t; out[o++] = m[3] * n + m[4] * l + m[5] * t; out[o++] = m[6] * n + m[7] * l + m[8] * t;
      out[o++] = p * r; out[o++] = q * r; out[o++] = s * r; out[o++] = stuff; out[o++] = heat;
    }
  }
  return out;
}
function joined(a: Float32Array, b: Float32Array): Float32Array {
  if (!b.length) return a;
  const both = new Float32Array(a.length + b.length);
  both.set(a); both.set(b, a.length);
  return both;
}
/** An icosahedron with its corners pushed about: position and flat normal. */
function stone(): Float32Array {
  const push = [1, 0.82, 1.1, 0.9, 0.78, 1.05, 0.95, 1.12, 0.85, 1, 0.92, 1.08], corner = icosahedron.map((c, i) => scale(c, push[i]!));
  return Float32Array.from(icoFaces.flatMap(([a, b, c]) => {
    const p = [corner[a!]!, corner[b!]!, corner[c!]!] as const, n = unit(cross(add(p[1], scale(p[0], -1)), add(p[2], scale(p[0], -1))));
    return p.flatMap((v) => [...v, ...n]);
  }));
}
const pebble = stone();
