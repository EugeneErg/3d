/** Shared: how a point of the world lands on the screen, and how far a depth value is. */
const camera = `
uniform vec3 eye,right,up,forward;uniform vec2 spread;uniform float parallel;
const float NEAR=.05,FAR=40.;const float PA=(FAR+NEAR)/(FAR-NEAR),PB=-2.*FAR*NEAR/(FAR-NEAR);
vec4 project(vec3 p){vec3 d=p-eye;float z=dot(d,forward);vec2 q=vec2(dot(d,right),dot(d,up))/spread;
return parallel>.5?vec4(q,z/6.-1.,1.):vec4(q,PA*z+PB,z);}
float depthOf(float z){return parallel>.5?z/12.:(PA+PB/z)*.5+.5;}
float distanceOf(float depth){return PB/(depth*2.-1.-PA);}`;

const light = `
uniform sampler2D shadow;uniform vec3 sun,sunRight,sunUp,sunEye;uniform float sunSpread;
uniform float dark;
float star(vec3 d){vec3 g=floor(d*90.);float h=fract(sin(dot(g,vec3(127.1,311.7,74.7)))*43758.5);vec3 c=fract(d*90.)-.5;return h>.988?smoothstep(.2,.0,length(c))*fract(h*977.):0.;}
vec3 sky(vec3 d){if(dark>.5)return vec3(.004,.005,.009)+star(d)+vec3(1.,.95,.85)*pow(max(dot(d,sun),0.),2500.)*8.;float h=max(d.y,0.);vec3 c=mix(vec3(.84,.89,.93),vec3(.36,.55,.76),pow(h,.55));return c+vec3(1.,.93,.8)*pow(max(dot(d,sun),0.),350.)*2.;}
float lit(vec3 p){vec3 d=p-sunEye;vec2 q=vec2(dot(d,sunRight),dot(d,sunUp))/sunSpread*.5+.5;float z=dot(d,-sun)/12.,s=0.;vec2 t=1./vec2(textureSize(shadow,0));
if(any(lessThan(q,vec2(0)))||any(greaterThan(q,vec2(1))))return 1.;
for(int i=0;i<9;i++)s+=texture(shadow,q+vec2(i%3-1,i/3-1)*t).x<z-.0012?0.:1.;return s/9.;}
float hash(vec3 p){p=fract(p*vec3(.1031,.1030,.0973));p+=dot(p,p.yxz+33.33);return fract((p.x+p.y)*p.z);}
float noise(vec3 p){vec3 i=floor(p),f=fract(p);f=f*f*(3.-2.*f);
return mix(mix(mix(hash(i),hash(i+vec3(1,0,0)),f.x),mix(hash(i+vec3(0,1,0)),hash(i+vec3(1,1,0)),f.x),f.y),
mix(mix(hash(i+vec3(0,0,1)),hash(i+vec3(1,0,1)),f.x),mix(hash(i+vec3(0,1,1)),hash(i+vec3(1,1,1)),f.x),f.y),f.z);}
// How much of the sky a point sees. The map made from the sun is a relief of the scene, so rays towards the sky are followed over it.
uniform sampler2D above,below;uniform vec4 plan;uniform float space;
float open_(vec3 p,vec3 n){if(space>.5)return 0.;float seen=0.,all=0.;for(int i=0;i<10;i++){float a=float(i)*2.39996+.4,u=.25+.7*fract(float(i)*.618),r=sqrt(1.-u*u);vec3 d=vec3(cos(a)*r,u,sin(a)*r);float w=max(dot(d,n),0.);if(w<=0.)continue;all+=w;float free=1.;
for(int k=0;k<4;k++){float far=(k==0?.025:k==1?.07:k==2?.15:.32)*(.75+.5*fract(float(i)*.37));vec3 q=p+n*.007+d*far;vec2 m=(q.xz-plan.xy)/plan.z*.5+.5;if(any(lessThan(m,vec2(0)))||any(greaterThan(m,vec2(1))))break;
float top=plan.w-texture(above,m).x*12.,low=texture(below,vec2(m.x,1.-m.y)).x*12.-plan.w;free=min(free,1.-smoothstep(-.002,.012,min(top-q.y,q.y-low)));}seen+=w*free;}return all>0.?seen/all:0.;}
// Two sources of light and nothing else: the sun, and the sky as far as it is seen. The third term is their light thrown back by the ground.
vec3 daylight(vec3 p,vec3 n,float s){float up=n.y*.5+.5,sees=open_(p,n);vec3 fromSky=vec3(.34,.42,.54)*up*sees,fromGround=vec3(.26,.25,.23)*(1.-up)*mix(.3,1.,sees)*(1.-space);return fromSky+fromGround+vec3(.86,.82,.74)*max(dot(n,sun),0.)*s;}
vec3 shine(vec3 base,vec3 n,vec3 ray,vec3 p,float gloss,float power){float s=lit(p+n*.004);vec3 h=normalize(sun-ray);return base*daylight(p,n,s)+vec3(1.,.96,.9)*pow(max(dot(n,h),0.),power)*gloss*s;}`;

/** look: 0 rock, 2 metal, 3 sand, 4 wood; clear matter has a pass of its own */
const matter = `
uniform float crystalSize,shares[4];uniform vec3 minerals[4];
vec4 crystal(vec3 p){vec3 i=floor(p),f=p-i,own=vec3(0);float near=9.;for(int z=-1;z<=1;z++)for(int y=-1;y<=1;y++)for(int x=-1;x<=1;x++){vec3 c=vec3(x,y,z),g=i+c;vec3 d=c+vec3(hash(g+.1),hash(g+17.3),hash(g+41.7))-f;float l=dot(d,d);if(l<near){near=l;own=g;}}return vec4(hash(own+7.7),hash(own+91.1),0,0);}
vec3 surface(int look,vec3 base,vec3 rest,inout vec3 n,vec3 ray,vec3 p,bool fresh){
if(look==2){float brushed=noise(rest*vec3(260.,18.,260.))*.06;vec3 r=reflect(ray,n);vec3 env=r.y>0.||dark>.5?sky(r):vec3(.42,.41,.40);return mix(shine(base+brushed,n,ray,p,.7,60.),env*base*1.5,.45);}
if(look==6){float speck=noise(rest*900.)*.5+noise(rest*260.)*.5;float rim=pow(1.-max(dot(-ray,n),0.),3.);return shine(base*(.86+.22*speck),n,ray,p,.05,14.)+sky(reflect(ray,n))*rim*.10*open_(p,n);}
if(look==5){float turn=sin(rest.x*420.+rest.y*3.)*.5+.5;return shine(base*(.55+.5*turn),n,ray,p,.03,10.);}
if(look==4){float ring=noise(vec3(rest.x*3.,rest.y*60.,rest.z*60.)),fine=noise(vec3(rest.x*14.,rest.y*240.,rest.z*240.));return shine(base*(.72+.35*ring+.12*fine),n,ray,p,.06,20.);}
vec4 cell=crystal(rest/crystalSize);float pick=cell.x,sum=0.;vec3 grain=base;for(int i=0;i<4;i++){sum+=shares[i];if(pick<=sum){grain=minerals[i];break;}}
grain*=.90+.2*cell.y;float away=length(p-eye);float blur=smoothstep(1.2,4.,away);grain=mix(grain,base,blur*.45);
float e=fresh?.42:.13,s=fresh?70.:150.;vec3 bump=vec3(noise(rest*s),noise(rest*s+31.),noise(rest*s+57.))-.5;n=normalize(n+bump*e);
return shine(grain*(fresh?1.12:.96),n,ray,p,.05,12.);}`;

export const solidVertex = `${camera}
layout(location=0) in vec3 at;layout(location=1) in vec3 normal;layout(location=2) in vec3 rest;layout(location=3) in float look;layout(location=4) in float heat;
uniform int looks[16],clear;out vec3 P,N,R;flat out float L,K;
void main(){P=at;K=heat;N=normal;R=rest;L=look;gl_Position=(looks[int(look+.1)]==1)==(clear==1)?project(at):vec4(2,2,2,1);}`;
export const solidFragment = `${camera}${light}${matter}
in vec3 P,N,R;flat in float L,K;uniform vec3 colors[16];uniform int looks[16];out vec4 color;
// Light that hot matter gives off by itself: Planck's law for red, green and blue.
vec3 glow(float t){return t<750.?vec3(0):min(vec3(2.5),1.6e6*exp(-14388./(vec3(.61,.55,.465)*t))*vec3(1.,1.68,3.9));}
void main(){int s=int(L+.1);vec3 n=normalize(N);color=vec4(surface(looks[s],colors[s],R,n,normalize(P-eye),P,fract(L+.1)>.4)*(1.-.75*smoothstep(900.,1300.,K))+glow(K),1);}`;

/** Clear matter lets part of the sunlight through, so its shadow is thin. */
export const clearShadowFragment = `in vec3 P,N,R;flat in float L;void main(){ivec2 q=ivec2(gl_FragCoord.xy);if((q.x+q.y)%3!=0)discard;}`;

/** The near side of clear matter: only its distance, to be smoothed where the matter was melting. */
export const clearFrontFragment = `${camera}
in vec3 P,N,R;flat in float L;out float z;void main(){z=dot(P-eye,forward);}`;

/** The far side of clear matter: its normal and distance. */
export const clearBackFragment = `${camera}
in vec3 P,N,R;flat in float L;out vec4 far;void main(){far=vec4(normalize(N),dot(P-eye,forward));}`;

/** Light bends on entering, is absorbed and scattered on the way, bends again or bounces on leaving (Snell, Fresnel, Beer). */
export const clearFragment = `${camera}${light}
in vec3 P,N,R;flat in float L;uniform sampler2D picture,depthMap,back,wet;uniform vec3 absorb[16];uniform float refraction[16],haze[16];out vec4 color;
float w(ivec2 p){return texelFetch(wet,clamp(p,ivec2(0),textureSize(wet,0)-1),0).x;}
vec3 place(ivec2 p,float z){vec2 q=(vec2(p)+.5)/vec2(textureSize(wet,0))*2.-1.;return eye+(right*q.x*spread.x+up*q.y*spread.y+forward)*z;}
vec2 screen(vec3 p){vec3 d=p-eye;return vec2(dot(d,right),dot(d,up))/spread/dot(d,forward)*.5+.5;}
float fresnel(float c,float a,float b){float s=a/b*sqrt(max(0.,1.-c*c));if(s>=1.)return 1.;float t=sqrt(1.-s*s),x=(a*c-b*t)/(a*c+b*t),y=(a*t-b*c)/(a*t+b*c);return .5*(x*x+y*y);}
vec3 around(vec3 d){return d.y>0.||dark>.5?sky(d):mix(vec3(.52,.53,.53),vec3(.70,.71,.71),pow(1.+d.y,2.));}
void main(){int s=int(L+.1);bool fresh=fract(L+.1)>.4;bool soft=!fresh&&fract(L+.1)>.3;vec3 ray=normalize(P-eye),n=normalize(N);float k=refraction[s];
if(soft){ivec2 p=ivec2(gl_FragCoord.xy),X=ivec2(3,0),Y=ivec2(0,3);float z0=w(p),a=w(p+X),b=w(p-X),u=w(p+Y),d=w(p-Y);vec3 c0=place(p,z0),dx=abs(a-z0)<abs(z0-b)?place(p+X,a)-c0:c0-place(p-X,b),dy=abs(u-z0)<abs(z0-d)?place(p+Y,u)-c0:c0-place(p-Y,d);
if(z0<50.&&length(dx)<.05&&length(dy)<.05){vec3 m=normalize(cross(dx,dy));if(dot(m,ray)>0.)m=-m;n=normalize(m+n*.12);}}
float rough=fresh?.10:.018;n=normalize(n+(vec3(noise(R*90.),noise(R*90.+31.),noise(R*90.+57.))-.5)*rough);if(dot(n,ray)>0.)n=normalize(n-ray*dot(n,ray)*1.01);
vec3 in_=refract(ray,n,1./k);ivec2 q=ivec2(gl_FragCoord.xy);vec4 b=texelFetch(back,q,0);float z=dot(P-eye,forward),solid=distanceOf(texelFetch(depthMap,q,0).x);
float slope=max(dot(in_,forward),.2),way=max(b.w-z,.001)/slope;bool stopped=solid<b.w;if(stopped)way=max(solid-z,.001)/slope;vec3 out_=P+in_*way,through;
if(stopped)through=texture(picture,clamp(screen(out_),vec2(.002),vec2(.998))).rgb;
else{vec3 m=soft?normalize(n*.85-normalize(b.xyz)*.15):-normalize(b.xyz),go=refract(in_,m,k);float f=fresnel(clamp(dot(-in_,m),0.,1.),k,1.);vec3 mirror=around(reflect(in_,m));
if(dot(go,go)<.5)through=mirror*.92;else{vec2 u=screen(out_+go*max(solid-b.w,0.)/max(dot(go,forward),.2));bool off=any(lessThan(u,vec2(.002)))||any(greaterThan(u,vec2(.998)));vec3 seen=off?around(go):texture(picture,u).rgb;through=mix(seen,mirror,f);}}
through*=exp(-absorb[s]*way);
vec3 c=R+in_*way*.5;float bubbles=smoothstep(.42,.78,noise(c*16.)*.65+noise(c*47.)*.35),milk=1.-exp(-haze[s]*way*(.25+3.2*bubbles));if(fresh)milk=max(milk,.32+.3*noise(R*60.));
float day=lit(P+n*.004);vec3 white=vec3(.95,.97,1.)*daylight(P,normalize(n+vec3(0,.8,0)),day);vec3 inside=mix(through,white,milk*.8);
vec3 h=normalize(sun-ray);color=vec4(mix(inside,sky(reflect(ray,n)),fresnel(clamp(dot(-ray,n),0.,1.),1.,k))+vec3(1.,.96,.9)*pow(max(dot(n,h),0.),fresh?60.:260.)*(fresh?.35:1.3)*day,1);}`;

/** Broken crumbs: the same small stone, turned and scaled. */
export const crumbVertex = `${camera}
layout(location=0) in vec3 corner;layout(location=1) in vec3 normal;layout(location=2) in vec4 ball;layout(location=3) in vec4 turn;layout(location=4) in float look;
out vec3 P,N,R;flat out float L,K;vec3 spin(vec3 v){vec3 q=turn.yzw;return v+2.*cross(q,cross(q,v)+turn.x*v);}
void main(){K=293.;R=corner*ball.w+float(gl_InstanceID%97)*.37;P=ball.xyz+spin(corner)*ball.w*1.12;N=spin(normal);L=look+.5;gl_Position=project(P);}`;

/** A true sphere drawn in a square. */
export const sphereVertex = `${camera}
layout(location=2) in vec4 ball;layout(location=3) in vec4 turn;layout(location=4) in float look;out vec2 Q;out vec3 P;flat out vec4 B,T;flat out float L;
void main(){vec2 q=vec2(gl_VertexID&1,gl_VertexID>>1)*2.-1.;Q=q;B=ball;T=turn;L=look;vec3 f=parallel>.5?forward:normalize(ball.xyz-eye),r=normalize(cross(f,abs(f.y)>.95?vec3(1,0,0):vec3(0,1,0))),u=cross(r,f);
P=ball.xyz+(r*q.x+u*q.y)*ball.w*1.12-f*ball.w;gl_Position=project(P);}`;
export const sphereFragment = `${camera}${light}${matter}
in vec2 Q;in vec3 P;flat in vec4 B,T;flat in float L;uniform vec3 colors[16];uniform int looks[16];out vec4 color;
vec3 unspin(vec3 v){vec3 q=-T.yzw;return v+2.*cross(q,cross(q,v)+T.x*v);}
void main(){vec3 o=parallel>.5?P-forward*2.:eye,d=parallel>.5?forward:normalize(P-eye),m=o-B.xyz;float b=dot(m,d),h=b*b-dot(m,m)+B.w*B.w;if(h<0.)discard;
vec3 p=o+d*(-b-sqrt(h)),n=(p-B.xyz)/B.w;gl_FragDepth=depthOf(dot(p-eye,forward));if(parallel>.5){color=vec4(1);return;}
int s=int(L+.1);vec3 r=unspin(n);color=vec4(surface(looks[s],colors[s]*(1.-.25*smoothstep(.02,.0,abs(r.y))),r*B.w,n,d,p,false),1);}`;

/** Sand: every computed grain is shown as a handful of finer ones, which move and turn with it. */
export const sandVertex = `${camera}
layout(location=2) in vec4 ball;layout(location=3) in vec4 turn;layout(location=4) in float look;uniform float pixels,share;out vec3 C;flat out float R,L,H;
vec3 spin(vec3 v){vec3 q=turn.yzw;return v+2.*cross(q,cross(q,v)+turn.x*v);}float h1(float x){return fract(sin(x)*43758.5453);}
void main(){float id=float(gl_InstanceID)*13.+float(gl_VertexID);float a=h1(id*1.17)*6.2832,z=h1(id*2.31)*2.-1.,r=pow(h1(id*3.73),.4)*1.12;
C=ball.xyz+spin(vec3(cos(a)*sqrt(1.-z*z),z,sin(a)*sqrt(1.-z*z)))*r*ball.w;R=ball.w*share*(.75+.5*h1(id*5.1));H=h1(id*7.7);L=look;vec4 p=project(C);gl_Position=p;gl_PointSize=max(1.5,2.*R*pixels/(parallel>.5?1.:p.w));}`;
export const sandFragment = `${camera}${light}
in vec3 C;flat in float R,L,H;uniform vec3 colors[16];out vec4 color;
void main(){vec2 q=gl_PointCoord*2.-1.;float k=1.-dot(q,q);if(k<0.)discard;vec3 n=right*q.x-up*q.y-forward*sqrt(k);vec3 p=C+n*R;gl_FragDepth=depthOf(dot(p-eye,forward));if(parallel>.5){color=vec4(1);return;}
vec3 base=colors[int(L+.1)]*(.70+.5*H);base=mix(base,vec3(.93,.88,.78),step(.86,H)*.7);base=mix(base,vec3(.42,.30,.20),step(H,.10)*.7);color=vec4(shine(base,n,normalize(p-eye),p+sun*.006,.10,18.),1);}`;

export const screenVertex = `out vec2 at;void main(){vec2 p=vec2(gl_VertexID==1?3.:-1.,gl_VertexID==2?3.:-1.);at=p;gl_Position=vec4(p,0,1);}`;

/** Floor and sky, drawn behind everything. */
export const groundFragment = `${camera}${light}
in vec2 at;uniform vec3 vessel;out vec4 color;
void main(){vec3 ray=normalize(right*at.x*spread.x+up*at.y*spread.y+forward);vec3 c=sky(ray);gl_FragDepth=1.;
if(ray.y<0.&&dark<.5){float t=-eye.y/ray.y;vec3 g=eye+ray*t;vec2 w=fwidth(g.xz),q=abs(fract(g.xz/.2+.5)-.5)*.2;float line=max(1.-smoothstep(.0006,.0006+w.x*1.3,q.x),1.-smoothstep(.0006,.0006+w.y*1.3,q.y))*exp(-t*.25);
bool inside=all(greaterThan(g.xz,vec2(0)))&&all(lessThan(g.xz,vessel.xz));vec3 f=(inside?vec3(.74,.74,.72):vec3(.60,.61,.61))*(1.-.16*line);
c=mix(shine(f,vec3(0,1,0),ray,g,.0,1.),sky(vec3(ray.x,.02,ray.z)),1.-exp(-max(t-3.,0.)*.12));gl_FragDepth=min(.99999,depthOf(t*dot(ray,forward)));}
color=vec4(c,1);}`;

export const dropVertex = `${camera}
layout(location=0) in vec3 at;uniform float radius,pixels;out vec3 C;void main(){vec4 p=project(at);C=at;gl_Position=p;gl_PointSize=2.*radius*pixels/p.w;}`;
export const dropDepthFragment = `${camera}
in vec3 C;uniform float radius;uniform sampler2D depthMap;out float z;
void main(){vec2 q=gl_PointCoord*2.-1.;float k=1.-dot(q,q);if(k<0.)discard;z=dot(C-eye,forward)-radius*sqrt(k);if(z>distanceOf(texelFetch(depthMap,ivec2(gl_FragCoord.xy),0).x)+radius*.4)discard;gl_FragDepth=depthOf(z);}`;
export const smoothFragment = `
uniform sampler2D source;uniform ivec2 along;uniform float radius,pixels;out float result;
void main(){ivec2 p=ivec2(gl_FragCoord.xy),end=textureSize(source,0)-1;float z=texelFetch(source,p,0).x;result=z;if(z>50.)return;
float r=clamp(radius*pixels/z,1.,14.),sum=z,weight=1.;
for(int i=1;i<=int(ceil(r));i++){float a=texelFetch(source,clamp(p+along*i,ivec2(0),end),0).x,b=texelFetch(source,clamp(p-along*i,ivec2(0),end),0).x;
if(a>50.||b>50.)break;float m=2.*a*b/(a+b);if(abs(m-z)>radius*.9)continue;float w=2.*exp(-2.*float(i*i)/(r*r));sum+=m*w;weight+=w;}
result=sum/weight;}`;

/**
 * Water by rays: a ray enters it (at its surface or flat against a wall), bends by Snell's law, goes on inside, meets the bottom
 * or a body, or comes to the other side, where it leaves or is mirrored back. Everything opaque is already in the picture.
 */
export const waterFragment = `${camera}${light}
in vec2 at;uniform sampler2D picture,depthMap,drops;uniform highp sampler3D film;uniform vec3 tank,waterAbsorb;uniform float grain,some;out vec4 color;
float full(vec3 p){return texture(film,p/tank).x-.5;}
float around3(vec3 p){return textureLod(film,p/tank,2.).x;}
bool within(vec3 p){return all(greaterThan(p,vec3(0)))&&all(lessThan(p,tank));}
vec3 slope(vec3 p){float e=grain*1.6;return vec3(full(p+vec3(e,0,0))-full(p-vec3(e,0,0)),full(p+vec3(0,e,0))-full(p-vec3(0,e,0)),full(p+vec3(0,0,e))-full(p-vec3(0,0,e)));}
vec3 screen(vec3 p){vec3 d=p-eye;float z=dot(d,forward);return vec3(vec2(dot(d,right),dot(d,up))/spread/z*.5+.5,z);}
float solidAt(vec2 u){return distanceOf(texture(depthMap,u).x);}
float fresnel(float c,float a,float b){float s=a/b*sqrt(max(0.,1.-c*c));if(s>=1.)return 1.;float t=sqrt(1.-s*s),x=(a*c-b*t)/(a*c+b*t),y=(a*t-b*c)/(a*t+b*c);return .5*(x*x+y*y);}
vec3 around(vec3 d){return d.y>0.||dark>.5?sky(d):mix(vec3(.50,.52,.53),vec3(.70,.71,.71),pow(1.+d.y,2.));}
// The picture along a ray that has left the water: where it meets something opaque, or the open world.
vec3 beyond(vec3 p,vec3 d){vec3 was=p;for(int i=1;i<=10;i++){vec3 q=p+d*(float(i*i)*.018),u=screen(q);if(u.z<.05||any(lessThan(u.xy,vec2(.001)))||any(greaterThan(u.xy,vec2(.999))))break;float z=solidAt(u.xy);if(u.z>z&&u.z<z+.12+float(i)*.05){for(int k=0;k<4;k++){vec3 m=(was+q)*.5,v=screen(m);if(v.z>solidAt(v.xy)){q=m;u=v;}else was=m;}return texture(picture,u.xy).rgb;}was=q;}
if(d.y<-.02){vec3 u=screen(p+d*(p.y/-d.y));if(u.z>.05&&all(greaterThan(u.xy,vec2(.001)))&&all(lessThan(u.xy,vec2(.999))))return texture(picture,u.xy).rgb;}return around(d);}
// Which wall a point on the box lies against, pointing outward.
vec3 wall(vec3 p){vec3 q=(p/tank-.5)*2.,a=abs(q);return a.x>a.y&&a.x>a.z?vec3(sign(q.x),0,0):a.y>a.z?vec3(0,sign(q.y),0):vec3(0,0,sign(q.z));}
void main(){ivec2 px=ivec2(gl_FragCoord.xy);vec2 uv=at*.5+.5;float behind=distanceOf(texelFetch(depthMap,px,0).x);vec3 c=texture(picture,uv).rgb;
vec3 ray=normalize(right*at.x*spread.x+up*at.y*spread.y+forward);float to=dot(ray,forward),last=behind/to;
float bead=texelFetch(drops,px,0).x/to;
if(some>.5){vec3 inv=1./ray,a=-eye*inv,b=(tank-eye)*inv,lo=min(a,b),hi=max(a,b);float t0=max(max(lo.x,max(lo.y,lo.z)),0.)+1e-4,t1=min(min(hi.x,min(hi.y,hi.z)),last+grain);
float t=t0,entry=-1.;vec3 n=vec3(0);
if(t0<t1){if(full(eye+ray*t0)>0.){entry=t0;n=wall(eye+ray*t0);}
else{float before=t;for(int i=0;i<100;i++){t=min(t,t1);vec3 p=eye+ray*t;if(full(p)>0.){float l=before,h=t;for(int k=0;k<5;k++){float m=(l+h)*.5;if(full(eye+ray*m)>0.)h=m;else l=m;}entry=h;break;}if(t>=t1)break;before=t;t+=around3(p)<.004?grain*3.:grain*.7;}
if(entry>0.)n=-normalize(slope(eye+ray*entry)+vec3(0,-1e-5,0));}}
if(entry>0.&&entry<last+grain*.5&&entry<bead){vec3 p=eye+ray*entry;if(dot(n,ray)>0.)n=normalize(n-ray*dot(n,ray)*1.02);
float mirror=fresnel(clamp(dot(-ray,n),0.,1.),1.,1.333);vec3 d=refract(ray,n,1./1.333),q=p+d*grain*.3,seen=vec3(0);float way=0.,s=grain*1.1;bool done=false;int turns=0;
for(int i=0;i<80;i++){vec3 was=q;q+=d*s;way+=s;vec3 u=screen(q);bool shown=u.z>.05&&all(greaterThan(u.xy,vec2(.001)))&&all(lessThan(u.xy,vec2(.999)));
if(shown){float z=solidAt(u.xy);if(u.z>z&&u.z<z+.10&&u.z>.05){vec3 l=was,h=q;for(int k=0;k<4;k++){vec3 m=(l+h)*.5,v=screen(m);if(v.z>solidAt(v.xy)){h=m;u=v;}else l=m;}seen=texture(picture,u.xy).rgb;done=true;break;}}
if(q.y<0.){vec3 g=was+d*(was.y/-d.y);vec3 v=screen(g);bool in_=v.z>.05&&all(greaterThan(v.xy,vec2(0)))&&all(lessThan(v.xy,vec2(1)));seen=in_?texture(picture,v.xy).rgb:vec3(.55);done=true;break;}
bool out_=!within(q);if(out_||full(q)<0.){vec3 l=was,h=q;for(int k=0;k<5;k++){vec3 m=(l+h)*.5;if(!within(m)||full(m)<0.)h=m;else l=m;}
vec3 m=!within(h)?-wall(l):normalize(slope(l)+vec3(0,-1e-5,0));if(dot(m,d)>0.)m=-m;vec3 go=refract(d,m,1.333);float f=fresnel(clamp(dot(-d,m),0.,1.),1.333,1.);
if(dot(go,go)<.5&&turns<2){turns++;d=reflect(d,m);q=l+d*grain*.4+m*grain*.2;continue;}
vec3 b_=dot(go,go)<.5?around(d):beyond(l,go);seen=mix(b_,around(reflect(d,m)),f);done=true;break;}}
if(!done)seen=around(d)*.6;
vec3 r=reflect(ray,n);vec3 h=normalize(sun-ray);float bright=lit(p+n*.01);
c=mix(seen*exp(-way*waterAbsorb),beyond(p,r),mirror)+vec3(1.,.96,.9)*pow(max(dot(n,h),0.),420.)*1.2*bright*(1.-space);last=entry;}}
if(bead<last&&bead<50.){ivec2 X=ivec2(1,0),Y=ivec2(0,1);float z=texelFetch(drops,px,0).x;vec3 p=eye+ray*bead;float a=texelFetch(drops,px+X,0).x,b=texelFetch(drops,px-X,0).x,u=texelFetch(drops,px+Y,0).x,d=texelFetch(drops,px-Y,0).x;
vec2 g=vec2(clamp((abs(a-z)<abs(b-z)?a-z:z-b)*400.,-1.2,1.2),clamp((abs(u-z)<abs(d-z)?u-z:z-d)*400.,-1.2,1.2));vec3 n=normalize(-forward-right*g.x-up*g.y);
c=mix(texture(picture,clamp(uv-g*.012,vec2(.002),vec2(.998))).rgb,sky(reflect(ray,n)),.06+.6*pow(1.-max(dot(-ray,n),0.),3.))+vec3(1)*pow(max(dot(n,normalize(sun-ray)),0.),120.)*.8;}
color=vec4(pow(c,vec3(1./1.08)),1);}`;

export const wireVertex = `${camera}
layout(location=0) in vec3 corner;uniform vec3 vessel;void main(){gl_Position=project(corner*vessel);}`;
export const wireFragment = `out vec4 color;void main(){color=vec4(1,1,1,.5);}`;
