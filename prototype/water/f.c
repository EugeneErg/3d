#include <wasm_simd128.h>
// Несжимаемая вода: частицы несут скорость (APIC), сетка MAC делает поле скоростей бездивергентным. Тела входят в то же давление (плотность в гранях).
#define E __attribute__((visibility("default")))
#define MP 140000
#define SX 66
#define SY 50
#define SZ 50
#define NC (SX*SY*SZ)
#define MB 10
typedef float F;
#define SQ __builtin_sqrtf
#define AB __builtin_fabsf
#define FL(x) ((int)(x))
static inline F mn(F a,F b){return a<b?a:b;} static inline F mx(F a,F b){return a>b?a:b;}
static inline F cl(F x,F a,F b){return x<a?a:x>b?b:x;}
E F px[MP*3]; E F OUT[MP*4]; static F pv[MP*3],pc[MP*9],fo[MP]; static F tx[MP*3],tv[MP*3],tc[MP*9],tf[MP]; static int cs[NC+1],ci[MP];
static F T2[3][NC*2+8];static F G[3][NC],W[3][NC],S[3][NC],B[3][NC],q[NC],dv[NC],rh[NC],Gi[3][NC]; static unsigned char ty[NC]; static int fl[NC]; static signed char own[NC];
E int NX=32,NY=24,NZ=20; E F H=.05f; E F GV[3]={0,-9.81f,0}; E F hand[8]; /* x y z vx vy vz r on */ E F ST[16];
E int nb=0; E F BD[MB*24]; /* type,hx,hy,hz, x,y,z, R9, v3, w3, rho, - , */
static int np=0; static F r0=8; static unsigned rs=1234567; static F rnd(){rs^=rs<<13;rs^=rs>>17;rs^=rs<<5;return (rs&0xffffff)/16777216.f;}
#define I(i,j,k) ((i)+SX*((j)+SY*(k)))
E int count(){return np;}
E void reset(int nx,int ny,int nz,F h){NX=nx;NY=ny;NZ=nz;H=h;np=0;nb=0;for(int i=0;i<NC;i++)q[i]=0;hand[7]=0;}
E void fill(F ax,F ay,F az,F bx,F by,F bz,F vx,F vy,F vz){F s=H*.5f;int a=(int)((bx-ax)/s+.01f),b=(int)((by-ay)/s+.01f),c=(int)((bz-az)/s+.01f);for(int k=0;k<c;k++)for(int j=0;j<b;j++)for(int i=0;i<a;i++){if(np>=MP)return;int e=np*3;px[e]=ax+(i+.25f+.5f*rnd())*s;px[e+1]=ay+(j+.25f+.5f*rnd())*s;px[e+2]=az+(k+.25f+.5f*rnd())*s;pv[e]=vx;pv[e+1]=vy;pv[e+2]=vz;for(int d=0;d<9;d++)pc[np*9+d]=0;fo[np]=0;np++;}}
E void ball(F x,F y,F z,F r,F vx,F vy,F vz){F s=H*.5f;int m=(int)(r/s)+1;for(int k=-m;k<=m;k++)for(int j=-m;j<=m;j++)for(int i=-m;i<=m;i++){F a=(i+.5f*rnd())*s,b=(j+.5f*rnd())*s,c=(k+.5f*rnd())*s;if(a*a+b*b+c*c>r*r||np>=MP)continue;F X=x+a,Y=y+b,Z=z+c;if(X<.01f||Y<.01f||Z<.01f||X>NX*H-.01f||Y>NY*H-.01f||Z>NZ*H-.01f)continue;int e=np*3;px[e]=X;px[e+1]=Y;px[e+2]=Z;pv[e]=vx;pv[e+1]=vy;pv[e+2]=vz;for(int d=0;d<9;d++)pc[np*9+d]=0;fo[np]=0;np++;}}
E int ORD[MP]; E void pickOnly(int m,int u){for(int i=0;i<m;i++){int p=ORD[i];for(int d=0;d<3;d++){tx[i*3+d]=px[p*3+d];tv[i*3+d]=pv[p*3+d];}for(int d=0;d<9;d++)tc[i*9+d]=pc[p*9+d];tf[i]=fo[p];}np=m;for(int p=0;p<m*3;p++){px[p]=tx[p];pv[p]=tv[p];}for(int p=0;p<m*9;p++)pc[p]=tc[p];for(int p=0;p<m;p++)fo[p]=tf[p];}
E void drain(int m){np=np>m?m:np;}
// расстояние до тела и нормаль
static F sdf(F*b,F x,F y,F z,F*n){F dx=x-b[4],dy=y-b[5],dz=z-b[6];if(b[0]==0){F l=SQ(dx*dx+dy*dy+dz*dz)+1e-9f;if(n){n[0]=dx/l;n[1]=dy/l;n[2]=dz/l;}return l-b[1];}
 F*R=b+7;F l[3]={R[0]*dx+R[3]*dy+R[6]*dz,R[1]*dx+R[4]*dy+R[7]*dz,R[2]*dx+R[5]*dy+R[8]*dz},d[3],m[3]={0,0,0};int in=1,a=0;F best=-1e9f,o=0;for(int c=0;c<3;c++){d[c]=AB(l[c])-b[1+c];if(d[c]>0){in=0;o+=d[c]*d[c];}if(d[c]>best){best=d[c];a=c;}}
 F r;if(in){r=best;m[a]=l[a]>0?1:-1;}else{r=SQ(o);for(int c=0;c<3;c++)if(d[c]>0)m[c]=(l[c]>0?d[c]:-d[c])/r;}
 if(n){for(int c=0;c<3;c++)n[c]=R[c*3]*m[0]+R[c*3+1]*m[1]+R[c*3+2]*m[2];}return r;}
E int addBody(F t,F hx,F hy,F hz,F x,F y,F z,F rho,F spin){if(nb>=MB)return 0;F*b=BD+nb*24;for(int i=0;i<24;i++)b[i]=0;b[0]=t;b[1]=hx;b[2]=hy;b[3]=hz;b[4]=x;b[5]=y;b[6]=z;b[7]=b[11]=b[15]=1;b[19]=spin;b[20]=spin*.7f;b[22]=rho;nb++;return nb;}
static F mass(F*b){return b[22]*(b[0]==0?4.18879f*b[1]*b[1]*b[1]:8*b[1]*b[2]*b[3]);}
static void iinv(F*b,F*t,F*o){F m=mass(b),*R=b+7,i[3];if(b[0]==0)i[0]=i[1]=i[2]=.4f*m*b[1]*b[1];else{i[0]=m/3*(b[2]*b[2]+b[3]*b[3]);i[1]=m/3*(b[1]*b[1]+b[3]*b[3]);i[2]=m/3*(b[1]*b[1]+b[2]*b[2]);}F l[3];for(int c=0;c<3;c++)l[c]=(R[c]*t[0]+R[3+c]*t[1]+R[6+c]*t[2])/i[c];for(int c=0;c<3;c++)o[c]=R[c*3]*l[0]+R[c*3+1]*l[1]+R[c*3+2]*l[2];}
static void imp(F*b,F*p,F*J){F m=mass(b),r[3]={p[0]-b[4],p[1]-b[5],p[2]-b[6]},t[3]={r[1]*J[2]-r[2]*J[1],r[2]*J[0]-r[0]*J[2],r[0]*J[1]-r[1]*J[0]},w[3];iinv(b,t,w);for(int c=0;c<3;c++){b[16+c]+=J[c]/m;b[19+c]+=w[c];}}
static void vat(F*b,F*p,F*v){F r[3]={p[0]-b[4],p[1]-b[5],p[2]-b[6]};v[0]=b[16]+b[20]*r[2]-b[21]*r[1];v[1]=b[17]+b[21]*r[0]-b[19]*r[2];v[2]=b[18]+b[19]*r[1]-b[20]*r[0];}
static F eff(F*b,F*p,F*n){F r[3]={p[0]-b[4],p[1]-b[5],p[2]-b[6]},t[3]={r[1]*n[2]-r[2]*n[1],r[2]*n[0]-r[0]*n[2],r[0]*n[1]-r[1]*n[0]},w[3];iinv(b,t,w);return 1/mass(b)+t[0]*w[0]+t[1]*w[1]+t[2]*w[2];}
static void hit(F*a,F*b,F*p,F*n,F d){F va[3],vb[3]={0,0,0};vat(a,p,va);if(b)vat(b,p,vb);F u[3]={va[0]-vb[0],va[1]-vb[1],va[2]-vb[2]},vn=u[0]*n[0]+u[1]*n[1]+u[2]*n[2];F ia=1/mass(a),ib=b?1/mass(b):0,s=d*.5f/(ia+ib);for(int c=0;c<3;c++){a[4+c]+=n[c]*s*ia;if(b)b[4+c]-=n[c]*s*ib;}
 if(vn<0){F e=vn<-.5f?.25f:0,j=-(1+e)*vn/(eff(a,p,n)+(b?eff(b,p,n):0)),t[3],l=0;for(int c=0;c<3;c++){t[c]=u[c]-vn*n[c];l+=t[c]*t[c];}l=SQ(l)+1e-6f;F f=mn(.35f*j,l/(eff(a,p,n)+(b?eff(b,p,n):0))),J[3],K[3];for(int c=0;c<3;c++){J[c]=j*n[c]-f*t[c]/l;K[c]=-J[c];}imp(a,p,J);if(b)imp(b,p,K);}}
static int pts(F*b,F*o){if(b[0]==0)return 0;int k=0;F*R=b+7;for(int i=-1;i<=1;i++)for(int j=-1;j<=1;j++)for(int l=-1;l<=1;l++){if(!i&&!j&&!l)continue;F a=i*b[1],c=j*b[2],d=l*b[3];for(int e=0;e<3;e++)o[k*3+e]=b[4+e]+R[e*3]*a+R[e*3+1]*c+R[e*3+2]*d;k++;}return k;}
static void bodies(F dt){F L[3]={NX*H,NY*H,NZ*H};for(int a=0;a<nb;a++){F*b=BD+a*24;for(int c=0;c<3;c++)b[4+c]+=b[16+c]*dt;F w=SQ(b[19]*b[19]+b[20]*b[20]+b[21]*b[21]);if(w>1e-5f){F t=w*dt,k[3]={b[19]/w,b[20]/w,b[21]/w},s=t-t*t*t/6,c=1-t*t/2+t*t*t*t/24;for(int e=0;e<3;e++){F v[3]={b[7+e],b[10+e],b[13+e]},d=(k[0]*v[0]+k[1]*v[1]+k[2]*v[2])*(1-c);b[7+e]=v[0]*c+(k[1]*v[2]-k[2]*v[1])*s+k[0]*d;b[10+e]=v[1]*c+(k[2]*v[0]-k[0]*v[2])*s+k[1]*d;b[13+e]=v[2]*c+(k[0]*v[1]-k[1]*v[0])*s+k[2]*d;}
  F*R=b+7;/* ортонормировка столбцов */F l=0;for(int e=0;e<3;e++)l+=R[e*3]*R[e*3];l=1/SQ(l);for(int e=0;e<3;e++)R[e*3]*=l;F d=0;for(int e=0;e<3;e++)d+=R[e*3]*R[e*3+1];l=0;for(int e=0;e<3;e++){R[e*3+1]-=d*R[e*3];l+=R[e*3+1]*R[e*3+1];}l=1/SQ(l);for(int e=0;e<3;e++)R[e*3+1]*=l;R[2]=R[3]*R[7]-R[6]*R[4];R[5]=R[6]*R[1]-R[0]*R[7];R[8]=R[0]*R[4]-R[3]*R[1];}}
 for(int it=0;it<3;it++)for(int a=0;a<nb;a++){F*b=BD+a*24,P[26*3];int m=pts(b,P);if(b[0]==0)for(int c=0;c<3;c++)for(int s=0;s<2;s++){F d=b[1]-(s?L[c]-b[4+c]:b[4+c]);if(d>0){F n[3]={0,0,0},p[3]={b[4],b[5],b[6]};n[c]=s?-1:1;p[c]=s?L[c]:0;hit(b,0,p,n,d);}}
  for(int e=0;e<m;e++)for(int c=0;c<3;c++)for(int s=0;s<2;s++){F d=s?P[e*3+c]-L[c]:-P[e*3+c];if(d>0){F n[3]={0,0,0};n[c]=s?-1:1;hit(b,0,P+e*3,n,d/2);}}
  for(int o=0;o<nb;o++)if(o!=a){F*g=BD+o*24,n[3];if(b[0]==0){F d=sdf(g,b[4],b[5],b[6],n)-b[1];if(d<0&&(g[0]!=0||o>a)){F p[3]={b[4]-n[0]*b[1],b[5]-n[1]*b[1],b[6]-n[2]*b[1]};hit(b,g,p,n,-d);}}else for(int e=0;e<m;e++){F d=sdf(g,P[e*3],P[e*3+1],P[e*3+2],n);if(d<0)hit(b,g,P+e*3,n,-d/2);}}}}
static inline void loc(int c,F*p,int*i,F*f){F iH=1/H;int M[3]={NX,NY,NZ};for(int a=0;a<3;a++){F x=p[a]*iH-(a==c?0:.5f);F hi=(a==c?M[a]:M[a]-1)-.0001f;x=cl(x,0,hi);i[a]=FL(x);f[a]=x-i[a];}}
E void sorti(){int n=NC;F iH=1/H;for(int i=0;i<=n;i++)cs[i]=0;for(int p=0;p<np;p++){int c=I(FL(cl(px[p*3]*iH,0,NX-1)),FL(cl(px[p*3+1]*iH,0,NY-1)),FL(cl(px[p*3+2]*iH,0,NZ-1)));ci[p]=c;cs[c+1]++;}for(int i=0;i<n;i++)cs[i+1]+=cs[i];
 for(int p=0;p<np;p++){int o=cs[ci[p]]++;for(int d=0;d<3;d++){tx[o*3+d]=px[p*3+d];tv[o*3+d]=pv[p*3+d];}for(int d=0;d<9;d++)tc[o*9+d]=pc[p*9+d];tf[o]=fo[p];}
 for(int p=0;p<np*3;p++){px[p]=tx[p];pv[p]=tv[p];}for(int p=0;p<np*9;p++)pc[p]=tc[p];for(int p=0;p<np;p++)fo[p]=tf[p];}
E void step(F dt,F flip,int iters){F iH=1/H,L[3]={NX*H,NY*H,NZ*H},ep=H*.02f;
 bodies(dt);for(int a=0;a<nb;a++)for(int c=0;c<3;c++)BD[a*24+16+c]+=GV[c]*dt;
 // частицы летят по найденному полю; стены и тела их не пускают
 for(int p=0;p<np;p++){F*x=px+p*3,*v=pv+p*3;for(int c=0;c<3;c++){x[c]+=v[c]*dt;v[c]+=GV[c]*dt;}
  for(int b=0;b<nb;b++){F*B0=BD+b*24,n[3];F r=B0[0]==0?B0[1]:B0[1]+B0[2]+B0[3];if(AB(x[0]-B0[4])>r||AB(x[1]-B0[5])>r||AB(x[2]-B0[6])>r)continue;F d=sdf(B0,x[0],x[1],x[2],n);if(d<0){F w[3];vat(B0,x,w);F u=(v[0]-w[0])*n[0]+(v[1]-w[1])*n[1]+(v[2]-w[2])*n[2];for(int c=0;c<3;c++){x[c]-=d*n[c];if(u<0)v[c]-=u*n[c];}}}
  for(int c=0;c<3;c++){if(x[c]<ep){x[c]=ep;if(v[c]<0)v[c]=0;}if(x[c]>L[c]-ep){x[c]=L[c]-ep;if(v[c]>0)v[c]=0;}}}
 int K=I(0,0,NZ+1);for(int c=0;c<3;c++)for(int i=0;i<K;i++)S[c][i]=0;for(int i=0;i<K;i++){rh[i]=0;ty[i]=0;}
 static const int O[8]={0,1,SX,SX+1,SX*SY,SX*SY+1,SX*SY+SX,SX*SY+SX+1};
 for(int c=0;c<3;c++)for(int i=0;i<K*2;i++)T2[c][i]=0;const F hx=NX-.0001f,hy=NY-.0001f,hz=NZ-.0001f;
 for(int p=0;p<np;p++){F*x=px+p*3,*v=pv+p*3;F X0=x[0]*iH,Y0=x[1]*iH,Z0=x[2]*iH;for(int c=0;c<3;c++){F a=c==0?mn(X0,hx):cl(X0-.5f,0,hx-1),b=c==1?mn(Y0,hy):cl(Y0-.5f,0,hy-1),d=c==2?mn(Z0,hz):cl(Z0-.5f,0,hz-1);int i=FL(a),j=FL(b),k=FL(d);a-=i;b-=j;d-=k;F*C=pc+p*9+c*3,b0=v[c]-H*(C[0]*a+C[1]*b+C[2]*d),cx=H*C[0],cy=H*C[1],cz=H*C[2];F*o=T2[c]+2*I(i,j,k);
   v128_t wx=wasm_f32x4_make(1-a,1-a,a,a),val=wasm_f32x4_make(b0,1,b0+cx,1),dy=wasm_f32x4_make(cy,0,cy,0),dz=wasm_f32x4_make(cz,0,cz,0);
   #define AD(O,wt,V) wasm_v128_store(o+O,wasm_f32x4_add(wasm_v128_load(o+O),wasm_f32x4_mul(wasm_f32x4_mul(wx,wasm_f32x4_splat(wt)),V)))
   v128_t vy=wasm_f32x4_add(val,dy);AD(0,(1-b)*(1-d),val);AD(2*SX,b*(1-d),vy);AD(2*SX*SY,(1-b)*d,wasm_f32x4_add(val,dz));AD(2*SX*(SY+1),b*d,wasm_f32x4_add(vy,dz));}
  F a=cl(x[0]*iH-.5f,0,NX-1.001f),b=cl(x[1]*iH-.5f,0,NY-1.001f),d=cl(x[2]*iH-.5f,0,NZ-1.001f);int i=FL(a),j=FL(b),k=FL(d);a-=i;b-=j;d-=k;int o=I(i,j,k);for(int m=0;m<8;m++)rh[o+O[m]]+=((m&1)?a:1-a)*((m>>1&1)?b:1-b)*((m>>2)?d:1-d);
  ty[I(FL(x[0]*iH),FL(x[1]*iH),FL(x[2]*iH))]=1;}
 for(int c=0;c<3;c++)for(int i=0;i<K;i++){F w=T2[c][i*2+1];W[c][i]=w;G[c][i]=w>1e-6f?T2[c][i*2]/w:0;}
 // рука
 if(hand[7]>0){F r=hand[6];for(int c=0;c<3;c++)for(int k=0;k<=NZ;k++)for(int j=0;j<=NY;j++)for(int i=0;i<=NX;i++){int e=I(i,j,k);if(W[c][e]<=0)continue;F x=(i+(c==0?0:.5f))*H-hand[0],y=(j+(c==1?0:.5f))*H-hand[1],z=(k+(c==2?0:.5f))*H-hand[2],d=x*x+y*y+z*z;if(d<r*r){F w=1-d/(r*r);G[c][e]+=(hand[3+c]-G[c][e])*w*.8f;}}}
 for(int c=0;c<3;c++)for(int i=0;i<K;i++){Gi[c][i]=G[c][i];B[c][i]=1;}
 // тела в той же сетке: доля тела в грани, скорость и лёгкость (1/плотность)
 for(int b=0;b<nb;b++){F*b0=BD+b*24,r=(b0[0]==0?b0[1]:SQ(b0[1]*b0[1]+b0[2]*b0[2]+b0[3]*b0[3]))+H;int lo[3],hi[3],M[3]={NX,NY,NZ};for(int a=0;a<3;a++){lo[a]=(int)cl((b0[4+a]-r)*iH,0,M[a]);hi[a]=(int)cl((b0[4+a]+r)*iH+1,0,M[a]);}
  for(int k=lo[2];k<=hi[2];k++)for(int j=lo[1];j<=hi[1];j++)for(int i=lo[0];i<=hi[0];i++){F x=i*H,y=j*H,z=k*H,h=H*.5f;int e=I(i,j,k);if(i<NX&&j<NY&&k<NZ&&sdf(b0,x+h,y+h,z+h,0)<0&&!ty[e])ty[e]=2;for(int c=0;c<3;c++){F p[3]={x+(c==0?0:h),y+(c==1?0:h),z+(c==2?0:h)},f=cl(.5f-sdf(b0,p[0],p[1],p[2],0)*iH,0,1);if(f<=0||f<=S[c][e])continue;F w[3];vat(b0,p,w);F t=W[c][e]>1e-6f?Gi[c][e]:w[c];G[c][e]=t+(w[c]-t)*f;W[c][e]=mx(W[c][e],f);S[c][e]=f;B[c][e]=1/((1-f)+f*b0[22]/1000.f);}}}
 // стенки
 for(int k=0;k<=NZ;k++)for(int j=0;j<=NY;j++){int a=I(0,j,k),b=I(NX,j,k);G[0][a]=G[0][b]=B[0][a]=B[0][b]=0;W[0][a]=W[0][b]=1;}
 for(int k=0;k<=NZ;k++)for(int i=0;i<=NX;i++){int a=I(i,0,k),b=I(i,NY,k);G[1][a]=G[1][b]=B[1][a]=B[1][b]=0;W[1][a]=W[1][b]=1;}
 for(int j=0;j<=NY;j++)for(int i=0;i<=NX;i++){int a=I(i,j,0),b=I(i,j,NZ);G[2][a]=G[2][b]=B[2][a]=B[2][b]=0;W[2][a]=W[2][b]=1;}
 const int X=1,Y=SX,Z=SX*SY;
 // где внутри клетки проходит поверхность: давление обращается в ноль именно там, а не на границе клетки
 {const int st[3]={1,SX,SX*SY};for(int c=0;c<3;c++)for(int k=(c==2);k<NZ;k++)for(int j=(c==1);j<NY;j++)for(int i=(c==0);i<NX;i++){int e=I(i,j,k),o=e-st[c];int a1=ty[e]==1&&!ty[o],a2=ty[o]==1&&!ty[e];if(!a1&&!a2)continue;F in=rh[a1?e:o]/r0-.5f,ou=rh[a1?o:e]/r0-.5f;F t=in<=.02f?.5f:ou>=0?1:in/(in-ou);B[c][e]/=cl(t,.35f,1);}}
 int nf=0,red=0;for(int s=0;s<2;s++){for(int k=0;k<NZ;k++)for(int j=0;j<NY;j++)for(int i=(j+k+s)&1;i<NX;i+=2){int e=I(i,j,k);if(ty[e]){fl[nf++]=e;F d=G[0][e+X]-G[0][e]+G[1][e+Y]-G[1][e]+G[2][e+Z]-G[2][e];
   if(ty[e]==1){F full=r0;F c=rh[e]/full-1;if(c>0)d-=mn(c,.5f)*H/dt*.12f;else if(i&&j&&k&&ty[e-X]==1&&ty[e+X]==1&&ty[e-Y]==1&&ty[e+Y]==1&&ty[e-Z]==1&&ty[e+Z]==1)d-=mx(c,-.3f)*H/dt*.05f;}dv[e]=d;}else q[e]=0;}if(!s)red=nf;}
 // давление: ни в одной ячейке воды не должно прибывать или убывать
 for(int it=0;it<iters;it++){F om=it<2?1.2f:1.86f;for(int a=0;a<nf;a++){int e=fl[a];F b0=B[0][e],b1=B[0][e+X],b2=B[1][e],b3=B[1][e+Y],b4=B[2][e],b5=B[2][e+Z],s=b0+b1+b2+b3+b4+b5;if(s<1e-6f)continue;F n=b0*(e>=X?q[e-X]:0)+b1*q[e+X]+b2*(e>=Y?q[e-Y]:0)+b3*q[e+Y]+b4*(e>=Z?q[e-Z]:0)+b5*q[e+Z];q[e]+=om*((n-dv[e])/s-q[e]);}}
 F res=0;for(int a=0;a<nf;a++){int e=fl[a];F s=B[0][e]+B[0][e+X]+B[1][e]+B[1][e+Y]+B[2][e]+B[2][e+Z];F n=B[0][e]*(e>=X?q[e-X]:0)+B[0][e+X]*q[e+X]+B[1][e]*(e>=Y?q[e-Y]:0)+B[1][e+Y]*q[e+Y]+B[2][e]*(e>=Z?q[e-Z]:0)+B[2][e+Z]*q[e+Z];res=mx(res,AB(n-dv[e]-s*q[e]));}ST[0]=res;
 for(int k=0;k<NZ;k++)for(int j=0;j<NY;j++)for(int i=0;i<NX;i++){int e=I(i,j,k);if(i&&(ty[e]||ty[e-X]))G[0][e]-=B[0][e]*(q[e]-q[e-X]);if(j&&(ty[e]||ty[e-Y]))G[1][e]-=B[1][e]*(q[e]-q[e-Y]);if(k&&(ty[e]||ty[e-Z]))G[2][e]-=B[2][e]*(q[e]-q[e-Z]);}
 // тело движется как целое: берём из поля его импульс и момент
 for(int b=0;b<nb;b++){F*b0=BD+b*24,r=(b0[0]==0?b0[1]:SQ(b0[1]*b0[1]+b0[2]*b0[2]+b0[3]*b0[3]))+H;int lo[3],hi[3],M[3]={NX,NY,NZ};for(int a=0;a<3;a++){lo[a]=(int)cl((b0[4+a]-r)*iH,0,M[a]);hi[a]=(int)cl((b0[4+a]+r)*iH+1,0,M[a]);}F s[3]={0,0,0},v[3]={0,0,0},Lm[3]={0,0,0},A[6]={0,0,0,0,0,0};
  for(int k=lo[2];k<=hi[2];k++)for(int j=lo[1];j<=hi[1];j++)for(int i=lo[0];i<=hi[0];i++){int e=I(i,j,k);F h=H*.5f;for(int c=0;c<3;c++){F p[3]={i*H+(c==0?0:h),j*H+(c==1?0:h),k*H+(c==2?0:h)},f=cl(.5f-sdf(b0,p[0],p[1],p[2],0)*iH,0,1);if(f<=0||B[c][e]==0)continue;F w[3];vat(b0,p,w);F du=G[c][e]-w[c];s[c]+=f;v[c]+=f*du;F x=p[0]-b0[4],y=p[1]-b0[5],z=p[2]-b0[6],g[3]={c==1?-z:c==2?y:0,c==0?z:c==2?-x:0,c==0?-y:c==1?x:0};for(int a=0;a<3;a++)Lm[a]+=f*g[a]*du;A[0]+=f*g[0]*g[0];A[1]+=f*g[1]*g[1];A[2]+=f*g[2]*g[2];A[3]+=f*g[0]*g[1];A[4]+=f*g[0]*g[2];A[5]+=f*g[1]*g[2];}}
  for(int c=0;c<3;c++)if(s[c]>0)b0[16+c]+=v[c]/s[c];F D=A[0]*(A[1]*A[2]-A[5]*A[5])-A[3]*(A[3]*A[2]-A[5]*A[4])+A[4]*(A[3]*A[5]-A[1]*A[4]);if(AB(D)>1e-12f){F c00=A[1]*A[2]-A[5]*A[5],c01=A[4]*A[5]-A[3]*A[2],c02=A[3]*A[5]-A[1]*A[4],c11=A[0]*A[2]-A[4]*A[4],c12=A[3]*A[4]-A[0]*A[5],c22=A[0]*A[1]-A[3]*A[3];b0[19]+=(c00*Lm[0]+c01*Lm[1]+c02*Lm[2])/D;b0[20]+=(c01*Lm[0]+c11*Lm[1]+c12*Lm[2])/D;b0[21]+=(c02*Lm[0]+c12*Lm[1]+c22*Lm[2])/D;}
  for(int k=lo[2];k<=hi[2];k++)for(int j=lo[1];j<=hi[1];j++)for(int i=lo[0];i<=hi[0];i++){int e=I(i,j,k);F h=H*.5f;for(int c=0;c<3;c++){F p[3]={i*H+(c==0?0:h),j*H+(c==1?0:h),k*H+(c==2?0:h)},f=cl(.5f-sdf(b0,p[0],p[1],p[2],0)*iH,0,1);if(f<=0||B[c][e]==0)continue;F w[3];vat(b0,p,w);G[c][e]+=(w[c]-G[c][e])*f;}}}
 // сетка -> частицы, вместе с тем, как скорость меняется вокруг каждой (это и сохраняет вихри)
 for(int c=0;c<3;c++)for(int i=0;i<K;i++){T2[c][i*2]=G[c][i];T2[c][i*2+1]=G[c][i]-Gi[c][i];}
 F vm=0,ke=0,pe=0;for(int p=0;p<np;p++){F*x=px+p*3,*v=pv+p*3,old[3]={v[0],v[1],v[2]};F rel=0;F X0=x[0]*iH,Y0=x[1]*iH,Z0=x[2]*iH;for(int c=0;c<3;c++){F a=c==0?mn(X0,hx):cl(X0-.5f,0,hx-1),b=c==1?mn(Y0,hy):cl(Y0-.5f,0,hy-1),d=c==2?mn(Z0,hz):cl(Z0-.5f,0,hz-1);int i=FL(a),j=FL(b),k=FL(d);a-=i;b-=j;d-=k;F*o=T2[c]+2*I(i,j,k);F*C=pc+p*9+c*3;
   v128_t n0=wasm_v128_load(o),n1=wasm_v128_load(o+2*SX),n2=wasm_v128_load(o+2*SX*SY),n3=wasm_v128_load(o+2*SX*(SY+1));v128_t B1=wasm_f32x4_splat(b),D1=wasm_f32x4_splat(d);
   v128_t l0=wasm_f32x4_add(n0,wasm_f32x4_mul(B1,wasm_f32x4_sub(n1,n0))),l1=wasm_f32x4_add(n2,wasm_f32x4_mul(B1,wasm_f32x4_sub(n3,n2))),m=wasm_f32x4_add(l0,wasm_f32x4_mul(D1,wasm_f32x4_sub(l1,l0)));
   v128_t gy0=wasm_f32x4_sub(n1,n0),gy=wasm_f32x4_add(gy0,wasm_f32x4_mul(D1,wasm_f32x4_sub(wasm_f32x4_sub(n3,n2),gy0))),gz=wasm_f32x4_sub(l1,l0);
   F m0=wasm_f32x4_extract_lane(m,0),m2=wasm_f32x4_extract_lane(m,2),d0=wasm_f32x4_extract_lane(m,1),d2=wasm_f32x4_extract_lane(m,3),y0=wasm_f32x4_extract_lane(gy,0),y2=wasm_f32x4_extract_lane(gy,2),z0=wasm_f32x4_extract_lane(gz,0),z2=wasm_f32x4_extract_lane(gz,2);
   F A0=m0+a*(m2-m0),di=d0+a*(d2-d0);C[0]=(m2-m0)*iH;C[1]=(y0+a*(y2-y0))*iH;C[2]=(z0+a*(z2-z0))*iH;rel+=(A0-old[c])*(A0-old[c]);v[c]=flip*(old[c]+di)+(1-flip)*A0;}
  F s2=v[0]*v[0]+v[1]*v[1]+v[2]*v[2];vm=mx(vm,s2);ke+=s2*.5f;pe-=GV[0]*x[0]+GV[1]*x[1]+GV[2]*x[2];
  // пена: вода смешивается с воздухом там, где её мало вокруг и соседи летят вразнобой
  int e=I(FL(x[0]*iH),FL(x[1]*iH),FL(x[2]*iH));F thin=cl(1.1f-rh[e]/r0,0,1),jig=cl((SQ(rel)-.35f)*.8f,0,1)*cl((s2-1.f)*.4f,0,1);fo[p]+=(jig*(.35f+thin)*7.f-fo[p]*(.8f+1.6f*(1-thin)))*dt;fo[p]=cl(fo[p],0,1);
  F*o=OUT+p*4;o[0]=x[0];o[1]=x[1];o[2]=x[2];o[3]=fo[p]+(rh[e]<r0*.35f?2:0);}
 ST[1]=SQ(vm);ST[2]=ke;ST[3]=pe;ST[4]=nf;F top=0;ST[5]=top;}
E void rest(F r){r0=r;}
E void *memset(void*d,int c,unsigned long n){char*p=d;while(n--)*p++=c;return d;}
E void *memcpy(void*d,const void*s,unsigned long n){char*p=d;const char*q=s;while(n--)*p++=*q++;return d;}
