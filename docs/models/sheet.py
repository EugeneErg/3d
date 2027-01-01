# Модель одного тонкого слоя: частицы, сетка, уровень, край. Ответ за секунды. Запуск: python3 docs/models/sheet.py (нужен numpy). Силы: g – на гранях (взята в ядро), p – точный уклон на частицу (греет).
import numpy as np,sys
h=.0125;g=9.81;R=8;NX,NZ=42,30
S=np.fromfunction(lambda x,z:(x<1)|(z<1)|(x>NX-2)|(z>NZ-2),(NX,NZ)); W=np.array([[1,2,1],[2,4,2],[1,2,1]],float)
def conv(A):
    P=np.pad(A,1); return sum(W[a,b]*P[a:a+NX,b:b+NZ] for a in range(3) for b in range(3))
NB=conv((~S).astype(float)); NB[S]=1
def corners(px,ox,oz):
    gx=px[:,0]/h-ox; gz=px[:,1]/h-oz; i=np.floor(gx).astype(int); k=np.floor(gz).astype(int); fx=gx-i; fz=gz-k
    return [(i+a,k+b,(fx if a else 1-fx)*(fz if b else 1-fz),a-fx,b-fz) for a in(0,1) for b in(0,1)],i,k,fx,fz
def add(A,i,k,w): A+=np.bincount(i*A.shape[1]+k,w,A.size).reshape(A.shape)
def refl(D):
    D=D.copy(); P=D.copy()
    P[0]=P[1];P[NX-1]=P[NX-2];P[:,0]=P[:,1];P[:,NZ-1]=P[:,NZ-2]
    H=conv(P)/16; H[S]=0; return H
def depth(p):
    D=np.zeros((NX,NZ)); c,*_=corners(p,.5,.5); oi,ok=(p/h).astype(int).T
    for i,k,w,_,_ in c: s=S[i,k]; add(D,np.where(s,oi,i),np.where(s,ok,k),w/R)
    return D
def phi(D):
    H=conv(D)/NB; c=np.minimum(H-.5,0); c[S]=0; return conv(c/NB),H
def force(p,f):
    _,i,k,fx,fz=corners(p,.5,.5); oi,ok=(p/h).astype(int).T; own=f[oi,ok]
    v=[[np.where(S[i+a,k+b],own,f[i+a,k+b]) for b in(0,1)] for a in(0,1)]
    return g*np.stack([(v[0][0]-v[1][0])*(1-fz)+(v[0][1]-v[1][1])*fz,(v[0][0]-v[0][1])*(1-fx)+(v[1][0]-v[1][1])*fx],1)
def energy(p): H=conv(depth(p))/NB; H[S]=0; return g*h*.5*(H**2).sum()/(len(p)/R)*1e6
off=[(0.,.5),(.5,0.)]
def run(n,T,opt,seed=0,dt=1/240,damp=1.23,parts=5):
    rng=np.random.default_rng(seed); p=(np.clip(rng.normal([NX*h/2,NZ*h/2],opt['pile']*h,(n,2)),1.5*h,[(NX-1.5)*h,(NZ-1.5)*h]) if 'pile' in opt else rng.uniform([1.5*h,1.5*h],[(NX-1.5)*h,(NZ-1.5)*h],(n,2))); v=np.zeros((n,2)); C=np.zeros((n,2,2)); out=[]
    N=int(T/dt)
    for t in range(N):
        D=depth(p); f,H=phi(D)
        if 'K' in opt:
            H=D
            for _ in range(opt['K']): H=refl(H)
        F=force(p,f) if opt['force']=='p' else None; U=[]
        for a in(0,1):
            m=np.zeros((NX+1,NZ+1)); q=np.zeros_like(m); c,*_=corners(p,*off[a])
            for i,k,w,dx,dz in c:
                vv=v[:,a]+(F[:,a]*dt if F is not None else 0)+(h*(C[:,a,0]*dx+C[:,a,1]*dz) if opt.get('apic',1) else 0); add(m,i,k,w); add(q,i,k,w*vv)
            u=np.where(m>1e-9,q/np.maximum(m,1e-9),0)
            if opt['force'] in('g','f'):
                L=(np.minimum(H-.5,0)+opt.get('S',0)*np.exp(-H*R)) if opt['force']=='g' else f; dd=np.zeros_like(u)
                if a==0: dd[1:NX,:NZ]=-(L[1:]-L[:-1])
                else: dd[:NX,1:NZ]=-(L[:,1:]-L[:,:-1])
                u+=g*dd*dt*(m>1e-9)
            if 'soft' in opt:
                Dp=np.pad(D,((0,1),(0,1))); A=np.roll(Dp,1,a); w=np.minimum(Dp*R,1); wa=np.minimum(A*R,1)
                most=opt['soft']*.5*abs(w-wa)/np.maximum((Dp+A)/2*R,1e-9)*dt
                u=u+opt.get('draw',0)*most*np.sign(w-wa); u=np.sign(u)*np.maximum(abs(u)-most,0)
            if 'cling' in opt:
                Dp=np.pad(D,((0,1),(0,1))); A=np.roll(Dp,1,a); edge=(Dp>1e-9)!=(A>1e-9); most=opt['cling']/np.maximum(np.maximum(Dp,A),1/R)/R*dt
                u=np.where(edge,np.sign(u)*np.maximum(abs(u)-most,0),u)
            if 'real' in opt:
                Dp=np.pad(D,((0,1),(0,1))); A=np.roll(Dp,1,a); fr=lambda d: np.where(d>0,1/np.clip(d*R,1,R)**2,0)
                two=(Dp>0)*1+(A>0)*1; u/=1+damp*dt*np.maximum(fr(Dp),fr(A))*(two/2 if opt['real']=='half' else 1)
            else: u/=1+damp*dt
            if a==0: u[:2]=0;u[NX-1:]=0; u[:,0]=u[:,1];u[:,NZ-1]=u[:,NZ-2]
            else: u[:,:2]=0;u[:,NZ-1:]=0;u[0]=u[1];u[NX-1]=u[NX-2]
            U.append(u)
        def at(x,slope=False):
            r=np.zeros_like(x); K=np.zeros((len(x),2,2))
            for a in(0,1):
                c,i0,k0,fx,fz=corners(x,*off[a])
                for i,k,w,dx,dz in c: r[:,a]+=w*U[a][i,k]
                if slope:
                    q=[[U[a][i0+s,k0+r_] for r_ in(0,1)] for s in(0,1)]
                    K[:,a,0]=((q[1][0]-q[0][0])*(1-fz)+(q[1][1]-q[0][1])*fz)/h; K[:,a,1]=((q[0][1]-q[0][0])*(1-fx)+(q[1][1]-q[1][0])*fx)/h
            return (r,K) if slope else r
        v,C=at(p,True); way=at(p+v*.5*dt) if opt.get('mid',1) else v
        old=p; p=np.clip(p+way*dt,1.02*h,[(NX-1.02)*h,(NZ-1.02)*h])
        if (t+1)%(N//parts)==0: s=np.linalg.norm(p-old,axis=1)/dt*1e3; out.append(f"{np.sqrt((s**2).mean()):.3f}/{s.max():.2f} E{energy(p):.0f}")
    return '  '.join(out)
if __name__=='__main__':
    for n in(412,1236):
        for name,o in {"уровень на грани":dict(force='g'),"B² на грани":dict(force='f'),"точный уклон":dict(force='p'),"точный, без APIC":dict(force='p',apic=0),"точный, без середины":dict(force='p',mid=0),"точный+край":dict(force='p',cling=.5)}.items(): print(n,name,run(n,25,o),flush=True)
