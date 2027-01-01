# Падающая струя: точное решение уравнения Эггерса–Дюпона против местной формулы и одна кривая на все жидкости. Запуск: python3 docs/models/strand.py (нужны numpy, scipy).
# Точное стационарное решение Эггерса–Дюпона без натяжения: v v' = g + 3ν(v'' − v'²/v). Против местной формулы: a = g − 6ν a²/v³
import numpy as np
from scipy.integrate import solve_bvp
g=9.81
def exact(nu,v0,H=.3):
    f=lambda z,y: np.vstack([y[1],(y[0]*y[1]-g)/(3*nu)+y[1]**2/y[0]])
    bc=lambda a,b: np.array([a[0]-v0,b[0]*b[1]-g])           # внизу – свободное падение
    z=np.linspace(0,H,2000); v=np.sqrt(v0**2+2*g*z); best=None
    for k in np.geomspace(.03*1.0,1,14): 
        n=nu*k; s=solve_bvp(lambda z,y:np.vstack([y[1],(y[0]*y[1]-g)/(3*n)+y[1]**2/y[0]]),bc,z if best is None else best.x,np.vstack([v,g/v]) if best is None else best.y,max_nodes=200000,tol=1e-4)
        if s.success: best=s
    return best
def local(nu,v0,H=.3,dt=1e-4):
    v=v0;z=0;t=0;Z=[0];U=[v0];Tt=[0]
    while z<H: k=6*nu/v**3; a=2*g/(1+np.sqrt(1+4*k*g)); z+=v*dt;v+=a*dt;t+=dt; Z.append(z);U.append(v);Tt.append(t)
    return np.array(Z),np.array(U),np.array(Tt)
for nm,nu,v0 in [("мёд 7,5 Па·с",.0053,.092),("глицерин",.0011,.384)]:
    s=exact(nu,v0); Z,U,T=local(nu,v0)
    print(nm,"сошлось" if s is not None else "нет", "время падения местной",round(T[-1],3),"точной",round(float(np.trapezoid(1/s.y[0],s.x)),3) if s is not None else '',"свободной",round((np.sqrt(v0**2+2*g*.3)-v0)/g,3))
    for z in (.01,.03,.08,.15,.28): print(f"   {z*100:.0f} см: точная v {np.interp(z,s.x,s.y[0]):.3f} местная {np.interp(z,Z,U):.3f} свободная {np.sqrt(v0**2+2*g*z):.3f}; радиус {20*np.sqrt(v0/np.interp(z,s.x,s.y[0])):.1f} / {20*np.sqrt(v0/np.interp(z,Z,U)):.1f} мм")
from scipy.integrate import solve_ivp
from scipy.optimize import minimize
# безразмерно: u=v/(νg)^{1/3}, ускорение Φ(u): dΦ/du из u u' = 1+3(u''−u'²/u), a=u u'=Φ → u'=Φ/u, u''=(Φ/u)(Φ'/u−Φ/u²)  → Φ=1+3[(ΦΦ')/u² − 2Φ²/u³]
# неустойчиво вперёд – интегрируем назад от свободного падения (большие u)
F=lambda u,P: (P-1)*u*u/(3*P)+2*P/u
u1=12.; P1=1-6/u1**3
s=solve_ivp(F,(u1,.03),[P1],rtol=1e-10,atol=1e-12,dense_output=True,method='LSODA')
U=np.geomspace(.05,11,200); P=s.sol(U)[0]; print("малые u: Φ/u^1.5 =",P[0]/U[0]**1.5,"(теория 0.816)")
c=(1-P)*U**3/P**2; print("c(u):",[(round(a,2),round(b,2)) for a,b in zip(U[::25],c[::25])])
def app(k): C=(1.5+6*(k[0]*U)**k[1])/(1+(k[0]*U)**k[1]); q=C/U**3; return 2/(1+np.sqrt(1+4*q))
r=minimize(lambda k: np.max(abs(app(k)/P-1)),[.5,1.5],method='Nelder-Mead'); print("подгонка k,n",r.x,"наибольшая ошибка",r.fun)
for n in (1,1.5,2):
    q=minimize(lambda k: np.max(abs(app([k[0],n])/P-1)),[.5],method='Nelder-Mead'); print(n,q.x,q.fun)
