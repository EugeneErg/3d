# Струя из крана: цепочка кусочков, которые плывут вместе с жидкостью. Вес тянет, тройная вязкость и натяжение держат. Сверка со установившимся решением из strand.py и с тем, что бывает до него и после. Запуск: python3 docs/models/drip.py
import numpy as np
from scipy.linalg import solve_banded
def window(s,top,V,freetop=False):
    n=len(s); z=np.r_[top,s]; r=np.sqrt(V/np.pi/np.maximum(np.diff(z),1e-7)); R=np.empty(n)
    for i in range(n):
        half=np.pi*r[i]; m=(z[i]+z[i+1])/2; b=i; a=i
        while b<n-1 and z[b+2]<m+half: b+=1
        while a>0 and z[a-1]>m-half: a-=1
        R[i]=np.sqrt((b-a+1)*V/np.pi/max(z[b+1]-z[a],1e-7))
        # свободный конец стягивается весь разом: на последней полуокружности сила растёт от нуля
        R[i]*=np.clip((z[n]-m)/half,0,1)
        if freetop: R[i]*=np.clip((m-z[0])/half,0,1)
    return r,R
g=9.81
def run(rho,mu,gam,v0,r0,V,T,H=.35,dt=1/180,mode='b',log=(),close=1e9):
    every=V/(np.pi*r0*r0*v0); s=np.zeros(0);v=np.zeros(0);age=np.zeros(0);t=0;out=[];nxt=.5*every;m=rho*V;land=[];cut=False
    while t<T-1e-9:
        op=t<close
        while op and nxt<=t+dt+1e-12: s=np.r_[-(nxt-t)*v0,s]; v=np.r_[v0,v]; age=np.r_[-(nxt-t),age]; nxt+=every
        n=len(s)
        if n:
            top=s[0]-v0*every if op else 0.
            vn=v0 if op else 0.
            d=np.clip(age+dt,0,dt); d=np.maximum(d,1e-9) # своё время снаружи
            # предсказанная длина: где концы будут в середине своего шага
            r,R=window(s,top,V,cut); l=np.maximum(np.diff(np.r_[top,s]),1e-7)
            for it in range(2 if 'p' in mode else 1):
                k=3*mu*V/l**2
                if cut: k[0]=0; R[0]=0
                ten=gam*np.pi*R; out_=age+dt>0
                f=m*g-ten+np.r_[ten[1:],0.]; kd=np.r_[k[1:],0.]
                a=np.zeros((3,n)); a[1]=m/d+k+kd; a[0,1:]=-k[1:]; a[2,:-1]=-k[1:]; b=m*v/d+f; b[0]+=k[0]*vn
                w=solve_banded((1,1),a,b)
                if 'p' in mode:
                    s2=np.where(out_, np.where(age<0,0,s)+w*d, s+v0*dt); top2=top+vn*dt; l2=np.diff(np.r_[top2,s2]); l0=np.diff(np.r_[top,s]); l=np.sqrt(l0*np.maximum(l2,1e-7))
            s=np.where(out_, np.where(age<0,0,s)+w*d, s+v0*dt); v=np.where(out_,w,v0); age=age+dt
        if not op and n and not cut: rr=np.sqrt(V/np.pi/max(s[0],1e-7)); cut=max(mu*rr/(.0709*gam),np.sqrt(rho/gam*(rr/.7)**3))<dt
        t+=dt; hit=s>H
        if hit.any(): land+=[t]; s=s[~hit];v=v[~hit];age=age[~hit]
        for L in log:
            if abs(t-L)<dt/2: z=np.r_[min(0,s[0]-v0*every) if op else 0,s]; out.append((z[1:]/2+z[:-1]/2,np.sqrt(V/np.pi/np.maximum(np.diff(z),1e-9))))
    return out,land
if __name__=='__main__':
  V0=.0125**3/8
  for mode in ('b',):
   for nm,a,need in (('гл',(1261,1.447,.063,.1061),{3:4.19,8:3.07,15:2.56}),('мёд',(1420,14.34,.055,.0121),{3:2.5,8:1.38,15:1.02}),('вода',(1000,1e-3,.072,1.1902),{8:8.3,15:7.55})):
    for dt in (1/180,1/720):
      q=[];
      o,l=run(*a,.01,V0,3.,dt=dt,mode=mode,log=list(np.arange(2,3,.0501)))
      for z,r in o: q.append([np.interp(x/100,z,r)*1e3 for x in need])
      q=np.array(q); print(mode,nm,round(dt*1e3,1),'среднее',q.mean(0).round(2),'разброс %',(q.std(0)/q.mean(0)*100).round(1),'надо',list(need.values()),'касание',round(l[0],3))
      o,l=run(*a,.01,V0,1.2 if nm=='вода' else 2.4,dt=dt,mode=mode,close=1.,log=[.05,.1,.15,1.03,1.06,1.12,1.3,1.6,2.]); print('   наибольший радиус и самый короткий в воздухе:',[(round(r[1:].max()*1e3,1),len(r)) for z,r in o if len(r)>1])
