struct Drop{float4 pos:SV_POSITION;float3 world:TEXCOORD0;float2 uv:TEXCOORD1;float2 data:TEXCOORD2;};
Drop rainVS(uint v:SV_VertexID,uint id:SV_InstanceID){
 float2 seed=float2(id,weather[0].z);float t=weather[0].y;
 float3 a=float3(rand2(seed),rand2(seed+2),rand2(seed+41));
 float kind=rand2(seed+3)*dot(weather[1].xyz,float3(1,1,1));
 bool rain=kind<weather[1].x;
 bool snow=kind<weather[1].x+weather[1].y;
 float speed=(rain?23:snow?3:1.55)*(.7+.6*rand2(seed+12));
 float2 wind=weather[2].xy;
 float3 p=a*float3(42,36,42)+float3(wind.x,-speed,wind.y)*t;
 if(!rain)p.xz+=float2(sin(t*1.8+a.z*50),cos(t*2+a.x*27))*.72;
 float3 center=(eye.xyz+hero.xyz)*.5;
 p=center+(frac((p-center)/float3(42,36,42)+.5)-.5)*float3(42,36,42);
 float dist=length(eye.xyz-p);
 float size=(.6+rand2(seed+5))*(rain?.014:snow?.054:.035);
 float2 uv=float2(v==1||v==4||v==5,v>=2&&v!=4)*2-1;
 float3 side=normalize(float3(vp[0][0],vp[1][0],vp[2][0]));
 float3 up=normalize(float3(vp[0][1],vp[1][1],vp[2][1]));
 p+=side*uv.x*size+uv.y*(rain?float3(wind.x,-speed,wind.y)*.019:up*size);
 Drop o;o.pos=mul(float4(p,1),vp);o.world=p;o.uv=uv;o.data=float2(rain?0:snow?1:2,smoothstep(1,6,dist)*(1-smoothstep(31,49,dist)));
 if(o.data.y<.03)o.pos=float4(0,0,-1,1);return o;}
float4 rainPS(Drop i):SV_TARGET{
 clip(exposed(i.world,0)-.5);
 float3 c=i.data.x<.5?float3(.5,.63,.77):i.data.x<1.5?float3(.84,.9,1):weather[5].rgb*1.8;
 return float4(c*weather[4].w,saturate(1-dot(i.uv,i.uv))*i.data.y*(i.data.x<.5?.24:.92));}
