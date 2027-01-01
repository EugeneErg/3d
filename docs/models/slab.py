# Откуда у тонкого слоя лишняя энергия: работа силы по замкнутому кругу и полный счёт энергии по частям шага. Запуск: python3 docs/models/slab.py (нужен numpy).
import numpy as np
h=.0125;g=9.81;R=8;NX,NZ=42,30;nu_=1.23
S=np.fromfunction(lambda x,z:(x<1)|(z<1)|(x>NX-2)|(z>NZ-2),(NX,NZ))
def add(A,i,k,w): A+=np.bincount(i*A.shape[1]+k,w,A.size).reshape(A.shape)
def smooth(D):
    P=D.copy();P[0]=P[1];P[NX-1]=P[NX-2];P[:,0]=P[:,1];P[:,NZ-1]=P[:,NZ-2]
    Q=np.pad(P,1); W=[[1,2,1],[2,4,2],[1,2,1]]; H=sum(W[a][b]*Q[a:a+NX,b:b+NZ] for a in range(3) for b in range(3))/16; H[S]=0; return H
fold=lambda i,n: np.where(i<1,1-i,np.where(i>n-2,2*n-3-i,i))
def kern(x,kind):
    """узлы, веса и производные (на клетку) вдоль одной оси; x в клетках, центры в .5"""
    u=x-.5
    if kind=='L': i=np.floor(u).astype(int); f=u-i; return [i,i+1],[1-f,f],[-np.ones_like(f),np.ones_like(f)]
    i=np.round(u).astype(int); d=u-i; return [i-1,i,i+1],[.5*(.5-d)**2,.75-d**2,.5*(.5+d)**2],[-(.5-d),-2*d,.5+d]
def lay(p,kind):
    X=kern(p[:,0]/h,kind); Z=kern(p[:,1]/h,kind); D=np.zeros((NX,NZ)); idx=[]
    for i,wx,dx in zip(*X):
        for k,wz,dz in zip(*Z): a,b=fold(i,NX),fold(k,NZ); add(D,a,b,wx*wz/R); idx.append((a,b,dx*wz,wx*dz))
    return D,idx
def phi(D,rim): H=smooth(D); return np.where(S,0,np.minimum(H-.5,0)+rim*np.exp(-H*R))   # E=сумма по H; для линейной части dE/dD=smooth(D)
def exact(p,kind,rim):
    """энергия E = ½DᵀBD + rim·Σ(1−e^{−RH})/R, H=BD; сила – её точный уклон"""
    D,idx=lay(p,kind); H=smooth(D); f=H+smooth(np.where(S,0,rim*np.exp(-H*R))); F=np.zeros_like(p)
    for a,b,gx,gz in idx: F[:,0]-=f[a,b]*gx; F[:,1]-=f[a,b]*gz
    return g*F,D,H
def energy(p,kind,rim): D,_=lay(p,kind); H=smooth(D); return g*h*R*(.5*(D*H).sum()+rim/R*(1-np.exp(-H*R))[~S].sum())/len(p)*1e6
off=[(0.,.5),(.5,0.)]
def corners(p,o):
    a=p[:,0]/h-o[0]; b=p[:,1]/h-o[1]; i=np.floor(a).astype(int); k=np.floor(b).astype(int); fx=a-i; fz=b-k
    return [(i+s,k+r,(fx if s else 1-fx)*(fz if r else 1-fz),s-fx,r-fz) for s in(0,1) for r in(0,1)],i,k,fx,fz
def gridforce(p,kind,rim):
    D,_=lay(p,kind); f=phi(D,rim); U=[np.zeros((NX+1,NZ+1)) for _ in off]; U[0][1:NX,:NZ]=-(f[1:]-f[:-1]); U[1][:NX,1:NZ]=-(f[:,1:]-f[:,:-1])
    U[0][1]=0;U[0][NX-1]=0;U[1][:,1]=0;U[1][:,NZ-1]=0
    return [g*u for u in U],D
def circle(kind,mode,rim=.033,seed=1):
    """работа силы по кругу для одной частицы среди стоящих, мкДж/кг, и наибольшая сила на путь"""
    rng=np.random.default_rng(seed); p=rng.uniform(10*h,20*h,(110,2)); c=p[0].copy(); W=0;A=0;N=720
    for j in range(N):
        t=2*np.pi*j/N; dt=2*np.pi/N; p[0]=c+.6*h*np.array([np.cos(t),np.sin(t)]); v=.6*h*dt*np.array([-np.sin(t),np.cos(t)])
        if mode=='p': F=exact(p,kind,rim)[0][0]
        else:
            U,_=gridforce(p,kind,rim); F=np.array([sum(w[0]*U[a][i[0],k[0]] for i,k,w,_,_ in corners(p[:1],off[a])[0]) for a in(0,1)])
        W+=F@v; A+=np.linalg.norm(F)*np.linalg.norm(v)
    return W*1e6,A*1e6
def run(n,T,kind,mode,cling=.5,rim=.033,dt=1/120,seed=0,parts=5,mid=1,warm=20,full=1):
    """баланс по частям шага, мкДж/кг за участок: dE – энергия уровня, kin – энергия движения частиц (с наклонами)"""
    rng=np.random.default_rng(seed); p=rng.uniform(1.5*h,[(NX-1.5)*h,(NZ-1.5)*h],(n,2)); v=np.zeros((n,2)); C=np.zeros((n,2,2)); N=int(T/dt); acc=np.zeros(6); out=[]
    E0=None
    for t in range(N):
        if mode=='p': F,D,H=exact(p,kind,rim); G=None
        else: G,D=gridforce(p,kind,rim); F=np.zeros_like(p)
        U=[]; Dp=np.pad(D,((0,1),(0,1))); K=[0,0,0]
        for a in(0,1):
            m=np.zeros((NX+1,NZ+1)); q=np.zeros_like(m)
            for i,k,w,dx,dz in corners(p,off[a])[0]: add(m,i,k,w); add(q,i,k,w*(v[:,a]+h*(C[:,a,0]*dx+C[:,a,1]*dz)))
            f=np.zeros_like(m)
            if not G:
                for i,k,w,_,_ in corners(p,off[a])[0]: add(f,i,k,w*F[:,a]*dt)
            M=np.maximum(m,1e-12); u=np.where(m>1e-9,q/M,0); K[0]+=.5*(m*u*u).sum()
            u0=u; u=u+np.where(m>1e-9,f/M,0)+(G[a]*dt*(m>1e-9) if G else 0)
            if a==0: u[:2]=0;u[NX-1:]=0
            else: u[:,:2]=0;u[:,NZ-1:]=0
            K[1]+=.5*(m*u*u).sum()
            A=np.roll(Dp,1,a); w=np.minimum(Dp*R,1); wa=np.minimum(A*R,1); most=cling*abs(w-wa)/np.maximum((Dp+A)*R,1e-9)*dt
            fr=np.maximum(np.where(Dp>0,1/np.clip(Dp*R,1,R)**2,0),np.where(A>0,1/np.clip(A*R,1,R)**2,0))
            u=np.sign(u)*np.maximum(abs(u)-most,0)/(1+nu_*dt*fr); K[2]+=.5*(m*u*u).sum()
            if a==0: u[:,0]=u[:,1];u[:,NZ-1]=u[:,NZ-2]
            else: u[0]=u[1];u[NX-1]=u[NX-2]
            U.append(u)
        def at(x,slope=False):
            r=np.zeros_like(x); Q=np.zeros((len(x),2,2))
            for a in(0,1):
                c,i0,k0,fx,fz=corners(x,off[a])
                for i,k,w,_,_ in c: r[:,a]+=w*U[a][i,k]
                if slope:
                    q=[[U[a][i0+s,k0+e] for e in(0,1)] for s in(0,1)]
                    Q[:,a,0]=((q[1][0]-q[0][0])*(1-fz)+(q[1][1]-q[0][1])*fz)/h; Q[:,a,1]=((q[0][1]-q[0][0])*(1-fx)+(q[1][1]-q[1][0])*fx)/h
            return (r,Q) if slope else r
        Ea=energy(p,kind,rim); v,C=at(p,True); old=p; way=at(p+v*.5*dt) if mid else v; p=np.clip(p+way*dt,1.02*h,[(NX-1.02)*h,(NZ-1.02)*h]); Eb=energy(p,kind,rim)
        s=1e6/n; acc+=[(K[1]-K[0])*s,(K[2]-K[1])*s,Eb-Ea,(K[0]-acc_last)*s if t else 0,0,0]; acc_last=K[2]
        if (t+1)%(N//parts)==0:
            sp=np.linalg.norm(p-old,axis=1)/dt*1e3; f,r,e,x=acc[:4]
            out.append(f"{(t+1)*dt:.0f}с {np.sqrt((sp**2).mean()):.4f} мм/с: сила дала {f:+.4f}, уровень отдал {-e:+.4f} → ЛИШНЕЕ {f+e:+.4f}; перенос {x:+.4f}; трение {r:+.4f}"); acc[:]=0
    return '\n    '.join(out)
if __name__ == '__main__':
    for nm,k,m in [("как в ядре: сила на гранях",'L','g'),("точный уклон, прежний вес",'L','p'),("точный уклон, гладкий вес",'Q','p')]:
        r=[circle(k,m,seed=s) for s in range(6)]; print(nm,"работа за круг, мкДж/кг:"," ".join(f"{w:.2f}" for w,_ in r)," весь путь силы:",f"{np.mean([a for _,a in r]):.0f}")
    for nm,o in {"как в ядре":dict(kind='L',mode='g'),"точный гладкий":dict(kind='Q',mode='p'),"точный гладкий, без края":dict(kind='Q',mode='p',cling=0)}.items(): print(nm,"\n   ",run(1236,50,**o),flush=True)
