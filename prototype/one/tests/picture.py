"""Рисует форму из имя.off. Куски разного оттенка и чуть раздвинуты от середины (apart), чтобы видеть трещины."""
import numpy as np
from PIL import Image
def load(name):
    L=open(name).read().split('\n'); n,q=map(int,L[0].split()); return np.array([l.split() for l in L[1:n+1]],float),np.array([l.split() for l in L[n+1:n+q+1]],float)
def draw(name,col,W=290,H=420,middle=(0,.05,0),scale=2400,turn=.5,tilt=.3,apart=0.,paper=(236,238,241),cut=False):
    P,E=load(name); T,C=E[:,:4].astype(int),E[:,4].astype(int); ct,st,cp,sp=np.cos(turn),np.sin(turn),np.cos(tilt),np.sin(tilt); sides={}; keep=np.ones(len(T),bool)
    keep&=np.ptp(P[T],1).max(1)<.7*np.ptp(np.percentile(P,[2,98],0),0).max(); keep&=(np.abs(P[T].mean(1)-np.median(P,0)).max(1)<1.) # улетевшее далеко не рисуем
    if cut: keep&=P[T].mean(1)[:,0]<0
    for e in np.flatnonzero(keep):
        for s in ((1,2,3),(0,3,2),(0,1,3),(0,2,1)):
            f=tuple(T[e][list(s)]); k=(C[e],)+tuple(sorted(f)); sides[k]=None if k in sides else (f,C[e])
    whole=np.median(P,0); shift={c:(np.median(P[T[C==c]],(0,1))-whole)*apart for c in np.unique(C)}; dice=np.random.default_rng(4); tone={c:dice.uniform(.72,1.12) for c in shift}; tone[np.bincount(C).argmax()]=1
    img=np.empty((H,W,3)); img[:]=paper; deep=np.full((H,W),1e9); sun=np.array([-.45,.75,-.5]); sun/=np.linalg.norm(sun)
    for v in sides.values():
        if not v: continue
        p=P[list(v[0])]+shift[v[1]]; n=np.cross(p[1]-p[0],p[2]-p[0]); l=np.linalg.norm(n)
        if l==0: continue
        p=p-np.array(middle); x=p[:,0]*ct+p[:,2]*st; z=-p[:,0]*st+p[:,2]*ct; q=np.stack([W/2+x*scale,H/2-(p[:,1]*cp+z*sp)*scale,z*cp-p[:,1]*sp],1); c=np.clip(np.array(col)*tone[v[1]]*(.45+.7*max(0,n@sun/l)),0,255)
        x0,x1=int(max(0,q[:,0].min())),int(min(W-1,q[:,0].max()+1)); y0,y1=int(max(0,q[:,1].min())),int(min(H-1,q[:,1].max()+1))
        if x0>x1 or y0>y1: continue
        X,Y=np.meshgrid(np.arange(x0,x1+1)+.5,np.arange(y0,y1+1)+.5); a,b,d=q; den=(b[1]-d[1])*(a[0]-d[0])+(d[0]-b[0])*(a[1]-d[1])
        if abs(den)<1e-9: continue
        u=((b[1]-d[1])*(X-d[0])+(d[0]-b[0])*(Y-d[1]))/den; w=((d[1]-a[1])*(X-d[0])+(a[0]-d[0])*(Y-d[1]))/den; r=1-u-w; Z=u*a[2]+w*b[2]+r*d[2]; s=(u>=-1e-3)&(w>=-1e-3)&(r>=-1e-3); D=deep[y0:y1+1,x0:x1+1]; s&=Z<D; D[s]=Z[s]; img[y0:y1+1,x0:x1+1][s]=c
    return Image.fromarray(img.astype('uint8'))
