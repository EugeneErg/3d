const o = [], state = async n => { const p = await b.read(), x = await b.read("mixes"); let gone = 0, nan = 0, firm = 0, y = 0; for (let i = 0; i < p.length / 4; i++) { if (!(p[i * 4 + 1] === p[i * 4 + 1])) nan++; else if (p[i * 4 + 1] < -9) gone++; else if (x[i * 12 + 10] > 0) { firm++; y += p[i * 4 + 1]; } } o.push(`${n}: частиц ${p.length / 4}, пропало ${gone}, не число ${nan}, твёрдых ${firm}, высота ${(y / firm).toFixed(4)}`); };
b.stop(); await new Promise(r => setTimeout(r, 500));
for (const n of ["forge", "water", "ice", "rime", "float"]) { b.open(n); b.stop(); await state(n + " 0"); await b.run(1); await state(n + " 1"); await b.run(19); await state(n + " 20"); await b.draw(); await b.draw(); await b.draw(); o.push(n + " ошибок " + TROUBLE.length); }
return o;
