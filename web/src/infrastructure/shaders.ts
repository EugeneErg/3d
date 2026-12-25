export const splatVertex = `
layout(location=0) in vec4 piece;layout(location=1) in float heat;
uniform vec3 eye,right,up,forward;uniform vec2 spread;uniform float radius,pixels,parallel;
flat out float look,kelvin;out vec3 centre;
void main(){vec3 d=piece.xyz-eye;centre=vec3(dot(d,right),dot(d,up),dot(d,forward));look=piece.w;kelvin=heat;
float w=mix(centre.z,1.,parallel);gl_Position=vec4(centre.xy/spread,(centre.z/20.*2.-1.)*w,w);gl_PointSize=2.*radius*pixels/w;}`;

/** Depth and substance of the nearest piece. */
export const splatFragment = `
flat in float look,kelvin;in vec3 centre;uniform float radius;
layout(location=0) out float depth;layout(location=1) out vec4 substance;
void main(){vec2 q=gl_PointCoord*2.-1.;float k=1.-dot(q,q);if(k<0.)discard;
float z=centre.z-radius*sqrt(k);depth=z;substance=vec4(look/16.,kelvin/3000.,0,1);gl_FragDepth=z/20.;}`;

export const screenVertex = `out vec2 at;
void main(){vec2 p=vec2(gl_VertexID==1?3.:-1.,gl_VertexID==2?3.:-1.);at=p;gl_Position=vec4(p,0,1);}`;

/** Turns bumps of separate pieces into a surface. Pairs of samples keep flat faces flat at any angle. */
export const smoothFragment = `
uniform sampler2D source;uniform ivec2 along;uniform float radius,pixels;out float result;
void main(){ivec2 p=ivec2(gl_FragCoord.xy),end=textureSize(source,0)-1;float z=texelFetch(source,p,0).x;result=z;if(z>50.)return;
float r=clamp(radius*pixels/z,1.,16.),sum=z,weight=1.;
for(int i=1;i<=int(ceil(r));i++){float a=texelFetch(source,clamp(p+along*i,ivec2(0),end),0).x,b=texelFetch(source,clamp(p-along*i,ivec2(0),end),0).x;
if(a>50.||b>50.)break;float m=2.*a*b/(a+b);if(abs(m-z)>radius*.8)continue;float w=2.*exp(-2.*float(i*i)/(r*r));sum+=m*w;weight+=w;}
result=sum/weight;}`;

export const finalFragment = `
in vec2 at;out vec4 color;
uniform sampler2D surface,substance,shadow;uniform vec3 eye,right,up,forward,vessel,sun,sunRight,sunUp,sunEye;
uniform vec2 spread;uniform float sunSpread,grain;uniform vec3 palette[16];
vec3 place(ivec2 p,float z){vec2 q=(vec2(p)+.5)/vec2(textureSize(surface,0))*2.-1.;return eye+(right*q.x*spread.x+up*q.y*spread.y+forward)*z;}
float depthAt(ivec2 p){return texelFetch(surface,clamp(p,ivec2(0),textureSize(surface,0)-1),0).x;}
float lit(vec3 p){vec3 d=p-sunEye;vec2 q=vec2(dot(d,sunRight),dot(d,sunUp))/sunSpread*.5+.5;float z=dot(d,-sun),s=0.;vec2 t=1./vec2(textureSize(shadow,0));
for(int i=0;i<9;i++)s+=texture(shadow,q+vec2(i%3-1,i/3-1)*t*1.5).x<z-grain*1.1?0.:1.;return s/9.;}
// Light that hot matter gives off by itself: Planck's law for three wavelengths, exposure set for a room.
vec3 glow(float t){return t<700.?vec3(0):min(vec3(3),7e5*exp(-14388./(vec3(.61,.55,.465)*t))*vec3(1.,1.68,3.9)*4.);}
float hash(vec3 p){return fract(sin(dot(floor(p),vec3(127.1,311.7,74.7)))*43758.5);}
vec3 sky(vec3 d){return mix(vec3(.86,.90,.92),vec3(.45,.62,.78),pow(max(d.y,0.),.6));}
void main(){vec3 ray=normalize(right*at.x*spread.x+up*at.y*spread.y+forward);ivec2 p=ivec2(gl_FragCoord.xy);float z=depthAt(p);vec3 c=sky(ray);
if(ray.y<0.){float t=-eye.y/ray.y;vec3 g=eye+ray*t;if(t*dot(ray,forward)<z){vec2 q=abs(fract(g.xz/.2+.5)-.5)*.2,w=fwidth(g.xz);
bool inside=all(greaterThan(g.xz,vec2(0)))&&all(lessThan(g.xz,vessel.xz));float line=max(1.-smoothstep(.001,.001+w.x,q.x),1.-smoothstep(.001,.001+w.y,q.y));
vec3 floorColor=(inside?vec3(.80,.80,.78):vec3(.66,.67,.67))*(1.-.18*line);c=mix(floorColor*(.42+.58*lit(g)),sky(vec3(ray.x,0,ray.z)),1.-exp(-max(t-3.,0.)*.12));}}
if(z<50.){vec3 P=place(p,z);float a=depthAt(p+ivec2(1,0)),b=depthAt(p-ivec2(1,0)),u=depthAt(p+ivec2(0,1)),w=depthAt(p-ivec2(0,1));
vec3 dx=abs(a-z)<abs(z-b)?place(p+ivec2(1,0),a)-P:P-place(p-ivec2(1,0),b),dy=abs(u-z)<abs(z-w)?place(p+ivec2(0,1),u)-P:P-place(p-ivec2(0,1),w);
vec3 n=normalize(cross(dx,dy));if(dot(n,ray)>0.)n=-n;if(z*length(ray)>0.&&!(ray.y<0.&&-eye.y/ray.y*dot(ray,forward)<z)){
vec4 what=texelFetch(substance,p,0);float look=what.x*16.;int kind=int(look+.1);float form=fract(look+.1);bool broken=form>.45,melted=form>.25&&!broken;vec3 base=palette[kind]*(broken?.6:melted?.7:1.)*(melted?1.:.94+.1*hash(P/grain));
float day=max(dot(n,sun),0.)*lit(P+n*grain*.6);vec3 h=normalize(sun-ray);c=base*(.38+.12*n.y+.85*day)+(melted?.9:.22)*pow(max(dot(n,h),0.),melted?160.:40.)*day;if(melted)c=mix(c,sky(reflect(ray,n)),.04+.5*pow(1.-max(dot(-ray,n),0.),4.));c+=glow(what.y*3000.);}}
color=vec4(pow(c,vec3(1./1.12)),1);}`;

export const edgeVertex = `
layout(location=0) in vec3 corner;uniform vec3 eye,right,up,forward,vessel;uniform vec2 spread;out float z;
void main(){vec3 d=corner*vessel-eye;z=dot(d,forward);gl_Position=vec4(dot(d,right)/spread.x,dot(d,up)/spread.y,z-.05,z);}`;
export const edgeFragment = `
in float z;uniform sampler2D surface;out vec4 color;
void main(){if(texelFetch(surface,ivec2(gl_FragCoord.xy),0).x<z)discard;color=vec4(1,1,1,.55);}`;
