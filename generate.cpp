#include <algorithm>
#include <cmath>
#include <cstdint>
#include <fstream>
#include <iostream>
#include <thread>
#include <vector>
using namespace std;
inline float clamp01(float x){return max(0.f,min(1.f,x));}
inline float mixf(float a,float b,float t){return a+(b-a)*t;}
inline float sm(float a,float b,float x){float t=clamp01((x-a)/(b-a));return t*t*(3-2*t);}
inline uint32_t hash3(int x,int y,int z,uint32_t seed){uint32_t h=uint32_t(x)*374761393u+uint32_t(y)*668265263u+uint32_t(z)*2246822519u+seed; h=(h^(h>>13))*1274126177u; return h^(h>>16);}
inline float val(int x,int y,int z,uint32_t s){return (hash3(x,y,z,s)&0xffffff)/16777215.f;}
float noise(float x,float y,float z,uint32_t s){int i=floorf(x),j=floorf(y),k=floorf(z);float a=x-i,b=y-j,c=z-k;a=a*a*(3-2*a);b=b*b*(3-2*b);c=c*c*(3-2*c);
return mixf(mixf(mixf(val(i,j,k,s),val(i+1,j,k,s),a),mixf(val(i,j+1,k,s),val(i+1,j+1,k,s),a),b),mixf(mixf(val(i,j,k+1,s),val(i+1,j,k+1,s),a),mixf(val(i,j+1,k+1,s),val(i+1,j+1,k+1,s),a),b),c);}
float fbm(float x,float y,float z,uint32_t s,int n=5){float r=0,amp=.51f;for(int i=0;i<n;i++){r+=amp*noise(x,y,z,s+101*i);float a=x; x=2.03f*y+.17f*z+8.1f;y=-2.01f*a+.13f*z+2.4f;z=2.04f*z+.21f*a+4.7f;amp*=.5f;}return r;}
struct Pillar {float x,z,top,w,lean,curve;};
const Pillar P[]={{-.45f,.10f,.74f,.245f,.45f,.115f},{.08f,-.25f,.38f,.195f,.42f,-.085f},{-.81f,-.22f,.14f,.16f,.22f,.055f}};
float distanceToPillar(float x,float y,float z,const Pillar&p){
float t=clamp01((y+1.f)/(p.top+1.f));
float cx=p.x+p.lean*t+p.curve*sinf(6.1f*t);float cz=p.z+.07f*sinf(t*6.6f);
float rad=p.w*(1.09f-.45f*t+.12f*sinf(t*17.f)+.09f*cosf(t*28.f));
float cap=1.f-sm(.80f,1.03f,t)*.51f;
rad*=cap;
float r=sqrtf((x-cx)*(x-cx)+(z-cz)*(z-cz)*1.20f);
float dy=max(y-p.top,0.f);float above=sqrtf(r*r+(dy*1.5f)*(dy*1.5f));
return above-rad;
}
int main(int argc,char**argv){
int N=argc>1?stoi(argv[1]):144;N=clamp(N,64,192);string out=argc>2?argv[2]:"assets/nebula.rgba";uint32_t seed=argc>3?stoul(argv[3]):20261225;
const size_t count=size_t(N)*N*N;vector<float> dust(count),gas(count),detail(count);vector<uint8_t> rgba(count*4);
int workers=max(1u,min(10u,thread::hardware_concurrency())); vector<thread> ts;
auto index=[&](int x,int y,int z){return (size_t(z)*N+y)*N+x;};
for(int k=0;k<workers;k++)ts.emplace_back([&,k]{for(int z=k;z<N;z+=workers){float Z=(2.f*z/(N-1)-1.f);for(int y=0;y<N;y++){float Y=(2.f*y/(N-1)-1.f);for(int x=0;x<N;x++){float X=(2.f*x/(N-1)-1.f);size_t i=index(x,y,z);
float f=fbm(X*5.2f+4,Y*5.2f,Z*5.2f,seed,6), fine=fbm(X*16.f,Y*16.f,Z*16.f,seed+87,4); float grit=fbm(X*35.f,Y*35.f,Z*35.f,seed+245,3);
float wx=X+.12f*(noise(X*3.8f,Y*4.8f,Z*4.f,seed+13)-.5f), wz=Z+.15f*(noise(X*6.f,Y*3.5f,Z*4.2f,seed+22)-.5f);
float dist=10.f;for(auto &p:P)dist=min(dist,distanceToPillar(wx,Y,wz,p));
float base=sqrtf(powf((X+.36f)/.66f,2)+powf((Y+1.03f)/.33f,2)+powf((Z+.03f)/.39f,2))-1.f;dist=min(dist,base*.17f);
dist+=(f-.49f)*.44f+(fine-.5f)*.18f+(grit-.5f)*.08f;
float edges=sm(1.0f,.89f,abs(X))*sm(1.0f,.89f,abs(Y))*sm(1.0f,.89f,abs(Z));
float d=sm(.055f,-.046f,dist)*(0.58f+0.54f*sm(.13f,.8f,fine))*(.79f+.37f*grit);d*=edges;
float swirl=fbm(X*2.6f+2.4f*noise(X*1.9f,Y*2.1f,Z*2.0f,seed+91),Y*3.8f-1.9f,Z*3.4f+1.7f*noise(X*3,Y*2,Z*2,seed+33),seed+91,5);
float blueShape=expf(-powf((X-.16f-.16f*Y)/.88f,2)-powf((Y-.02f)/.93f,2)-powf((Z+.12f)/.78f,2));
float filament=sm(.38f,.7f,fine)*(.65f+.7f*grit);float g=blueShape*sm(.31f,.69f,swirl)*(.28f+1.08f*filament);
g+=.12f*expf(-powf(dist/.18f,2))*sm(.32f,.65f,fine);
dust[i]=clamp01(d);gas[i]=clamp01(g*edges*(1-.82f*d));detail[i]=clamp01(.60f*fine+.40f*grit);
}}}});
for(auto &t:ts)t.join();ts.clear();
auto at=[&](int x,int y,int z){if(x<0||y<0||z<0||x>=N||y>=N||z>=N)return 0.f;return dust[index(x,y,z)];};
for(int k=0;k<workers;k++)ts.emplace_back([&,k]{for(int z=k;z<N;z+=workers)for(int y=0;y<N;y++)for(int x=0;x<N;x++){size_t i=index(x,y,z);float d=dust[i];float shadow=0;
for(int s=1;s<=11;s++)shadow+=at(x+int(s*.46f),y+s,z-int(s*.24f))*.1f;
float surf=(max(0.f,d-at(x+2,y+3,z-1))*1.24f)+(.22f*expf(-powf((d-.24f)/.15f,2))*sm(.025f,.12f,d));
float rim=clamp01(surf*expf(-shadow*3.7f)*(0.28f+detail[i]*1.3f));
rgba[i*4]=uint8_t(clamp01(d)*255+.5f);rgba[i*4+1]=uint8_t(gas[i]*255+.5f);rgba[i*4+2]=uint8_t(rim*255+.5f);rgba[i*4+3]=uint8_t(detail[i]*255+.5f);
}});
for(auto&t:ts)t.join();
ofstream file(out,ios::binary);file.write(reinterpret_cast<char*>(rgba.data()),rgba.size());if(!file)return 2;cout<<"Baked "<<N<<"^3 RGBA voxels ("<<rgba.size()<<" bytes) to "<<out<<"\n";
}
