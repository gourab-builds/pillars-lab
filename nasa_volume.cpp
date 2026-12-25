// Original volumetric renderer preprocessing. Geometry: NASA/STScI Pillars of Creation positioning model.
// Model credits Leah Hustak and Ralf Crawford (STScI). NASA 3D Resources: see README.
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <fstream>
#include <iostream>
#include <limits>
#include <string>
#include <thread>
#include <vector>
using namespace std;
inline float cl(float x){return max(0.f,min(1.f,x));}
inline float lerp(float a,float b,float t){return a+(b-a)*t;}
inline float sm(float a,float b,float x){float t=cl((x-a)/(b-a));return t*t*(3-2*t);}
inline uint32_t hash3(int x,int y,int z,uint32_t seed){uint32_t h=uint32_t(x)*374761393u+uint32_t(y)*668265263u+uint32_t(z)*2246822519u+seed; h=(h^(h>>13))*1274126177u;return h^(h>>16);}
inline float val(int x,int y,int z,uint32_t s){return (hash3(x,y,z,s)&0xffffff)/16777215.f;}
float noise(float x,float y,float z,uint32_t s){int i=floorf(x),j=floorf(y),k=floorf(z);float a=x-i,b=y-j,c=z-k;a=a*a*(3-2*a);b=b*b*(3-2*b);c=c*c*(3-2*c);
return lerp(lerp(lerp(val(i,j,k,s),val(i+1,j,k,s),a),lerp(val(i,j+1,k,s),val(i+1,j+1,k,s),a),b),lerp(lerp(val(i,j,k+1,s),val(i+1,j,k+1,s),a),lerp(val(i,j+1,k+1,s),val(i+1,j+1,k+1,s),a),b),c);}
float fbm(float x,float y,float z,uint32_t s,int n=5){float r=0,amp=.52f;for(int i=0;i<n;i++){r+=amp*noise(x,y,z,s+101*i);float a=x;x=2.01f*y+.15f*z+8.1f;y=-2.02f*a+.11f*z+2.4f;z=2.04f*z+.24f*a+4.7f;amp*=.49f;}return r;}
struct V{float x,y,z;};
int main(int argc,char**argv){
int N=argc>1?stoi(argv[1]):240;N=clamp(N,96,256);string src=argc>2?argv[2]:"source-data/nasa-pillars-positions.stl";string dst=argc>3?argv[3]:"assets/nasa-volume.rgba";const uint32_t seed=argc>4?stoul(argv[4]):32741;
size_t count=size_t(N)*N*N;
auto ix=[&](int x,int y,int z){return (size_t(z)*N+y)*N+x;};
int cpus=max(1u,min(10u,thread::hardware_concurrency()));auto parallel=[&](auto fn){vector<thread> threads;for(int k=0;k<cpus;k++)threads.emplace_back([&,k]{fn(k,cpus);});for(auto&t:threads)t.join();};
ifstream in(src,ios::binary);if(!in){cerr<<"Missing STL";return 1;}char header[80];uint32_t n=0;in.read(header,80);in.read(reinterpret_cast<char*>(&n),4);if(n>2000000||n<1)return 2;
vector<array<V,3>> tris;tris.reserve(n);array<float,3> lo={1e10f,1e10f,1e10f},hi={-1e10f,-1e10f,-1e10f};for(uint32_t i=0;i<n;i++){float a[12];uint16_t tag;in.read((char*)a,48);in.read((char*)&tag,2);array<V,3> t;for(int j=0;j<3;j++){float* p=a+3+j*3;V v={p[1],p[2],p[0]};t[j]=v;float vv[3]={v.x,v.y,v.z};for(int k=0;k<3;k++){lo[k]=min(lo[k],vv[k]);hi[k]=max(hi[k],vv[k]);}}tris.push_back(t);}
if(!in)return 3;float size=max({hi[0]-lo[0],hi[1]-lo[1],hi[2]-lo[2]});float norm=1.82f/size;float cx=(lo[0]+hi[0])*.5f,cy=(lo[1]+hi[1])*.5f,cz=(lo[2]+hi[2])*.5f;
// Observatory geometry is converted from Z-up STL to Y-up volume.
for(auto&t:tris)for(auto&v:t){v.x=(v.x-cx)*norm;v.y=(v.y-cy)*norm;v.z=(v.z-cz)*norm;}
cout<<"STL "<<n<<" triangles, normalized geometry "<<(hi[0]-lo[0])*norm<<" x "<<(hi[1]-lo[1])*norm<<" x "<<(hi[2]-lo[2])*norm<<endl;
vector<vector<float>> rays(size_t(N)*N);
float step=2.f/N;
for(auto&t:tris){
V a=t[0],b=t[1],c=t[2];float A=(b.x-a.x)*(c.y-a.y)-(b.y-a.y)*(c.x-a.x);if(fabsf(A)<1e-11f)continue;
int x0=max(0,int(floorf((min({a.x,b.x,c.x})+1)/step))),x1=min(N-1,int(ceilf((max({a.x,b.x,c.x})+1)/step)));
int y0=max(0,int(floorf((min({a.y,b.y,c.y})+1)/step))),y1=min(N-1,int(ceilf((max({a.y,b.y,c.y})+1)/step)));
for(int y=y0;y<=y1;y++)for(int x=x0;x<=x1;x++){float px=(x+.50013f)*step-1,py=(y+.50037f)*step-1;float U=((px-a.x)*(c.y-a.y)-(py-a.y)*(c.x-a.x))/A;float W=((b.x-a.x)*(py-a.y)-(b.y-a.y)*(px-a.x))/A;if(U>=0&&W>=0&&U+W<=1){float z=a.z+U*(b.z-a.z)+W*(c.z-a.z);rays[size_t(y)*N+x].push_back(z);}}
}
tris.clear();tris.shrink_to_fit();
vector<uint8_t> inside(count);uint64_t filled=0;int odd=0;for(int y=0;y<N;y++)for(int x=0;x<N;x++){auto&r=rays[size_t(y)*N+x];sort(r.begin(),r.end());r.erase(unique(r.begin(),r.end(),[](float a,float b){return fabsf(a-b)<1e-6f;}),r.end());if(r.size()%2)odd++;for(size_t k=1;k<r.size();k+=2){int za=clamp(int(ceilf((r[k-1]+1)/step-.5f)),0,N-1),zb=clamp(int(floorf((r[k]+1)/step-.5f)),0,N-1);for(int z=za;z<=zb;z++){inside[ix(x,y,z)]=1;filled++;}}}
cout<<"Filled "<<filled<<" interior cells; odd scanlines "<<odd<<endl;rays.clear();rays.shrink_to_fit();
// Euclidean signed distance to voxelized mesh boundary, via separable squared distance transform.
vector<float> dist(count,10000000.f);
parallel([&](int k,int stride){for(int z=k;z<N;z+=stride)for(int y=1;y<N-1;y++)for(int x=1;x<N-1;x++){size_t i=ix(x,y,z);if(z>0&&z<N-1){auto v=inside[i];if(v!=inside[ix(x+1,y,z)]||v!=inside[ix(x-1,y,z)]||v!=inside[ix(x,y+1,z)]||v!=inside[ix(x,y-1,z)]||v!=inside[ix(x,y,z+1)]||v!=inside[ix(x,y,z-1)])dist[i]=0;}}});
for(int axis=0;axis<3;axis++)parallel([&](int k,int stride){vector<float> f(N),d(N),bounds(N+1);vector<int> centers(N);for(int row=k;row<N*N;row+=stride){int a=row%N,b=row/N;auto loc=[&](int i){return axis==0?ix(i,a,b):axis==1?ix(a,i,b):ix(a,b,i);};for(int i=0;i<N;i++)f[i]=dist[loc(i)];int h=0;centers[0]=0;bounds[0]=-1e20f;bounds[1]=1e20f;for(int q=1;q<N;q++){float s;do{int p=centers[h];s=((f[q]+q*q)-(f[p]+p*p))/(2.f*(q-p));if(s<=bounds[h])h--;else break;}while(h>=0);if(h<0){h=0;centers[0]=q;bounds[0]=-1e20f;bounds[1]=1e20f;}else{h++;centers[h]=q;bounds[h]=s;bounds[h+1]=1e20f;}}h=0;for(int q=0;q<N;q++){while(bounds[h+1]<q)h++;int p=centers[h];d[q]=(q-p)*(q-p)+f[p];}for(int i=0;i<N;i++)dist[loc(i)]=d[i];}});
vector<float> dust(count),neb(count);vector<uint8_t> data(count*4);
parallel([&](int k,int stride){for(int z=k;z<N;z+=stride){float Z=(z+.5f)*step-1;for(int y=0;y<N;y++){float Y=(y+.5f)*step-1;for(int x=0;x<N;x++){float X=(x+.5f)*step-1;size_t i=ix(x,y,z);
float sd=sqrtf(max(dist[i],0.f))*step*(inside[i]?-1.f:1.f);
float warp=fbm(X*6,Y*6,Z*6,seed+81,4),med=fbm(X*15.1f,Y*15.1f,Z*15.1f,seed,5),fine=fbm(X*40,Y*40,Z*40,seed+111,4),tiny=noise(X*92,Y*92,Z*92,seed+119);
float ripple=(warp-.5f)*.145f+(med-.5f)*.082f+(fine-.5f)*.038f+(tiny-.5f)*.013f-.027f;
sd+=ripple;
float core=sm(.022f,-.028f,sd)*(0.69f+med*.38f+fine*.20f);float smoky=sm(.16f,.019f,sd)*sm(.31f,.71f,med)*.22f;
float dustD=cl(core+smoky);
float boundary=sm(1.f,.90f,abs(X))*sm(1.f,.90f,abs(Y))*sm(1.f,.90f,abs(Z));
dust[i]=cl(dustD*boundary);
float distort=fbm(X*3.4f,Y*3.4f,Z*3.4f,seed+91,5);
float cloud=fbm(X*4.1f+distort*1.8f,Y*5.0f-distort*1.3f,Z*5.5f+distort*2.1f,seed+412,6);
float fil=fbm(X*22.3f+warp*3.1f,Y*17.1f-med*2.5f,Z*8.7f+warp*2.8f,seed+707,5);float ridge=1.f-fabsf(2.f*noise(X*35+warp*5.f,Y*27+med*3.f,Z*22,seed+124)-1.f);float threads=powf(ridge,3.f);
float envelope=expf(-powf((X-.12f-.12f*Y)/.82f,2)-powf((Y-.03f)/.86f,2)-powf((Z+.16f)/.57f,2));
float gas=envelope*sm(.31f,.77f,cloud)*(.11f+1.6f*sm(.29f,.75f,fil))*(.43f+.75f*threads);
float ion=expf(-powf(max(sd,0.f)/.13f,2))*sm(.025f,.065f,sd)*(.11f+.95f*sm(.35f,.67f,fil));
gas+=ion*.18f;
neb[i]=cl(gas*boundary*(1-.90f*dustD));float appearance=cl(.35f*med+.31f*fine+.23f*tiny+.11f*threads);data[i*4+3]=uint8_t(appearance*255+.5f);
}}}});
cout<<"Dust/gas field generated"<<endl;
auto at=[&](int x,int y,int z){return x<0||y<0||z<0||x>=N||y>=N||z>=N?0.f:dust[ix(x,y,z)];};
parallel([&](int k,int stride){for(int z=k;z<N;z+=stride)for(int y=0;y<N;y++)for(int x=0;x<N;x++){size_t i=ix(x,y,z);float d=dust[i],g=neb[i],detail=data[i*4+3]/255.f;float shadow=0;for(int s=1;s<=16;s++)shadow+=at(x+int(s*.64f),y+s,z+int(s*.33f))*.10f;
float grad=max(0.f,d-at(x+1,y+2,z+1));float skin=expf(-powf((d-.20f)/.15f,2))*sm(.02f,.1f,d);
float rim=cl((grad*1.30f+skin*.30f)*expf(-shadow*3.6f)*(.26f+detail*1.72f));
data[i*4]=uint8_t(d*255+.5f);data[i*4+1]=uint8_t(g*255+.5f);data[i*4+2]=uint8_t(rim*255+.5f);
}});
ofstream out(dst,ios::binary);out.write(reinterpret_cast<char*>(data.data()),data.size());cout<<"Saved "<<N<<"^3 RGBA ("<<data.size()<<" bytes)"<<endl;return out?0:4;}
