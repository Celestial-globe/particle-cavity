const float TAU=6.2831853;
uint s;
// 0以上1未満。uintを割り算で小数にすると、D3Dのコンパイラーが後のfloorを省いて絵が崩れるので、ビット列から作る
float unit(uint x){ return uintBitsToFloat((x>>9u)|0x3f800000u)-1.; }
float rnd(){ s=s*747796405u+2891336453u; uint w=((s>>((s>>28u)+4u))^s)*277803737u; return unit((w>>22u)^w); }
uint mixb(uint x){ x=(x^(x>>16u))*0x45d9f3bu; x=(x^(x>>16u))*0x45d9f3bu; return x^(x>>16u); }
float h1(float n){ return unit(mixb(uint(int(n+.5))*2654435769u+uint(int(seed))*1103515245u+12345u)); } // 整数だけで作る乱数
float gauss(){ float a=sqrt(-2.*log(max(rnd(),1e-7))); return a*cos(TAU*rnd()); }
vec2 g2(){ float a=gauss(); return vec2(a,gauss()); }
float ex(){ return -log(max(rnd(),1e-6)); }
vec2 pol(float a,float r){ return r*vec2(cos(a),sin(a)); }
vec2 rot(vec2 p,float o){ return vec2(p.x*cos(o)-p.y*sin(o),p.x*sin(o)+p.y*cos(o)); }
float hc(ivec2 i){ uint x=uint(i.x)*374761393u+uint(i.y)*668265263u+uint(int(seed))*1274126177u; x=(x^(x>>13u))*1274126177u; return unit(x^(x>>16u)); }
vec3 nz(vec2 p){ ivec2 i=ivec2(floor(p)); vec2 f=fract(p),w=f*f*f*(f*(f*6.-15.)+10.),d=30.*f*f*(f*(f-2.)+1.);
  float a=hc(i),b=hc(i+ivec2(1,0)),c=hc(i+ivec2(0,1)),e=hc(i+ivec2(1,1)),k=a-b-c+e;
  return vec3(a+(b-a)*w.x+(c-a)*w.y+k*w.x*w.y,d*vec2(b-a+k*w.y,c-a+k*w.x)); }
vec2 curl(vec2 p){ vec3 n=nz(p); return vec2(-n.z,n.y); }
float seg(float x){ return 1.-pow(abs(2.*x-1.),4.); }
float past(int i){ return hist[i/4][i-(i/4)*4]; }
float wave(float r){ float x=clamp(r*12.-aux.w,0.,30.9); int i=int(x); return mix(past(i),past(i+1),fract(x)); } // 中心から外へ走る、少し前の低音
void put(vec2 p,vec3 c,float w){
  vec3 g=nz(p*2.3+vec2(time*.03,7.)); p+=vec2(-g.z,g.y)*.012*warp;
  p*=1.+.075*wave(length(p));
  vec2 d=p-ptr; float r2=dot(d,d); p-=d*pull*exp(-r2*7.)*(1.-.35*exp(-r2*60.));
  vec2 q=p*zoom*min(res.x,res.y)/res; OUT=vec4(q.x,-q.y,0.,1.); v=c*w; }
