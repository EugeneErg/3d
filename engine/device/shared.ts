/** Числа, общие для страницы и программ видеокарты: читаем их из самой программы, чтобы не разошлись. */
export function numbersIn(code: string): (name: string) => number {
  return name => { const found = code.match(new RegExp(`const ${name} = (\\d+)u`)); if (!found) throw new Error(`В программе нет числа ${name}`); return Number(found[1]); };
}
