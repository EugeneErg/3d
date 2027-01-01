# Круглая лужа густого с постоянным притоком посередине: h_t = (g/3ν)(1/r)(r h³ h_r)_r (Хапперт, 1982). Эталон для проверки «горка» в engine/tests/world.js. Запуск: python3 docs/models/mound.py
import numpy as np
g,nu,Q=9.81,.0101,3.8e-6   # мёд, 14,3 Па·с; приток из крана 2 см, м³/с
N=120; R=.15; dr=R/N; r=(np.arange(N)+.5)*dr; h=np.zeros(N)+1e-6; t=0; k=g/3/nu
while t<40:
    rf=np.arange(1,N)*dr; hf=(h[1:]+h[:-1])/2; f=-k*hf**3*(h[1:]-h[:-1])/dr*2*np.pi*rf; dt=min(.2*dr*dr/(k*h.max()**3),.01)
    q=np.r_[Q,f,0]; h+=dt*(q[:-1]-q[1:])/(2*np.pi*r*dr); t+=dt
    for T in (10,40):
        if abs(t-T)<dt/2: print(f"{T} с: край {r[h>1e-4].max()*100:.1f} см, высота по кольцам 12,5 мм, мм:",[round(float(h[(r>=i*.0125)&(r<(i+1)*.0125)].mean()*1e3),1) for i in range(8)])
