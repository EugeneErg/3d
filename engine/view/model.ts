import type { View } from "../world/scene";
import type { World } from "../world/world";
import type { Yard } from "../world/yard";

/** Что картинке нужно знать о сцене: сосуд, откуда смотреть и из чего она сделана. Само вещество она берёт из ways/sight. */
export type Sight = View & Pick<World, "cells" | "size" | "kinds" | "pours" | "dust" | "lumps" | "puts"> & { yard?: Pick<Yard, "made"> };
