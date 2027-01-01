import { numbersIn } from "../math/shared";
import records from "./records.wgsl";
import thread from "./thread.wgsl";

const of = numbersIn(records);
export const MIX = of("MIX"), PART = of("PART"), JET = of("JET"), RIDES = of("RIDES"), BODIES = of("BODIES"), ROW = of("ROW"), PILE = of("PILE"), WIDTH = of("WIDTH"), PAGE = of("PAGE"), CELL = of("CELL"), YARD = of("YARD"), GONE = of("GONE");
/** Где у частицы струи записана нить, см. thread.wgsl. */
const at = numbersIn(thread); export const THREAD = { off: at("THREAD_OFF"), wide: at("THREAD_WIDE"), up: at("THREAD_UP") };
