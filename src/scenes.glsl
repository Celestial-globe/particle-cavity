void dust(float lo,float w){ // 画面の端まで届く塵
  float R=sqrt(lo*lo+1.6*ex()),a=TAU*rnd()+time*.02/R; vec2 p=pol(a,R); vec3 n=nz(p*2.4+3.),m=nz(p*7.+9.); p+=(n.yz*.06+m.yz*.02)*warp;
  if(rnd()>smoothstep(.25,.8,n.x*.6+m.x*.4))return; float c=rnd(); put(p,c<.4?GOLD:(c<.7?VIOLET:WHITE),w*(.4+2.*pow(rnd(),4.)));
}
// 0 空洞共振: 振動の節に粒子が集まる(クラドニ図形)。音の高さごとに別の振動が強まる
float modes(vec2 p){ float r=length(p),a=atan(p.y,p.x),t=time,f=0.,N=3.+floor(h1(10.)*6.);
  for(int i=0;i<4;i++){ float m=float(i),n=N*floor(h1(20.+m)*2.99)*(m<2.?1.:.0)+N*(m<2.?0.:floor(1.+h1(20.+m)*2.99)),k=(9.+m*8.+7.*h1(30.+m))/H;
    float A=(.25+.75*pow(.5+.5*sin(t*(.06+.05*h1(50.+m))+h1(60.+m)*TAU),2.))+aud[i]*1.5,x=k*r+.5*sin(t*.07+m*2.);
    f+=A*cos(n*a+(h1(40.+m)<.5?0.:3.14159))*sin(x-n*1.5708+.785)*smoothstep(0.,1.,x/(n+.6))/sqrt(1.+.25*x); }
  return f; }
void scene0(){
  float k=rnd(),t=time,R=.80*H,N=3.+floor(h1(10.)*6.),sp=t*.02;
  if(k<.68){ vec2 p=pol(TAU*rnd(),R*sqrt(rnd())); float f0=modes(p),g0=1.,u=rnd(),pull1=u<.45?1.:rnd()*.85;
    for(int i=0;i<3;i++){ float f=modes(p); vec2 g=vec2(modes(p+vec2(.003,0.))-f,modes(p+vec2(0.,.003))-f)/.003; vec2 st=f*g/(dot(g,g)+1.); float l=length(st); p-=st*min(1.,.06/max(l,1e-5))*pull1*min(warp,1.4); g0=length(g); }
    if(length(p)>R)return; vec2 e=g2(); float side=smoothstep(-.45,.45,f0*2.); vec3 c=mix(GOLD,VIOLET,side);
    put(rot(p+e*.0014*(1.+3.*aud.w),sp),mix(c,WHITE,u<.45?.55+.4*aud.z:.08),(u<.45?.55:.95)*(.55+.05*min(g0,9.))); }
  else if(k<.73){ float j=floor(rnd()*7.),a=TAU*rnd(),b=(j-3.)*.33; float d=.022*b+(.010+.060*aud.x)*cos(N*a+t*.5+j*.35)*b+(.006+.035*aud.y)*cos(N*2.*a-t*.7+j)*b;
    put(pol(a+sp,R+.022+d+gauss()*.0011),mix(WHITE,GOLD,.5*abs(b)),.60); }
  else if(k<.965){ // 空洞からもれる波
    float u=fract(t*.22),j=floor(pow(rnd(),1.5)*30.),x=j+u,a=TAU*rnd(),r=R+.075+x*.066,L=pow(.5+.5*cos(N*a+t*.1-x*.09),1.5),M=pow(.5+.5*cos(N*2.*a-t*.07+x*.16),3.);
    r+=.030*warp*cos(N*a+t*.1-x*.09)+.010*cos(N*3.*a+x*.5); float w=(.14+.75*L+.5*M)*exp(-x*.055)*smoothstep(0.,1.2,x)*(1.+2.5*wave(r));
    if(rnd()>w*1.5+.06)return; put(pol(a+sp,r+(rnd()<.6?gauss()*(.0012+.0007*x):.030*(rnd()-.5))),mix(mix(WHITE,VIOLET,min(.35+x*.07,1.)),GOLD,.85*M),1.25); }
  else dust(R*1.1,.5);
}
// 1 事象の地平線: 星の光跡が巻き込まれる
void scene1(){
  float k=rnd(),t=time,R=.36*H*(1.+.16*aud.x);
  if(k<.70){ float j=floor(rnd()*1700.),u=h1(j),r0=R*1.12+2.7*pow(u,1.5),x=rnd(),z=h1(j+3000.);
    float L=(.35+1.5*h1(j+6000.))/(.45+r0),a=h1(j+9000.)*TAU+t*.16*pow(r0,-1.5)+x*L;
    float r=r0*exp(-(.30+.5*aud.y)*warp*(x*L-.5*L))+gauss()*.0011*(1.+r0); if(r<R)return;
    put(pol(a,r),mix(mix(WHITE,GOLD,exp(-(r-R)*3.)),VIOLET,.6*step(.7,z)),(.25+1.5*z*z*z)*x*1.1*(1.+2.*aud.w*step(.5,z))); }
  else if(k<.84){ float a=TAU*rnd(); if(rnd()>.62+.38*cos(a-2.5))return; put(pol(a,R*(1.+.012*sin(a*2.+t*.3))+ex()*.011),mix(WHITE,GOLD,.35),1.1+1.2*aux.x); }
  else if(k<.95){ float a=TAU*rnd()+t*.3,x=ex(); float n=nz(vec2(a*1.0+x*2.,x*3.)).x; if(rnd()>.4+.6*cos(a-t*.3-2.5)*.5+.3*n)return; put(pol(a,R+.01+x*(.085+.16*aud.x)),GOLD,.55); }
  else dust(R*1.6,.5);
}
// 2 網の回廊: 結び目をつないだ網が奥へ流れる
vec2 knot(float i,float j,float sh,float M){ j=j-M*floor(j/M); float id=(i+sh)*97.+j; float d=i-fract(time*.12);
  float r=.27*H*exp(d*.098),a=j/M*TAU+(i+sh)*.21*warp+(h1(id)-.5)*.17; r*=1.+(h1(id+5000.)-.5)*.13;
  return pol(a,r)*vec2(1.08,.94)+vec2(.34,-.06)*(1.-clamp(d/16.,0.,1.6)); }
void scene2(){
  float k=rnd(),M=34.,sh=floor(time*.12); sh=sh-512.*floor(sh/512.); float i=floor(pow(rnd(),.8)*27.),j=floor(rnd()*M),d=i-fract(time*.12);
  float fade=smoothstep(-1.,1.5,d)*(1.-smoothstep(20.,26.,d)); vec2 A=knot(i,j,sh,M);
  if(k<.56){ float e=floor(rnd()*3.),id=(i+sh)*97.+j; vec2 B=e<1.?knot(i+1.,j,sh,M):(e<2.?knot(i,j+1.,sh,M):knot(i+1.,j+1.,sh,M));
    if(h1(id+e*777.)<.25)return; float x=rnd(); vec2 n=vec2(B.y-A.y,A.x-B.x); vec2 p=mix(A,B,x)+n*(h1(id+e*333.)-.5)*x*(1.-x)*(1.6+4.*aud.y*sin(x*9.42+time*3.)); vec2 g=g2();
    put(p+g*.0009,mix(WHITE,VIOLET,.25+.6*h1(id+e*99.)),fade*(.35+.9*h1(id+e*55.))*.75); }
  else if(k<.68){ float x=ex(); vec2 g=g2(); put(A+g*(.0035+.010*aud.w)*x*(1.+d*.08),mix(WHITE,VIOLET,min(x*.35,1.)),fade*.95); }
  else if(k<.86){ float q=floor(rnd()*46.),x=rnd()*26.,h=h1(q+40.); vec2 g=g2(); float r=.27*H*exp(x*.098),a=h*TAU+x*.21*warp-time*.02+.25*sin(x*.35+q)*h1(q+90.);
    vec2 p=pol(a,r)*vec2(1.08,.94)+vec2(.34,-.06)*(1.-clamp(x/16.,0.,1.6)); put(p+g*(.0015+.010*step(.75,h1(q+70.))+.012*aud.z*sin(x*5.-time*4.+q)),mix(WHITE,GOLD,.55*step(.6,h1(q+20.))),.75*(1.-smoothstep(20.,26.,x))); }
  else dust(.75*H,.7);
}
// 3 年輪の繊維: 色糸を詰めた輪が互い違いに回る
void scene3(){
  float k=rnd(),t=time;
  if(k<.76){ float j=floor(rnd()*3400.),u=h1(j)*1.; float g=u<.16?0.:(u<.46?1.:2.);
    float lo=g<1.?.22:(g<2.?.46:.86),hi=g<1.?.36:(g<2.?.76:1.30); float bnd=g<1.?aud.x:(g<2.?aud.y:aud.z); lo*=H*(1.+.10*bnd);hi*=H*(1.+.10*bnd); float dir=g==1.?-1.:1.;
    float r0=sqrt(mix(lo*lo,hi*hi,h1(j+4000.))),a0=h1(j+8000.)*TAU+dir*t*.035/(r0+.2),x=rnd()-.5,L=.10+.28*pow(h1(j+12000.),2.),o=h1(j+16000.)*TAU;
    vec2 p=pol(a0,r0)+pol(o+a0,1.)*x*L+pol(o+a0+1.571,1.)*L*(.16+.5*bnd)*warp*(sin(x*9.+o*3.+t*.3)+.5*sin(x*23.+o*7.));
    float r=length(p),q=(r-lo)/(hi-lo); q=abs(q-2.*floor(q*.5+.5)); p*=(lo+q*(hi-lo))/max(r,1e-3); vec2 s=g2();
    float c=h1(j+20000.); put(p+s*.0007,c<.36?GOLD:(c<.68?VIOLET:WHITE),(.4+.9*h1(j+24000.))*seg(x+.5)); }
  else if(k<.93){ float j=floor(rnd()*6.),a=TAU*rnd(); float r=j<1.?.22:(j<2.?.36:(j<3.?.46:(j<4.?.76:(j<5.?.86:1.30)))); vec3 n=nz(pol(a,2.+j)+t*.05);
    float bn=j<2.?aud.x:(j<4.?aud.y:aud.z); put(pol(a,r*H*(1.+.10*bn)+(n.x-.5)*(.022+.09*bn)*warp+gauss()*.0014+ex()*.004*step(.6,rnd())),mix(WHITE,VIOLET,.25*rnd()),.7+.3*n.x); }
  else dust(1.32*H,.5);
}
// 4 黒い太陽: 縁から煙がほどける
void scene4(){
  float k=rnd(),t=time,R=.56*H,a=TAU*rnd(); vec2 d=pol(a,1.);
  float f=nz(d*1.5+vec2(t*.05,2.)).x,f2=nz(d*4.+vec2(5.,t*.07)).x,s=smoothstep(.35,.95,f*.75+f2*.35);
  if(k<.20){ put(pol(a,R+ex()*.0045*(1.+3.*s)),WHITE,.15+1.1*s); }
  else if(k<.88){ // 縁から伸びる筋の束を、渦で何重にも折り曲げる
    float j=floor(rnd()*520.),b=h1(j)*TAU; vec2 e=pol(b,1.); float q=nz(e*1.5+vec2(t*.05,2.)).x*.75+nz(e*4.+vec2(5.,t*.07)).x*.35,z=smoothstep(.42,.85,q); if(rnd()>z+.04)return;
    float x=rnd(),L=(.12+.95*z*h1(j+600.))*(1.+1.1*aud.x),y=x*L; vec2 p=pol(b+(h1(j+900.)-.5)*.5*y,R+y); float g=smoothstep(0.,.35,y);
    p+=curl(p*1.6+vec2(t*.05,0.))*.24*g*warp; p+=curl(p*3.9-vec2(0.,t*.07))*(.095+.14*aud.y)*g*warp; p+=curl(p*9.+t*.06)*.026*g*warp; vec2 u=g2(); p+=u*(.0008+.010*y*step(.55,h1(j+1500.)));
    if(length(p)<R)return; put(p,mix(WHITE,VIOLET,.8*h1(j+1200.)),(1.-x)*(.35+1.5*pow(h1(j+1800.),2.))); }
  else if(k<.925){ float x=ex()*.10*(.3+s); vec2 p=pol(a,R+x); p+=curl(p*4.+t*.05)*.05*min(x*8.,1.)*warp; if(length(p)<R)return; put(p,WHITE,.45); }
  else if(k<.955){ float j=floor(rnd()*300.),b=h1(j)*TAU,L=.1+.7*pow(h1(j+500.),3.)+.6*aud.w*h1(j+1300.); put(pol(b,R+rnd()*L),WHITE,(.35+.5*aud.w)*h1(j+900.)); }
  else dust(R*1.2,.45);
}
// 5 火の輪: 光の帯と火花
void scene5(){
  float k=rnd(),t=time;
  if(k<.52){ float j=floor(rnd()*110.),u=h1(j),x=rnd(),L=.5+3.6*h1(j+200.),a=h1(j+400.)*TAU+t*(.05+.12*h1(j+600.))+x*L;
    vec3 n=nz(pol(a,1.6)+j*.13+vec2(0.,t*.06)),m=nz(pol(a,5.)+j*.71-t*.1); float r=H*(.44+.34*u*u)+(n.x-.5)*(.34+.35*aud.x)*warp+(m.x-.5)*(.07+.30*aud.z)*warp;
    float w=step(.72,h1(j+800.)); r+=gauss()*mix(.0016,.012,w); if(r<.36*H)return;
    put(pol(a,r)*vec2(1.06,.96),mix(GOLD,WHITE,.15+.75*pow(h1(j+1000.),2.)),seg(x)*(.35+1.1*h1(j+1200.))); }
  else if(k<.66){ float j=floor(rnd()*900.),c=fract(t*(.10+.2*h1(j))+h1(j+1500.)),b=h1(j+3000.)*TAU,x=rnd(),v=(.25+1.3*h1(j+4500.))*(1.+.7*aux.x),q=c-x*.07; if(q<0.)return;
    float r=.44*H+v*(1.-exp(-q*2.2)); float a=b+q*(h1(j+6000.)-.2)*1.6; put(pol(a,r)+vec2(0.,.22*q*q),mix(WHITE,GOLD,min(c*2.,1.)),(1.-c)*(1.-x)*(1.5+3.*aux.x)); }
  else if(k<.93){ float a=TAU*rnd(),x=ex(); vec2 p=pol(a,.40*H+x*.17); p+=curl(p*2.1+t*.05)*.12*warp; p+=curl(p*5.3-t*.07)*.045*warp; p+=nz(p*12.).yz*.012*warp;
    float n=nz(p*3.+t*.03).x; if(rnd()>smoothstep(.2,.85,n)||length(p)<.34*H)return; put(p,mix(GOLD,VIOLET,.55*rnd()),.70); }
  else dust(.6*H,.6);
}
// 6 天球儀: 円と力線
void scene6(){
  float k=rnd(),t=time,R=.13*H;
  if(k<.36){ float j=floor(rnd()*30.),z=h1(j+50.),r=R*1.25+1.15*pow(h1(j),1.3),a=TAU*rnd(),o=h1(j+150.)*TAU+t*(z-.5)*.2; float sq=j<12.?1.:clamp(.25+.75*h1(j+250.)+.5*aud.y*sin(j*2.4),.08,1.1); r*=1.+.12*aud.x*sin(j*1.7);
    float dash=step(.70,h1(j+350.)); if(dash>.5&&fract(a*9.55+t*.1)>.5)return; vec2 p=pol(a,r); p.y*=sq; p=vec2(p.x*cos(o)-p.y*sin(o),p.x*sin(o)+p.y*cos(o)); vec2 g=g2(); if(length(p)<R)return;
    put(p+g*.0011,mix(GOLD,WHITE,.7*z),(.35+.6*h1(j+450.))*min(r*1.6,1.)); }
  else if(k<.74){ float j=floor(rnd()*150.),u=(h1(j)-.5)*2.,x=(rnd()*2.-1.); x=sign(x)*pow(abs(x),.8)*2.7; float ax=abs(x);
    float y=u*(.05+.36*warp*pow(ax,1.25))+.035*sin(ax*(3.+4.*h1(j+600.))-t*.4+u*9.)*min(ax,1.)+.16*aud.z*sin(ax*(9.+7.*h1(j+610.))-t*7.+u*5.)*min(ax,1.)*u; y+=sign(x)*.10*ax*ax*.35; vec2 g=g2(); if(ax<R)return;
    put(vec2(x,y)+g*.0011,mix(WHITE,VIOLET,.6*h1(j+700.)),(.25+.8*pow(h1(j+800.),2.))*exp(-ax*.45)*1.15); }
  else if(k<.80){ float a=TAU*rnd(); put(pol(a,R+ex()*.007),WHITE,.8); }
  else if(k<.90){ float j=floor(rnd()*420.); vec2 p=vec2((h1(j)-.5)*5.2,(h1(j+500.)-.5)*2.2),g=g2(); put(p+g*.0022*(.4+h1(j+900.)),WHITE,.35*pow(h1(j+1300.),2.)); }
  else { float x=ex(); vec2 p=pol(TAU*rnd()+t*.05,R+x*.22); p+=curl(p*3.)*.05*warp; if(length(p)<R)return; put(p,GOLD,.5); }
}
// 7 フラクタルの炎: 形の番号で別物になる
void scene7(){ if(rnd()<.07){ dust(0.,.5); return; }
  float n=1.+floor(h1(7.)*5.); vec2 p=vec2(rnd(),rnd())*2.-1.; float c=rnd();
  for(int i=0;i<26;i++){
    float q=rnd(),m=q<.46?0.:(q<.78?1.:2.),b=m*13.+20.,o=h1(b)*TAU+time*.025*(m-1.)+.45*(m<1.?aud.x:(m<2.?-aud.y:aud.z)),l=.62+.33*h1(b+1.)+.04*aud.x,e=l*(.70+.30*h1(b+2.));
    if(m>1.){l*=.55;e*=.55;} vec2 s=vec2(p.x*l,p.y*e); s=vec2(s.x*cos(o)-s.y*sin(o),s.x*sin(o)+s.y*cos(o))+(vec2(h1(b+3.),h1(b+4.))-.5)*1.7;
    float r2=dot(s,s)+1e-4,r=sqrt(r2),v=floor(h1(b+5.)*5.); vec2 f;
    if(v<1.)f=sin(s*1.3); else if(v<2.)f=s/(r2*.7+.35); else if(v<3.)f=vec2(s.x*sin(r2)-s.y*cos(r2),s.x*cos(r2)+s.y*sin(r2)); else if(v<4.)f=vec2((s.x-s.y)*(s.x+s.y),2.*s.x*s.y)/r; else f=s*4./(r2+4.);
    p=mix(s,f,clamp((.45+.55*h1(b+6.))*warp,0.,1.)); c=mix(c,m*.5,.5); }
  float o=TAU/n*floor(rnd()*n)+time*.02; p=p*.80+vec2(.10,.05); p=vec2(p.x*cos(o)-p.y*sin(o),p.x*sin(o)+p.y*cos(o))*H*vec2(1.12,.92); if(!(dot(p,p)<9.))return;
  put(p,c<.5?mix(GOLD,WHITE,c*2.):mix(WHITE,VIOLET,c*2.-1.),.50);
}
// 8 奇妙なアトラクター: 絹のような膜
void scene8(){ if(rnd()<.07){ dust(0.,.5); return; }
  float t=time; float a=(1.35+.65*h1(1.))*(h1(2.)<.5?-1.:1.)+.06*sin(t*.11)+.22*aud.x,b=(1.45+.60*h1(3.))*(h1(4.)<.5?-1.:1.)+.06*sin(t*.13+1.)-.20*aud.y,c=(.65+.75*h1(5.))*(h1(6.)<.5?-1.:1.)+.05*sin(t*.09+2.)+.22*aud.z,d=(.55+.65*h1(8.))*(h1(9.)<.5?-1.:1.)+.05*sin(t*.07+3.)-.2*aud.w;
  vec2 p=vec2(rnd(),rnd())*2.-1.,q=p; for(int i=0;i<30;i++){ q=p; p=vec2(sin(a*p.y)+c*cos(a*p.x),sin(b*p.x)+d*cos(b*p.y)); }
  float v=length(p-q)*.36; float o=t*.015; vec2 z=p*.50*H*warp; put(z*vec2(1.25,.92),v<.5?mix(VIOLET,WHITE,v*2.):mix(WHITE,GOLD,min(v*2.-1.,1.)),.50);
}
// 9 極彩の銀河群: 虹色の渦巻銀河、ガスの網、光条の星
vec3 hue(float h){ h=fract(h); vec3 a=.5+.5*cos(TAU*(h+vec3(0.,.67,.33))); a=a*a*vec3(1.,.85,1.15)+.03; // 標準の配色では虹の全色、ほかの配色ではその3色をめぐる
  float x=h*3.; vec3 b=x<1.?mix(GOLD,VIOLET,x):(x<2.?mix(VIOLET,WHITE,x-1.):mix(WHITE,GOLD,x-2.)); return mix(b,a,aux.y); }
vec2 star9(float j,float y){ return vec2((h1(j)-.5)*5.6,(h1(j+200.)-.5)*y); }
void scene9(){
  float k=rnd(),t=time;
  if(k<.45){ float j=floor(130.*pow(rnd(),2.1)),big=exp(-j*.16),R=(.030+.050*h1(j+100.)+.36*big)*H*(1.+.28*aud.x*h1(j+150.));
    vec2 c=star9(j+300.,2.2); if(j<4.)c=vec2((j-1.5)*.82+(h1(j+300.)-.5)*.45,(h1(j+500.)-.5)*1.05); c+=.03*vec2(sin(t*.05+j),cos(t*.043+j*2.));
    float kind=h1(j+700.),inc=.22+.75*h1(j+800.),o=h1(j+900.)*TAU,sg=h1(j+1000.)<.5?-1.:1.,h0=h1(j+1100.),spin=t*(.05+.10*h1(j+1200.))*sg; vec2 p; vec3 c3; float w;
    float u=rnd();
    if(u<.13){ p=g2()*.075; float l=length(p); c3=mix(vec3(1.,1.,1.),hue(h0+.08),clamp(l*5.,0.,1.)); w=.8; } // 中心のふくらみ
    else if(kind<.72){ // 渦巻き
      float n=2.+floor(h1(j+1300.)*3.),arm=floor(rnd()*n),x=pow(rnd(),.62),wind=(2.4+2.6*h1(j+1400.))*warp*(1.+.5*aud.y),d=gauss()*(.13+.16*x); if(rnd()<.42)d=gauss()*.75;
      float knot=h1(floor(x*26.)+arm*40.+j*131.+2000.); x*=1.+gauss()*.012; float a=arm/n*TAU+sg*wind*log(x+.10)+d+spin;
      p=pol(a,x)*(1.+.03*gauss()); p+=curl(p*4.5+j*3.)*.045*x; p+=curl(p*13.+j)*.012; float cl=exp(-d*d*26.); c3=mix(hue(h0+.30*x+.10*d),vec3(1.,1.,1.),.45*cl*step(.80,knot)); w=(.30+.95*cl*(.25+knot*knot))*(1.2-x); }
    else if(kind<.86){ // だ円銀河
      float x=ex()*.24; p=pol(TAU*rnd(),x); inc=.55+.4*h1(j+800.); c3=mix(vec3(1.,1.,1.),hue(h0+x*.35),min(x*3.,1.)); w=.6; }
    else { // 真横から見た円盤
      float x=gauss()*.42; p=vec2(x,gauss()*.05*exp(-x*x*3.)+gauss()*.012); inc=1.; if(abs(p.y)<.010&&abs(x)>.05&&rnd()<.85)return; c3=mix(hue(h0),hue(h0+.22),min(abs(x)*1.4,1.)); w=.75; }
    p.y*=inc; put(c+rot(p,o)*R,c3,w*(.85+1.2*big)*(1.+.6*aux.x)); }
  else if(k<.86){ // ガスの幕: 平面をノイズの勾配で折り畳む。重なった所が光る
    vec2 q=vec2((rnd()-.5)*6.2,(rnd()-.5)*3.),s0=vec2(t*.010,-t*.007),e=rot(q,.62); e+=curl(e*1.3+3.)*.20+curl(e*2.9+31.)*.055; // 先にねじって格子の向きを消す
    vec3 n=nz(e*1.2+s0),m=nz(rot(e,1.1)*2.7-s0*1.5+7.),o=nz(rot(e,2.3)*6.7+s0*2.+13.);
    vec2 p=q+(rot(n.yz,-.62)*(.200+.05*aud.x)+rot(m.yz,-1.72)*(.066+.03*aud.y)+rot(o.yz,-2.92)*(.0125+.012*aud.z))*warp;
    float den=n.x*.6+m.x*.4; if(rnd()>smoothstep(.22,.70,den)*.96+.04)return; vec2 g=g2();
    put(p+g*.0012,hue(n.x*1.05+q.x*.13+.20*m.x+h1(5.)),.34+.85*smoothstep(.42,.80,den)); }
  else if(k<.925){ // 光条のある星
    float j=floor(90.*pow(rnd(),1.6)),b=pow(h1(j+3000.),3.)+(j<7.?.7:0.); vec2 c=star9(j+3300.,2.2); float u=rnd(),L=(.008+.085*b)*(1.+1.4*aud.w); vec2 p;
    if(u<.35)p=g2()*(.0012+.0022*b); else { float x=ex()*.33,r=(floor(rnd()*6.)*TAU/6.)+.26; p=pol(r,x*L)+g2()*.0006; }
    float tw=.65+.35*sin(t*(1.+3.*h1(j+3600.))+j); put(c+p,mix(vec3(1.,1.,1.),hue(h1(j+3900.)),u<.35?.15:.65),(.25+.75*b)*tw); }
  else { // 遠くの星と銀河
    float j=floor(rnd()*5200.),z=h1(j+20000.); vec2 g=g2(); put(star9(j+5000.,2.4)+g*(.0009+.0030*step(.93,z)),mix(vec3(1.,1.,1.),hue(h1(j+15000.)),.35+.6*z),.30+1.1*z*z*z*z); }
}
