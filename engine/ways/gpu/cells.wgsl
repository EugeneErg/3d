// Клетка несёт три смеси: тело (газ, а в стенке – её вещество), плёнку и крупинки.
struct Cell { body: Mix, film: Mix, grain: Mix }
@group(0) @binding(6) var<storage, read_write> cells: array<Cell>;
