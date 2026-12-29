import records from "./records.wgsl";

/** Те же числа, что у программ видеокарты: читаем их из одного файла, чтобы не разошлись. */
const of = (name: string) => { const found = records.match(new RegExp(`const ${name} = (\\d+)u`)); if (!found) throw new Error(`Нет записи ${name}`); return Number(found[1]); };
export const MIX = of("MIX"), FORM = of("FORM"), PART = of("PART"), KIN = of("KIN"), BODIES = of("BODIES"), ROW = of("ROW"), PILE = of("PILE"), WIDTH = of("WIDTH"), PAGE = of("PAGE"), CELL = of("CELL"), FACET = of("FACET"), YARD = of("YARD");
