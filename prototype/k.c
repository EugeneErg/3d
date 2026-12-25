#define MAX 7000
#define BN 34
#define NP 340000
#define E __attribute__((visibility("default")))
typedef double D; typedef unsigned char U8;
E D X[MAX*3],Ve[MAX*3],A[MAX*3],X0[MAX*3],Gr[MAX*3],Al[MAX],M[MAX],Vir[MAX],Uh[MAX],DP[MAX*3],Sg[MAX],BR[MAX*BN],Sm[MAX*5];
E U8 Ty[MAX],Liq[MAX],Bc[MAX],Sp[MAX]; E int BP[MAX*BN],PJ[NP*3],PB[NP]; E float Nb[MAX],Te[MAX],Pr[MAX],Pa[MAX];
E D EPSf[256],KBf[16],DLf[16],MELTf[16]; E int RX[64]; E D R[8];
static int head[46656],nx[MAX]; static D J5[NP][5]; static int JI[NP][2];
#define SQ __builtin_sqrt
#define mn __builtin_fmin
#define mx __builtin_fmax
static unsigned long long rs=88172645463325252ull; static inline D rnd(){rs^=rs<<13;rs^=rs>>7;rs^=rs<<17;return (D)(rs>>11)*(1.0/9007199254740992.0);}
#define MET 3
#define PIN 4
#define GAS(t) (t==7||t==8)
static inline D reach(int t,D l){return mn(DLf[t],1.97-l);}
static inline int bond(int i,int j){if(i<j){int t=i;i=j;j=t;}for(int a=i*BN,e=a+Bc[i];a<e;a++)if(BP[a]==j&&BR[a]!=0)return a;return -1;}
E void list(int np){for(int q=0;q<np;q+=3)PB[q/3]=bond(PJ[q],PJ[q+1]);}
E int near(int n,D cw){for(int i=0;i<46656;i++)head[i]=-1;D w=1/cw,r2m=cw*cw;int np=0;
#define CE(v) ({int c=(int)__builtin_floor((v)*w)+18;c<0?0:c>35?35:c;})
 for(int i=0;i<n;i++){int a=CE(X[i*3]),b=CE(X[i*3+1]),c=CE(X[i*3+2]);D x=X[i*3],y=X[i*3+1],z=X[i*3+2];
  for(int k=c?c-1:0;k<=c+1&&k<36;k++)for(int v=b?b-1:0;v<=b+1&&v<36;v++)for(int u=a?a-1:0;u<=a+1&&u<36;u++)for(int j=head[u+36*(v+36*k)];j>=0;j=nx[j]){D p=X[j*3]-x,q=X[j*3+1]-y,s=X[j*3+2]-z;if(p*p+q*q+s*s<r2m&&np<NP*3-3){PJ[np]=i;PJ[np+1]=j;PJ[np+2]=0;np+=3;}}
  int e=a+36*(b+36*c);nx[i]=head[e];head[e]=i;}
 return np;}
E void force(int np){D Ep=0;int sn=0;for(int q=0,l=0;q<np;q+=3,l++){int i=PJ[q],j=PJ[q+1],a=i*3,b=j*3;D dx=X[a]-X[b],dy=X[a+1]-X[b+1],dz=X[a+2]-X[b+2],r2=dx*dx+dy*dy+dz*dz;int s=PB[l];
  if(r2>=4){if(s>=0&&BR[s]!=0){if(BR[s]>0)sn++;BR[s]=0;PB[l]=-1;}continue;}
  int ti=Ty[i],tj=Ty[j],on=ti==tj&&((s>=0&&BR[s]!=0)||Liq[i]||Liq[j]||ti==MET);D x=1/(r2<.7?.7:r2),h=.5*(Al[i]+Al[j]),e=(on||ti!=tj?EPSf[ti*16+tj]:16)*h,w=4*x-1;if(!on){if(x<=.75)continue;Ep+=e;}
  D f=2*e*x*x*w*(12*x-9);Ep+=e*(x-1)*w*w;if(r2<.7)Ep+=f*(.7-r2)/2;
  if(s>=0&&BR[s]>0){D r=SQ(r2),Q=reach(ti,BR[s]),u=r-BR[s];if(u>Q){BR[s]=-1;sn++;D g=KBf[ti]*h*(u*u-Q*Q)/4;Uh[i]+=g;Uh[j]+=g;}else{f-=KBf[ti]*h*u/r;Ep+=KBf[ti]*h*(u*u-Q*Q)/2;}}
  D fx=f*dx,fy=f*dy,fz=f*dz;A[a]+=fx;A[a+1]+=fy;A[a+2]+=fz;A[b]-=fx;A[b+1]-=fy;A[b+2]-=fz;D v=f*r2;Vir[i]+=v;Vir[j]+=v;}
 R[0]=Ep;R[1]=sn;}
E int rub(int n,int np,D dt,D GA,D KAP,D CV,D IGN){for(int i=0;i<n*3;i++)DP[i]=0;for(int i=0;i<n;i++)Sg[i]=0;int nq=0,nr=0;
 for(int q=0,l=0;q<np;q+=3,l++){int i=PJ[q],j=PJ[q+1],a=i*3,b=j*3;D x=X[a]-X[b],y=X[a+1]-X[b+1],z=X[a+2]-X[b+2],r2=x*x+y*y+z*z;int ti=Ty[i],tj=Ty[j];if(r2>2.9||(ti!=tj&&r2>1.3334))continue;int s=PB[l];int bd=s>=0&&BR[s]>0;D w=bd||ti!=tj?1:1-r2/2.9,r=SQ(r2),h=.5*(Al[i]+Al[j]);x/=r;y/=r;z/=r;
  D f=KAP*dt*h*w*(Uh[i]-Uh[j])/CV;Uh[i]-=f;Uh[j]+=f;D H=CV*MELTf[ti];
  if(bd&&(Uh[i]>H||Uh[j]>H)&&Uh[i]+Uh[j]>1.5*H){D Q=reach(ti,BR[s]),u=r-BR[s],e=KBf[ti]*h*(Q*Q-u*u)/2,p=mx(0,Uh[i]),k=p/(p+mx(0,Uh[j]));Uh[i]-=e*k;Uh[j]-=e*(1-k);BR[s]=-1;Liq[i]=Liq[j]=1;}
  if(((ti==6&&tj==7)||(ti==7&&tj==6))&&mx(Uh[i],Uh[j])>CV*IGN){if(nr<64){RX[nr++]=i;RX[nr++]=j;}continue;}
  D vr=(Ve[a]-Ve[b])*x+(Ve[a+1]-Ve[b+1])*y+(Ve[a+2]-Ve[b+2])*z,g=GA*mn(M[i],M[j])*(ti!=tj?3:Liq[i]&&Liq[j]?w*.25:w)*h*dt;
  D*o=J5[nq];o[0]=g;o[1]=x;o[2]=y;o[3]=z;o[4]=vr;JI[nq][0]=i;JI[nq][1]=j;nq++;Sg[i]+=g/M[i];Sg[j]+=g/M[j];}
 for(int q=0;q<nq;q++){D*o=J5[q];int i=JI[q][0],j=JI[q][1],a=i*3,b=j*3;D g=o[0]*mn(1,.8/mx(mx(Sg[i],Sg[j]),1e-9)),J=-g*o[4];if(Liq[i]||Liq[j]){D T=(Uh[i]+Uh[j])/2/CV;if(T>.02)J+=SQ(24*g*T)*(rnd()-.5);}o[0]=J;D fx=J*o[1],fy=J*o[2],fz=J*o[3];DP[a]+=fx;DP[a+1]+=fy;DP[a+2]+=fz;DP[b]-=fx;DP[b+1]-=fy;DP[b+2]-=fz;}
 for(int q=0;q<nq;q++){D*o=J5[q];int i=JI[q][0],j=JI[q][1],a=i*3,b=j*3;D W=o[0]*(o[4]+(DP[a]*o[1]+DP[a+1]*o[2]+DP[a+2]*o[3])*.5/M[i]-(DP[b]*o[1]+DP[b+1]*o[2]+DP[b+2]*o[3])*.5/M[j]);Uh[i]-=W/2;Uh[j]-=W/2;}
 for(int i=0;i<n;i++){D m=1/M[i];Ve[i*3]+=DP[i*3]*m;Ve[i*3+1]+=DP[i*3+1]*m;Ve[i*3+2]+=DP[i*3+2]*m;}
 return nr;}
/* взаимное притяжение всех частиц */
static float fx[MAX+4],fy[MAX+4],fz[MAX+4],fm[MAX+4];
E D pullall(int n,D GN){for(int i=0;i<n;i++){fx[i]=X[i*3]-X[0];fy[i]=X[i*3+1]-X[1];fz[i]=X[i*3+2]-X[2];fm[i]=M[i];}D Eg=0;for(int a=0;a<n;a++){float x=fx[a],y=fy[a],z=fz[a],gx=0,gy=0,gz=0,e=0;for(int b=0;b<n;b++){float dx=fx[b]-x,dy=fy[b]-y,dz=fz[b]-z,q=1/__builtin_sqrtf(dx*dx+dy*dy+dz*dz+.05f),k=q*q*q*fm[b];gx+=k*dx;gy+=k*dy;gz+=k*dz;e+=q*fm[b];}Gr[a*3]+=gx*GN;Gr[a*3+1]+=gy*GN;Gr[a*3+2]+=gz*GN;Eg-=.5*GN*M[a]*(e-M[a]/SQ(.05));}return Eg;}
E void m1(int np){for(int q=0;q<np;q+=3){int i=PJ[q],j=PJ[q+1];D x=X[i*3]-X[j*3],y=X[i*3+1]-X[j*3+1],z=X[i*3+2]-X[j*3+2],r=x*x+y*y+z*z;if(r>=4)continue;D*a=Sm+i*5,*b=Sm+j*5;for(int s=0;s<3;s++){a[s]+=Ve[j*3+s]*M[j];b[s]+=Ve[i*3+s]*M[i];}a[3]+=M[j];b[3]+=M[i];if(r<2.1){Nb[i]++;Nb[j]++;}}}
E void m2(int np){for(int q=0;q<np;q+=3){int a=PJ[q],b=PJ[q+1];Sm[a*5]+=Te[b];Sm[a*5+1]++;Sm[b*5]+=Te[a];Sm[b*5+1]++;Sm[a*5+2]+=Pr[b]-Pa[b];Sm[b*5+2]+=Pr[a]-Pa[a];}}
E void *memset(void*d,int c,unsigned long n){char*p=d;while(n--)*p++=c;return d;}
E void *memcpy(void*d,const void*s,unsigned long n){char*p=d;const char*q=s;while(n--)*p++=*q++;return d;}
E void splat(float*fl,U8*seen,int*hot,int SG,D KRS,D a,D b,D c,D G,D T,D P,D vx,D vy,D vz,D q){int i0=(int)__builtin_ceil(a-KRS),i1=(int)__builtin_floor(a+KRS),j0=(int)__builtin_ceil(b-KRS),j1=(int)__builtin_floor(b+KRS),k0=(int)__builtin_ceil(c-KRS),k1=(int)__builtin_floor(c+KRS);D r2=1/(KRS*KRS);int nh=(int)R[2];float at[7]={1,T,P,vx,vy,vz,q};
 for(int k=k0;k<=k1;k++)for(int j=j0;j<=j1;j++){D d=((k-c)*(k-c)+(j-b)*(j-b))*r2;if(d>=1)continue;for(int i=i0;i<=i1;i++){D u=1-d-(i-a)*(i-a)*r2;if(u<=0)continue;float w=u*u*u*G;int e=i+SG*(j+SG*k);if(!seen[e]){seen[e]=1;hot[nh++]=e;}float*f=fl+e*7;for(int s=0;s<7;s++)f[s]+=w*at[s];}}R[2]=nh;}
E float FL[7000000]; E U8 SE[1000000]; E int HO[600000];
E void spl(int SG,D KRS,D a,D b,D c,D G,D T,D P,D vx,D vy,D vz,D q){splat(FL,SE,HO,SG,KRS,a,b,c,G,T,P,vx,vy,vz,q);}
