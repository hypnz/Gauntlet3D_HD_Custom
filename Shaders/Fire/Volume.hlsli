// The box proxy only bounds the ray interval. Density is evaluated in wick space.
struct FireRay {float4 pos:SV_POSITION;float3 world:TEXCOORD0;nointerpolation uint id:TEXCOORD1;};
float noise3(float3 p){
 float3 i=floor(p),u=frac(p);u*=u*(3-2*u);
 float2 xy=i.xy+float2(53,19)*i.z;
 float2 pair=0;
 [unroll]for(int j=0;j<2;j++){
 float2 k=xy+float2(53,19)*j;
 pair[j]=lerp(lerp(rand2(k),rand2(k+float2(1,0)),u.x),lerp(rand2(k+float2(0,1)),rand2(k+1),u.x),u.y);}
 return lerp(pair.x,pair.y,u.z);}
FireRay fireVS(uint v:SV_VertexID,uint id:SV_InstanceID){
 FireRay o;o.id=id;float4 a=fires[id*6],b=fires[id*6+1];
 float2 uv=float2(v==1||v==4||v==5,v>=2&&v!=4)*2-1;
 float3 side=normalize(float3(vp[0][0],vp[1][0],vp[2][0]));
 float3 up=normalize(float3(vp[0][1],vp[1][1],vp[2][1]));
 o.world=a.xyz+float3(0,b.x*.65,0)+side*uv.x*max(b.y,b.x*.8)+up*uv.y*b.x*.95;
 o.pos=mul(float4(o.world,1),vp);return o;}
float4 firePS(FireRay i):SV_TARGET{
 uint k=i.id*6;
 float4 wick=fires[k],shape=fires[k+1],wind=fires[k+2],rim=fires[k+3],mid=fires[k+4],hot=fires[k+5];
 float3 ray=normalize(i.world-eye.xyz);
 float h=shape.x,r=shape.y*.5,t=shape.w,seed=wick.w;
 float distanceToEye=length(eye.xyz-wick.xyz);
 float detail=min(wind.w-1,2*smoothstep(.011,.102,h/distanceToEye));
 float3 center=wick.xyz+float3(0,.5*h,0);
 float3 start=eye.xyz+ray*dot(center-eye.xyz,ray)-wick.xyz;
 float span=min(1.4*h,1.9*r/max(.1,length(ray.xz))+.14*h);
 int steps=5+int(detail*11);
 float dt=2*span/steps;
 float3 color=0;float trans=1;
 float2 bend=clamp(wind.xy*.052,-.43,.43)*h;
 float2 tip=float2(sin(seed+t*4.9)+.6*sin(t*9+seed),cos(seed+t*5.7))*.37*shape.z;
 [loop]for(int j=0;j<steps;j++){
 float3 p=start+ray*(dt*(j+.5)-span);
 float y=p.y/h;
 if(y<-.03||y>1.49)continue;
 float2 xz=(p.xz-bend*y*y)/r-tip*y*y;
 float3 pos=float3(xz*.65,y*3.5-t*3)+seed;
 float n=noise3(pos)-.5;
 float2 curl=float2(noise3(pos+float3(0,.37,0))-n-.5,n+.5-noise3(pos+float3(.37,0,0)));
 if(detail>.1)n+=(noise3(pos*2.23+t*.33)-.5)*.49*saturate(detail);
 if(detail>1)n+=(noise3(pos*4.61)-.5)*.21*(detail-1);
 float plume=noise3(float3(y*3-t*4,seed,t*.91))-.5;
 xz+=shape.z*y*(curl*1.55+float2(n+plume,n*.65-plume*.6));
 xz.x+=y*y*.24*sin(y*11-t*8+seed);
 float width=(.28+.67*smoothstep(-.05,.25,y))*saturate(1.13-y)+n*shape.z*y*.76;
 float fork=smoothstep(.5,.8,y)*smoothstep(.48,.95,sin(t*3+seed));
 float radial=length(float2(abs(xz.x)-fork*.25,xz.y));
 float density=saturate((width-radial)*3)*smoothstep(-.03,.04,y);
 float temp=saturate((width-radial)*1.46+.29*n+.14-.56*y+plume*.27);
 float3 rgb=lerp(rim.rgb,mid.rgb,smoothstep(.01,.44,temp));
 rgb=lerp(rgb,hot.rgb*float3(1,.93+.12*n,.72+.45*temp),smoothstep(.46,.93,temp));
 rgb=lerp(rgb,float3(.065,.17,.76),.76*(1-smoothstep(0,.12,y)));
 float absorb=1-exp(-density*dt*2.8/r);
 color+=trans*absorb*rgb*wind.z*(.19+.79*temp+.13*n);trans*=1-absorb;
 if(trans<.005)break;}
 clip(.998-trans);
 return float4(color/max(.001,1-trans),1-trans);}
FireRay cinderVS(uint v:SV_VertexID,uint id:SV_InstanceID){
 uint k=id/8*6;float4 a=fires[k],shape=fires[k+1],wind=fires[k+2];
 bool smoke=id%8<5;float t=frac(shape.w*(smoke?.41:.81)+rand2(float2(id,a.w)));
 float2 uv=float2(v==1||v==4||v==5,v>=2&&v!=4)*2-1;
 float3 side=normalize(float3(vp[0][0],vp[1][0],vp[2][0]));
 float3 up=normalize(float3(vp[0][1],vp[1][1],vp[2][1]));
 float2 drift=(wind.xy*.052+float2(sin(t*6+id+.28*sin(shape.w*5)),cos(t*3+a.w))*.16)*t;
 float3 p=a.xyz+float3(drift.x,.55+t*1.45,drift.y)*shape.x;
 float size=(smoke?.14+.26*t:.012)*shape.x;
 FireRay o;o.pos=mul(float4(p+size*(side*uv.x+up*uv.y),1),vp);o.id=id;o.world=float3(uv,t);return o;}
float4 cinderPS(FireRay i):SV_TARGET{
 uint k=i.id/8*6;float t=i.world.z;
 float falloff=saturate(1-dot(i.world.xy,i.world.xy))*(1-t)*smoothstep(0,.23,t);
 if(i.id%8<5)return float4(.31,.28,.25,falloff*fires[k+3].w*noise3(i.world*3+fireInfo.x));
 float cycle=floor(fires[k+1].w*.81+rand2(float2(i.id,fires[k].w)));
 clip(fires[k+4].w-rand2(float2(i.id,cycle)));
 return float4(lerp(fires[k+4].rgb,fires[k+3].rgb,t)*3,falloff);}

