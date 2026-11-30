// Portable CPU renderer. The output is a top-down 0x00RRGGBB framebuffer.
#include <math.h>
#include <stdint.h>
#include <stdlib.h>
#define W 480
#define H 270
#define TAU 6.28318530718f
typedef struct { float x,y,z; } V;
typedef struct { float x,y,z,r,g,b; } Vertex;
static uint32_t pixels[H][W];
static float depth[H][W], wave[4096];
static unsigned char angle_map[H][W], distance_map[H][W], mist[H][W];
static V v(float x,float y,float z){return (V){x,y,z};}
static V add(V a,V b){return v(a.x+b.x,a.y+b.y,a.z+b.z);}
static V sub(V a,V b){return v(a.x-b.x,a.y-b.y,a.z-b.z);}
static V mul(V a,float k){return v(a.x*k,a.y*k,a.z*k);}
static float dot(V a,V b){return a.x*b.x+a.y*b.y+a.z*b.z;}
static V cross(V a,V b){return v(a.y*b.z-a.z*b.y,a.z*b.x-a.x*b.z,a.x*b.y-a.y*b.x);}
static V unit(V a){float d=dot(a,a);return d>.0000001f?mul(a,1.f/__builtin_sqrtf(d)):v(0,0,1);}
static float sine(float a){return wave[(unsigned)(int)(a*(4096.f/TAU))&4095];}
static float cosine(float a){return sine(a+TAU*.25f);}
static float clamp(float x){return x<0?0:x>1?1:x;}
static float sq(float x){return x*x;}
static int chan(float x){return (int)(255*clamp(x));}
static uint32_t rgb(float r,float g,float b){return (chan(r)<<16)|(chan(g)<<8)|chan(b);}
static void init_render(void){
 for(int i=0;i<4096;i++)wave[i]=(float)sin(i*TAU/4096);
 for(int y=0;y<H;y++)for(int x=0;x<W;x++){
  float u=(x-W*.5f)/H,w=(y-H*.5f)/H,d=__builtin_sqrtf(u*u+w*w+.00001f);
  angle_map[y][x]=(unsigned char)(int)(128+atan2(w,u)*128/3.141593);
  distance_map[y][x]=(unsigned char)(int)(39/(d+.04f));
  mist[y][x]=(unsigned char)(255*clamp(d*1.4f));
 }
}
static V ice,fire;static float time_s,kick,turn_x,turn_y,fade;
static V rotate(V p){
 float x=p.x*cosine(turn_y)+p.z*sine(turn_y),z=p.z*cosine(turn_y)-p.x*sine(turn_y);
 return v(x,p.y*cosine(turn_x)-z*sine(turn_x),z*cosine(turn_x)+p.y*sine(turn_x));
}
static Vertex project(V p,V n,float material){
 p=rotate(p);n=rotate(n);
 float iz=1/(6.4f-p.z),rim=sq(1-clamp(n.z));
 float lam=clamp(-.47f*n.x+.75f*n.y+.45f*n.z);
 // Reflected strip lights: narrow white ribbons over colored metal.
 float rx=2*n.z*n.x,ry=2*n.z*n.y;
 float band=clamp(1-5*fabsf(ry+.28f*rx-.36f));
 float pin=clamp(1-2.6f*fabsf(rx+.54f))*clamp(1-3*fabsf(ry-.5f));
 float a=(.11f+.48f*lam+.40f*rim)*material,b=(.10f+.72f*clamp(rx+.2f)+.33f*rim)*(1.2f-.3f*material);
 float white=.66f*sq(sq(band))+.85f*sq(pin);
 V c=add(add(mul(ice,a),mul(fire,b)),v(white,white,white));
 return (Vertex){W*.5f+p.x*(H*1.12f)*iz,H*.5f-p.y*(H*1.12f)*iz,iz,c.x,c.y,c.z};
}
static void triangle(Vertex a,Vertex b,Vertex c){
 float dx=b.x-a.x,dy=b.y-a.y,ex=c.x-a.x,ey=c.y-a.y,det=dx*ey-dy*ex;
 if(fabsf(det)<.001f)return;
 int x0=(int)fmaxf(0,floorf(fminf(a.x,fminf(b.x,c.x)))),x1=(int)fminf(W-1,ceilf(fmaxf(a.x,fmaxf(b.x,c.x))));
 int y0=(int)fmaxf(0,floorf(fminf(a.y,fminf(b.y,c.y)))),y1=(int)fminf(H-1,ceilf(fmaxf(a.y,fmaxf(b.y,c.y))));
 float du=ey/det,dv=-dy/det;
 for(int y=y0;y<=y1;y++){
  float u=((x0+.5f-a.x)*ey-(y+.5f-a.y)*ex)/det;
  float f=(dx*(y+.5f-a.y)-dy*(x0+.5f-a.x))/det;
  for(int x=x0;x<=x1;x++,u+=du,f+=dv){
   if(u<0||f<0||u+f>1)continue;
   float k=1-u-f,z=k*a.z+u*b.z+f*c.z;if(z<=depth[y][x])continue;
   depth[y][x]=z;pixels[y][x]=rgb(fade*(k*a.r+u*b.r+f*c.r),fade*(k*a.g+u*b.g+f*c.g),fade*(k*a.b+u*b.b+f*c.b));
  }
 }
}
#define GRID 27
typedef struct {V p,n; float f;} Sample;
static Sample field[GRID][GRID][GRID];
static Vertex edge(Sample a,Sample b){
 float k=(1-a.f)/(b.f-a.f);
 return project(add(a.p,mul(sub(b.p,a.p),k)),unit(add(a.n,mul(sub(b.n,a.n),k))),1);
}
static void tetra(Sample **s,const int *idx){
 Sample *in[4],*out[4];int i=0,o=0;
 for(int j=0;j<4;j++){Sample *p=s[idx[j]];if(p->f>1)in[i++]=p;else out[o++]=p;}
 if(!i||!o)return;
 if(i==2){
  Vertex a=edge(*in[0],*out[0]),b=edge(*in[0],*out[1]),c=edge(*in[1],*out[0]),d=edge(*in[1],*out[1]);
  triangle(a,b,c);triangle(b,c,d);return;
 }
 Sample *single=i==1?in[0]:out[0];Sample **others=i==1?out:in;
 triangle(edge(*single,*others[0]),edge(*single,*others[1]),edge(*single,*others[2]));
}
static void mercury(float spread){
 V balls[6];
 for(int i=0;i<6;i++){
  float a=time_s*(.75f+.09f*i)+i*2.4f;
  balls[i]=v(spread*1.23f*sine(a),spread*1.15f*cosine(1.37f*a+i),spread*.93f*sine(1.16f*a-i));
 }
 for(int z=0;z<GRID;z++)for(int y=0;y<GRID;y++)for(int x=0;x<GRID;x++){
  Sample *s=&field[z][y][x];s->p=v((x-13)*.195f,(y-13)*.195f,(z-13)*.195f);s->n=v(0,0,0);s->f=0;
  for(int i=0;i<6;i++){
   V d=sub(s->p,balls[i]);float inv=1/(.04f+dot(d,d)),w=(.29f+.055f*kick)*inv;
   s->f+=w;s->n=add(s->n,mul(d,w*inv));
  }
 }
 static const int tet[6][4]={{0,1,3,7},{0,3,2,7},{0,2,6,7},{0,6,4,7},{0,4,5,7},{0,5,1,7}};
 for(int z=0;z<GRID-1;z++)for(int y=0;y<GRID-1;y++)for(int x=0;x<GRID-1;x++){
  Sample *s[8];int inside=0;
  for(int j=0;j<8;j++){s[j]=&field[z+(j>>2)][y+((j>>1)&1)][x+(j&1)];inside+=s[j]->f>1;}
  if(inside&&inside<8)for(int j=0;j<6;j++)tetra(s,tet[j]);
 }
}
#define SEG 144
#define SIDE 14
static Vertex surface[SEG][SIDE];
static V path(float a,int mode){
 if(mode==0){float r=1.37f+.60f*cosine(3*a);return v(r*cosine(2*a),r*sine(2*a),.76f*sine(3*a));}
 float r=2.05f+.12f*sine(8*a+time_s);return v(r*cosine(a),r*sine(a),.36f*sine(3*a+time_s));
}
static void weave(int mode){
 for(int i=0;i<SEG;i++){
  float a=i*TAU/SEG;V p=path(a,mode),t=unit(sub(path(a+.01f,mode),path(a-.01f,mode)));
  V u=unit(cross(t,v(0,0,1))),w=cross(t,u);
  for(int j=0;j<SIDE;j++){
   float b=j*TAU/SIDE+(mode?4*a+time_s:0);
   V n=add(mul(u,cosine(b)),mul(w,sine(b)));
   float tube=(mode?.11f:.25f)+.055f*kick+.035f*sine(12*a-time_s*4);
   surface[i][j]=project(add(p,mul(n,tube)),n,.83f+.28f*cosine(9*a-time_s));
  }
 }
 for(int i=0;i<SEG;i++)for(int j=0;j<SIDE;j++){
  int k=(i+1)%SEG,l=(j+1)%SIDE;triangle(surface[i][j],surface[k][j],surface[k][l]);triangle(surface[i][j],surface[k][l],surface[i][l]);
 }
}
static void background(int act){
 int scroll=(int)(time_s*(act==2?106:56)),spin=(int)(time_s*7);
 for(int y=0;y<H;y++)for(int x=0;x<W;x++){
  int a=angle_map[y][x]+spin,d=distance_map[y][x]+scroll;
  int bend=(int)(16*sine(a*.0736f+time_s*.48f));
  int ring=(d+bend)&63,rail=(a+(d>>2))&31;
  float f=mist[y][x]/255.f,grid=(ring<2?.55f:0)+(rail<2?.32f:0);
  float glow=clamp(1-__builtin_abs(31-ring)/31.f);
  float k=(.04f+grid+.16f*glow)*f*(act==2?1:.46f);
  float h=.5f+.5f*sine(a*.049f+time_s*.6f);
  pixels[y][x]=rgb(fade*(.014f+k*(ice.x*h+fire.x*(1-h))),fade*(.015f+k*(ice.y*h+fire.y*(1-h))),fade*(.038f+k*(ice.z*h+fire.z*(1-h))));
  depth[y][x]=0;
 }
}
static void spark(int x,int y,float power,V c){
 if((unsigned)x>=W||(unsigned)y>=H)return;
 uint32_t q=pixels[y][x];pixels[y][x]=rgb(((q>>16)&255)/255.f+c.x*power,((q>>8)&255)/255.f+c.y*power,(q&255)/255.f+c.z*power);
}
static void particles(void){
 unsigned seed=7193;
 for(int i=0;i<145;i++){
  seed=seed*1664525u+1013904223u;float x=((seed>>16)/65536.f-.5f)*15;
  seed=seed*1664525u+1013904223u;float y=((seed>>16)/65536.f-.5f)*9;
  float q=i*.618034f-time_s*.17f,z=.45f+8*(q-floorf(q)),iz=1/z;
  int px=(int)(W*.5f+H*x*iz),py=(int)(H*.5f+H*y*iz);
  if((unsigned)px>=W||(unsigned)py>=H||depth[py][px]>iz)continue;
  float k=fade*clamp(iz)*(.5f+.5f*kick);V c=i%3?ice:fire;
  spark(px,py,k+.20f*fade,c);if(k>.38f)for(int j=1;j<4;j++){spark(px+j,py,k/(j+1),c);spark(px-j,py,k/(j+1),c);spark(px,py+j,k/(2*j),c);spark(px,py-j,k/(2*j),c);}
 }
}
// Each gate advances past the viewer. Clip against the near plane before
// projection by retiring whole gates as they reach the camera.
static void gates(void){
 for(int i=0;i<14;i++){
  float q=i-time_s*2.2f;
  float z=1.1f+1.9f*(q-14*floorf(q/14));
  for(int k=0;k<12;k++){
   Vertex strip[4];
   for(int j=0;j<4;j++){
    float a=(k+(j&1)*.91f)*TAU/12+z*.105f+time_s*.25f;
    float r=(j<2?2.05f:2.14f)*(1+.035f*kick);
    float x=r*cosine(a)+.72f*sine(z*.26f+time_s*.5f);
    float y=r*sine(a)+.55f*cosine(z*.30f+time_s*.52f);
    V c=mul((k+i)%3?ice:fire,2.1f/(1+.13f*z));
    strip[j]=(Vertex){W*.5f+H*x/z,H*.5f+H*y/z,1/z,c.x,c.y,c.z};
   }
   triangle(strip[0],strip[1],strip[2]);triangle(strip[1],strip[2],strip[3]);
  }
 }
}
#define BW (W/6)
#define BH (H/6)
static V bloom[BH][BW];
static void halation(void){
 for(int y=0;y<BH;y++)for(int x=0;x<BW;x++){
  V sum=v(0,0,0);
  for(int j=0;j<6;j+=2)for(int i=0;i<6;i+=2){
   uint32_t q=pixels[y*6+j][x*6+i];V c=v((q>>16)/255.f,((q>>8)&255)/255.f,(q&255)/255.f);
   sum=add(sum,mul(c,clamp((c.x+c.y+c.z-1.18f)*.7f)));
  }
  bloom[y][x]=mul(sum,1/9.f);
 }
 for(int y=1;y<BH-1;y++)for(int x=1;x<BW-1;x++){
  V light=v(0,0,0);
  for(int j=-1;j<=1;j++)for(int i=-1;i<=1;i++)light=add(light,mul(bloom[y+j][x+i],(2-__builtin_abs(i))*(2-__builtin_abs(j))/24.f));
  for(int j=0;j<6;j++)for(int i=0;i<6;i++)spark(x*6+i,y*6+j,1,light);
 }
}
static void render(double seconds){
 time_s=(float)seconds;int act=(int)seconds/16;if(act>3)act=3;
 float local=time_s-16*act,phase=time_s*2-floorf(time_s*2);kick=sq(1-phase)*(1-phase);
 fade=clamp(local*2.5f)*clamp((16-local)*1.8f);
 ice=act<2?v(.08f,.88f,1):v(.55f,.22f,1);
 fire=act==1?v(.96f,.18f,.5f):v(1,.48f,.09f);
 turn_y=time_s*.69f;turn_x=.32f+.65f*sine(time_s*.39f);
 background(act);
 if(act==0||act==3)mercury(act==3?.83f:1.08f+.20f*sine(time_s*.81f));
 if(act==1)weave(0);
 if(act==2)gates();
 if(act==3)weave(1);
 particles();
 halation();
}
