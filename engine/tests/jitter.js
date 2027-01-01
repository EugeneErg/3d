// Дрожит вода или картинка? 1235 частиц тонким слоем: сдвиг за секунду, путь, и сколько точек экрана сменилось за полсекунды.
b.stop(); await new Promise(r=>setTimeout(r,300)); const out=[], shots=[];
b.open("fill"); b.stop(); const s=b.scene(), h=s.size; b.use(0,[s.cells[0]*h*.35,h*2,s.cells[2]*h*.5]); await b.run(12); b.drop(); let at=0;
const px=async u=>{ const i=new Image(); i.src=u; await i.decode(); const c=new OffscreenCanvas(i.width,i.height), g=c.getContext("2d"); g.drawImage(i,0,0); return g.getImageData(0,0,i.width,i.height).data; };
const diff=(a,c)=>{ let n=0,m=0,e=0; for(let i=0;i<a.length;i+=4){ const d=Math.abs(a[i+1]-c[i+1]); e+=d; if(d>8)n++; m=Math.max(m,d);} return `пикс. изменилось ${(n/(a.length/4)*100).toFixed(2)}%, больше всего ${m}`; };
const q=(v,f)=>v[Math.min(v.length-1,v.length*f|0)];
for(const t of [5,15,40]){ await b.run(t*60-at); at=t*60; const P=[await b.read()]; const im=t>5?[await px(await b.draw())]:null; for(let k=0;k<30;k++){ await b.run(1); at++; P.push(await b.read()); }
 if(im){ im.push(await px(await b.draw())); im.push(await px(await b.draw())); }
 const net=[],path=[],y=[]; const N=P[0].length/4; for(let i=0;i<N;i++){ if(P[0][i*4+1]<-9||P[30][i*4+1]<-9) continue; let w=0; for(let k=0;k<30;k++) w+=Math.hypot(P[k+1][i*4]-P[k][i*4],P[k+1][i*4+2]-P[k][i*4+2],P[k+1][i*4+1]-P[k][i*4+1]); path.push(w*2e3); net.push(Math.hypot(P[30][i*4]-P[0][i*4],P[30][i*4+2]-P[0][i*4+2])*2e3); let a=1e9,c=-1e9; for(const p of P){a=Math.min(a,p[i*4+1]);c=Math.max(c,p[i*4+1]);} y.push((c-a)*1e3); }
 for(const v of [net,path,y]) v.sort((a,c)=>a-c); const f=v=>[.5,.9,.99,1].map(k=>q(v,k).toFixed(3)).join("/");
 out.push(`  ${t}с, ${net.length}: сдвиг мм/с ${f(net)}; путь ${f(path)}; скачки вверх-вниз мм ${f(y)}${im?`; картинка за полсекунды: ${diff(im[0],im[1])}; та же вода дважды: ${diff(im[1],im[2])}`:""}`); }
return {t:out.join("\n")};
