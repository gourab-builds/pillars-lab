#version 300 es
precision highp float;
precision highp sampler3D;
in vec2 vUV;
out vec4 fragColor;
uniform sampler3D uVolume;
uniform vec2 uResolution;
uniform vec3 uEye,uRight,uUp,uForward;
uniform float uDensity,uEmission,uExposure,uFocal;
uniform int uSteps,uPalette;

float hash(vec2 p){return fract(sin(dot(p,vec2(127.1,311.7)))*43758.5453123);}
vec3 starfield(vec3 ray){
vec2 uv=vec2(atan(ray.z,ray.x),asin(ray.y));vec3 col=vec3(.00012,.00018,.00025);
for(int i=0;i<3;i++){float n=i==0?135.:i==1?310.:650.;vec2 g=uv*n;vec2 id=floor(g);float h=hash(id+float(i)*19.1);vec2 pos=vec2(hash(id+9.7),hash(id+31.9))*.78+.11;float d=length(fract(g)-pos);float threshold=i==0?.994:i==1?.986:.965;float a=step(threshold,h);float rad=i==0?.055:i==1?.074:.10;float core=exp(-d*d/(rad*rad));float halo=exp(-d*d/(rad*rad*10.))*0.11;vec3 tint=mix(vec3(.37,.57,.88),vec3(1.,.79,.59),hash(id+2.1));col+=a*tint*(core+halo)*mix(.4,2.4,hash(id+7.9)); }
return col;
}
float hash3(vec3 p){p=fract(p*.1031);p+=dot(p,p.yzx+33.33);return fract((p.x+p.y)*p.z);}
float microNoise(vec3 p){vec3 i=floor(p),f=fract(p);f=f*f*(3.-2.*f);return mix(mix(mix(hash3(i),hash3(i+vec3(1,0,0)),f.x),mix(hash3(i+vec3(0,1,0)),hash3(i+vec3(1,1,0)),f.x),f.y),mix(mix(hash3(i+vec3(0,0,1)),hash3(i+vec3(1,0,1)),f.x),mix(hash3(i+vec3(0,1,1)),hash3(i+vec3(1,1,1)),f.x),f.y),f.z);}
vec2 hitBox(vec3 ro,vec3 rd){vec3 inv=1.0/(rd+vec3(1e-7));vec3 a=(-vec3(1.)-ro)*inv,b=(vec3(1.)-ro)*inv;vec3 lo=min(a,b),hi=max(a,b);return vec2(max(max(lo.x,lo.y),lo.z),min(min(hi.x,hi.y),hi.z));}
void main(){
vec2 p=vUV*2.-1.;p.x*=uResolution.x/uResolution.y;
vec3 ray=normalize(uForward*uFocal+uRight*p.x+uUp*p.y);
vec2 hit=hitBox(uEye,ray);vec3 stars=starfield(ray);
if(hit.y<max(0.,hit.x)){fragColor=vec4(pow(stars*.025,vec3(.65)),1.);return;}
float t0=max(hit.x,0.),endT=hit.y;float dt=(endT-t0)/float(uSteps);float t=t0+dt*(.35+.30*hash(gl_FragCoord.xy));
vec3 gasCol=vec3(.11,.47,.79),rimCol=vec3(1.0,.55,.26),dustCol=vec3(.12,.045,.018);
if(uPalette==1){gasCol=vec3(.63,.18,.095);rimCol=vec3(1.,.77,.31);dustCol=vec3(.26,.05,.024);}
if(uPalette==2){gasCol=vec3(.29,.22,.72);rimCol=vec3(.98,.46,.81);dustCol=vec3(.24,.07,.13);}
vec3 sum=vec3(0.);float tr=1.;
for(int i=0;i<240;i++){if(i>=uSteps||t>endT||tr<.013)break;vec3 wp=uEye+ray*t;vec4 v=texture(uVolume,wp*.5+.5);float dust=pow(v.r,1.08)*uDensity;float gas=v.g*uDensity;float rim=v.b;float tex=v.a;
if(dust>.015||rim>.007){float grain=microNoise(wp*143.0+vec3(17.4,3.7,9.3));float fil=1.-abs(2.*microNoise(wp*vec3(82.,156.,110.)+vec3(grain*2.6))-1.);float fib=pow(fil,2.);float surface=clamp(.48+grain*.85+fib*.35,.32,1.45);dust*=mix(1.,surface,smoothstep(.03,.45,dust)*.72);rim*=.53+.65*grain+.82*fib;tex=clamp(tex*.54+grain*.46,0.,1.);}
if(uSteps>170&&gas>.025){float wisp=microNoise(wp*vec3(69.,106.,58.)+vec3(tex*1.8));gas*=.75+.63*wisp;}
float absorption=dust*18.0+gas*1.25;float a=1.-exp(-absorption*dt);
vec3 light=dustCol*(.05+tex*.18)*dust*4.0;light+=gasCol*gas*(1.50+tex*2.85)*uEmission;
light+=mix(rimCol,vec3(1.0,.92,.78),smoothstep(.22,.7,rim))*rim*(10.5+7.8*tex)*uEmission;
sum+=tr*light*(1.-exp(-absorption*dt))/max(absorption,.001);tr*=1.-a;t+=dt;
}
vec3 hdr=sum+stars*tr*.65;
vec3 color=1.-exp(-hdr*uExposure*1.35);color=pow(max(color,0.),vec3(.78));
fragColor=vec4(color,1.);
}
