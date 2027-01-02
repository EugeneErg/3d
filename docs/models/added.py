# Сколько воды тащит с собой кубик, что трогается с места: мерка для проверки «плотность». Запуск: python3 docs/models/added.py 10 6 2 1.5 2 3 (сантиметры: сторона бака, глубина, половины кубика, высота середины).
# присоединённая масса бруска в баке: потенциальное течение, дно и бока – стенки, верх воды – давление 0. Сначала «толчок»: находим импульс давления.
import numpy as np, sys
from scipy.sparse import coo_matrix
from scipy.sparse.linalg import cg
def run(n,L,H,half,yc):   # n ячеек на см; бак L×H×L см; брусок половинами half, центр на высоте yc; четверть по симметрии
    X=int(round(L/2*n));Y=int(round(H*n)); hx,hy,hz=[int(round(v*n)) for v in half]; y0=int(round((yc-half[1])*n)); y1=y0+2*hy
    body=np.zeros((X,Y,X),bool); body[:hx,y0:y1,:hz]=1
    idx=-np.ones((X,Y,X),int); w=~body; N=w.sum(); idx[w]=np.arange(N)
    d=np.zeros(N); b=np.zeros(N); I=[];J=[]
    for a in range(3):
        s0=[slice(None)]*3;s1=[slice(None)]*3;s0[a]=slice(None,-1);s1[a]=slice(1,None)
        A=idx[tuple(s0)].ravel();B=idx[tuple(s1)].ravel();m=(A>=0)&(B>=0);I+=[A[m],B[m]];J+=[B[m],A[m]];np.add.at(d,A[m],1);np.add.at(d,B[m],1)
        if a==1:
            m=(A>=0)&(B<0); b[A[m]]-=1   # брусок сверху едет вверх со скоростью 1: забирает место? вода под ним подтягивается
            m=(A<0)&(B>=0); b[B[m]]+=1
    d[idx[:,-1,:].ravel()]+=2 # поверхность: φ=0 на полклетки выше
    I=np.concatenate(I);J=np.concatenate(J);M=coo_matrix((np.r_[-np.ones(len(I)),d],(np.r_[I,np.arange(N)],np.r_[J,np.arange(N)])),shape=(N,N)).tocsr()
    p,_=cg(M,b,rtol=1e-8,maxiter=20000)
    top=p[idx[:hx,y1,:hz]].sum();bot=p[idx[:hx,y0-1,:hz]].sum()
    return (top-bot)/(hx*hz*2*hy)   # доля вытесненной массы (шаг сетки сокращается)
L,H,hx,hy,hz,yc=map(float,sys.argv[1:7])
for n in (2,4,6,8): print(n,"на см:",round(run(n,L,H,(hx,hy,hz),yc),3),flush=True)
