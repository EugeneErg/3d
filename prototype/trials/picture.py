import numpy as np
from PIL import Image,ImageDraw,ImageFont
def load(f):
    L=open(f).read().split('\n'); n,q=map(int,L[0].split()); P=np.array([l.split() for l in L[1:n+1]],float); E=np.array([l.split() for l in L[n+1:n+q+1]],float); return P,E[:,:4].astype(int),E[:,4].astype(int),E[:,5],E[:,6]
def draw(f,col,W=300,H=420,cen=(0,.05,0),scale=2400,turn=.6,tilt=-.3,ball=None,strain=False,floor=None,bg=(236,238,241)):
    P,T,C,D,EP=load(f); ct,st,cp,sp=np.cos(turn),np.sin(turn),np.cos(tilt),np.sin(tilt)
    def cam(p):
        p=np.asarray(p,float)-np.array(cen); x=p[...,0]*ct+p[...,2]*st; z=-p[...,0]*st+p[...,2]*ct; y=p[...,1]*cp-z*(-sp)*-1; d=z*cp+p[...,1]*sp; return np.stack([W/2+x*scale,H/2-(p[...,1]*cp+(-z)*sp*-1*-1)*scale if False else H/2-(p[...,1]*cp-z*-sp*-1)*scale, d],-1)
    img=np.empty((H,W,3)); img[:]=bg; zb=np.full((H,W),1e9); light=np.array([-.45,.8,-.4]); light/=np.linalg.norm(light)
    rng=np.random.default_rng(2); hue={}
    faces={}
    for e,(t,c) in enumerate(zip(T,C)):
        for k,(a,b,d) in enumerate(((1,2,3),(0,3,2),(0,1,3),(0,2,1))):
            key=(c,)+tuple(sorted((t[a],t[b],t[d]))) if c>=0 else (e,-1,k); 
            faces[key]=None if key in faces else (t[a],t[b],t[d],c,e)
    tris=[v for v in faces.values() if v]; A=[];K=[]
    for a,b,d,c,e in tris:
        p=P[[a,b,d]]; 
        if c<0:
            m=P[T[e]].mean(0); 
            if np.ptp(P[T[e]],0).max()>.06: continue
            p=m+(p-m)*.55
        n=np.cross(p[1]-p[0],p[2]-p[0]); l=np.linalg.norm(n); 
        if l==0: continue
        n/=l; 
        if c not in hue: hue[c]=1 if c<0 else rng.uniform(.8,1.12)
        s=.38+.62*max(0,n@light); cc=np.array(col)*hue[c]*(.8 if c<0 else 1); A.append(cam(p)); K.append(np.clip(cc*s*1.15,0,255))
    for p,k in zip(A,K):
        x0,x1=int(max(0,p[:,0].min())),int(min(W-1,p[:,0].max()+1)); y0,y1=int(max(0,p[:,1].min())),int(min(H-1,p[:,1].max()+1))
        if x0>x1 or y0>y1: continue
        X,Y=np.meshgrid(np.arange(x0,x1+1)+.5,np.arange(y0,y1+1)+.5); (ax,ay,az),(bx,by,bz),(cx,cy,cz)=p; den=(by-cy)*(ax-cx)+(cx-bx)*(ay-cy)
        if abs(den)<1e-9: continue
        u=((by-cy)*(X-cx)+(cx-bx)*(Y-cy))/den; v=((cy-ay)*(X-cx)+(ax-cx)*(Y-cy))/den; w=1-u-v; z=u*az+v*bz+w*cz; s=(u>=-1e-3)&(v>=-1e-3)&(w>=-1e-3); Z=zb[y0:y1+1,x0:x1+1]; s&=z<Z; Z[s]=z[s]; img[y0:y1+1,x0:x1+1][s]=k
    return Image.fromarray(img.astype('uint8'))
