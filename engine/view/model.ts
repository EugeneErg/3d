import type { View } from "../world/scene";
import type { World } from "../world/world";

/** Что картинка берёт у физики. Только читает. */
export interface Model { memory: Record<"place" | "mixes" | "seen" | "flow" | "room" | "store" | "clump" | "shape", GPUBuffer>; freezes: boolean; windy: boolean; /** Которое по счёту состояние мира. */ edition: number; /** Которое расположение вещества: у спящего мира меняются только тепло и газ. */ layout: number }
/** Что ей нужно знать о сцене: сосуд, откуда смотреть и из чего она сделана. */
export type Sight = View & Pick<World, "cells" | "size" | "kinds" | "pours" | "dust" | "lumps">;
