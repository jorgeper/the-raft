#version 120
uniform vec2 res;
uniform float beat;
const float PI=3.14159265;
float scene,local;
mat2 rot(float a){return mat2(cos(a),-sin(a),sin(a),cos(a));}
float box(vec3 p,vec3 b){vec3 q=abs(p)-b;return length(max(q,0.))+min(max(q.x,max(q.y,q.z)),0.);}
float ring(vec3 p,float r,float w){return length(vec2(length(p.xz)-r,p.y))-w;}
vec2 closer(vec2 a,vec2 b){return a.x<b.x?a:b;}
vec2 map(vec3 p){
 if(scene<.5){
   vec3 q=p;q.z=mod(q.z+3.,6.)-3.;q.xy=rot(floor((p.z+3.)/6.)*.22)*q.xy;
   float a=atan(q.y,q.x);float k=6.28318/10.;a=mod(a+k*.5,k)-k*.5;
   q.xy=length(q.xy)*vec2(cos(a),sin(a));
   float rib=box(q-vec3(3.9,0.,0.),vec3(.34,1.38,.22));
   float wire=box(q-vec3(3.53,0.,0.),vec3(.028,1.28,.045));
   return closer(vec2(wire,2.),vec2(min(rib,5.-length(p.xy)),0.));
 }
 if(scene<1.5){
   p.yz=rot(.38)*p.yz;p.xz=rot(beat*.037)*p.xz;
   vec2 hit=vec2(length(p)-.69,2.);
   for(int i=0;i<5;i++){
     float j=float(i);p.xy=rot(.66+j*.14+sin(beat*.071+j)*.23)*p.xy;
     float r=1.15+j*.43;hit=closer(hit,vec2(ring(p,r,.075),0.));
     hit=closer(hit,vec2(ring(p-vec3(0.,.073,0.),r,.018),2.));
     float a=atan(p.z,p.x);float sector=6.28318/(12.+4.*j);
     vec3 q=vec3(length(p.xz)*cos(mod(a+sector*.5,sector)-sector*.5)-r,p.y,length(p.xz)*sin(mod(a+sector*.5,sector)-sector*.5));
     hit=closer(hit,vec2(box(q,vec3(.13,.14,.042)),1.));
     p.yz=rot(.71)*p.yz;
   }return hit;
 }
 vec3 q=p;
 if(scene>2.5){q.xy=rot(q.z*.13+beat*.03)*q.xy;q.z=mod(q.z+3.,6.)-3.;q.x=abs(q.x)-3.9;}
 else {q.xz=rot(beat*.035)*q.xz;q.yz=rot(.37)*q.yz;}
 float scale=1.;
 for(int i=0;i<5;i++){
   q=abs(q);if(q.x<q.y)q.xy=q.yx;if(q.x<q.z)q.xz=q.zx;if(q.y<q.z)q.yz=q.zy;
   q=2.*q-vec3(2.2,1.7,1.25);q.xy=rot(.23+.12*sin(beat*.055))*q.xy;scale*=2.;
 }
 float d=box(q,vec3(.94,.66,.68))/scale;
 return vec2(d,abs(q.y)>.58?2.:1.);
}
void main(){
 scene=min(3.,floor(beat/32.));local=mod(beat,32.);
 vec2 uv=(2.*gl_FragCoord.xy-res)/res.y;
 vec3 ro=vec3(0.,0.,-6.6),dir=normalize(vec3(uv,1.68));
 if(scene<.5||scene>2.5){ro=vec3(.45*sin(beat*.11),.38*cos(beat*.13),local*(scene<.5?.92:.72));dir.xy=rot(.17*sin(beat*.12))*dir.xy;}
 else {ro.z=-7.4+.8*sin(local*.15);dir.xy=rot(.14*sin(local*.15))*dir.xy;}
 vec3 cool=scene<1.5?vec3(.03,.74,1.):vec3(.18,.35,1.);
 vec3 hot=scene<1.5?vec3(1.,.36,.08):vec3(1.,.08,.46);
 float t=.01,g=0.;vec2 h=vec2(0.);
 for(int i=0;i<100;i++){
  vec3 p=ro+dir*t;h=map(p);if(h.y>1.5)g+=exp(-17.*abs(h.x))*.019;
  if(h.x<.0015+t*.00025||t>46.)break;t+=max(.001,h.x*.81);
 }
 vec3 col=vec3(.004,.007,.019);
 if(t<46.&&h.x<.03){
  vec3 p=ro+t*dir;vec2 e=vec2(.002,0.);vec3 n=normalize(vec3(map(p+e.xyy).x-map(p-e.xyy).x,map(p+e.yxy).x-map(p-e.yxy).x,map(p+e.yyx).x-map(p-e.yyx).x));
  vec3 l=normalize(vec3(-.55,.75,-.52));float nd=max(0.,dot(n,l));float rim=pow(1.-abs(dot(n,dir)),2.);
  col=mix(vec3(.036,.055,.085),cool*.6,nd)*(.32+nd)+hot*.85*rim+vec3(1.)*pow(max(0.,dot(reflect(dir,n),l)),32.);
  if(h.y>1.5)col=mix(cool,hot,.5+.5*sin(p.z*.53+beat*.095))*(1.65+.6*exp(-5.*fract(beat)));
  col*=exp(-.035*t);
 }
 col+=g*mix(cool,hot,.5+.5*sin(beat*.1+dir.y*2.));
 col*=1.-.28*min(1.,dot(uv,uv)*.35);
 col=pow(1.-exp(-col*1.35),vec3(.82));
 col*=smoothstep(0.,1.2,local)*(1.-smoothstep(30.5,32.,local));
 gl_FragColor=vec4(col,1.);
}
