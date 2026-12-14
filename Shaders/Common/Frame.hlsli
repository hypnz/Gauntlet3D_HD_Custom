cbuffer State : register(b0){
 row_major float4x4 vp,lightVP;
 float4 eye,hero;
float4 sun,ambient,sunColor,contact,sky,ground;
float4 grade,post,features,shadows,weather[24];
row_major float4x4 inverseVP,nearShadow,roofVP;
float4 recipes[95],response[19],fireInfo,fires[300];row_major float4x4 oldVP;float4 oldHero,oldWind,aa,screen,renderOpts,quality,extra;row_major float4x4 atlasVP[30];float4 fieldOrigin,fogZone,semantic[19];uint4 gridLights[256];
};
static const int MAT_SOIL=0,MAT_STONE=1,MAT_TIMBER=2,MAT_BRICK=3,MAT_VEGETATION=4,MAT_METAL=5,MAT_GRAVEL=6,MAT_WALL=7,MAT_PATH=8,MAT_DIRT=9,MAT_MUD=10,MAT_EMISSIVE=11,MAT_FABRIC=12,MAT_LEATHER=13,MAT_TRIM=14,MAT_SKIN=15,MAT_HAIR=16,MAT_GLASS=17,MAT_WATER=18,MAT_FIRE=19,MAT_IMPORTED=20;
 int category(int id){return id>=19?MAT_IMPORTED:int(semantic[clamp(id,0,18)].x);}
struct Instance { row_major float4x4 world;float4 params,base,factors,maps,emission;row_major float4x4 previous; };
struct Lamp {float4 positionRange,colorPower,cone,attenuation;};
StructuredBuffer<float4> joints:register(t2);
StructuredBuffer<Instance> items:register(t3);
StructuredBuffer<Lamp> lamps:register(t4);
Texture2DArray maps:register(t0);
Texture2D<float> depthMap:register(t1);
SamplerState wrap7:register(s0);
SamplerComparisonState cmp:register(s1);
struct Input{float3 p:POSITION;float3 n:NORMAL;float2 uv:TEXCOORD0;float4 tint:COLOR;float2 id:TEXCOORD1;float4 weights:TEXCOORD2;float4 jointIds:TEXCOORD3;};
struct V{float4 pos:SV_POSITION;float3 p:TEXCOORD0;float3 n:TEXCOORD1;float2 uv:TEXCOORD2;float4 tint:COLOR;nointerpolation int id:TEXCOORD3;nointerpolation uint idx:TEXCOORD4;float4 prev:TEXCOORD5;};
float3 rotate(float3 v){float s=sin(hero.w),c=cos(hero.w);return float3(c*v.x+s*v.z,v.y,c*v.z-s*v.x);}
#ifdef WORLD_PASS
#include "Materials/Current.hlsli"
#else
#include "../Materials/Current.hlsli"
#endif
V mainVS(Input a,uint instance:SV_InstanceID){
 V o;o.idx=instance;o.p=a.p;o.n=a.n;
 if(a.id.y>0){int i=3*((int)a.id.y-1);float4 p=float4(a.p,1);
 o.p=rotate(float3(dot(p,joints[i]),dot(p,joints[i+1]),dot(p,joints[i+2])))+hero.xyz;
 o.n=rotate(mul(float3x3(joints[i].xyz,joints[i+1].xyz,joints[i+2].xyz),a.n));}
Instance mesh=items[instance];
 if(mesh.params.y>=0){
 o.p=0;o.n=0;
 [unroll]for(int k=0;k<4;k++){
 uint j=3*(uint)(mesh.params.y+a.jointIds[k]);
 float3x4 basisJoint=float3x4(joints[j],joints[j+1],joints[j+2]);
 o.p+=mul(basisJoint,float4(a.p,1))*a.weights[k];
 o.n+=mul(basisJoint,float4(a.n,0))*a.weights[k];}}
o.p=mul(float4(o.p,1),mesh.world).xyz;
float3x3 basis=(float3x3)mesh.world;
float3x3 adj=float3x3(cross(basis[1],basis[2]),cross(basis[2],basis[0]),cross(basis[0],basis[1]));
o.n=mul(o.n,adj)*sign(determinant(basis));
 o.uv=a.uv;o.id=(int)mesh.params.x;o.tint=a.tint;if(weather[0].x>0&&o.id>=0&&o.id<19)o.p.xz+=response[o.id].y*weather[2].xy*sin(weather[0].y*3+o.p.y+o.p.z)*saturate(a.uv.y);if(category(o.id)==MAT_WATER)o.p.y+=swell(o.p.xz,weather[0].y).x;
 o.pos=mul(float4(o.p,1),vp);
 float3 last=a.p;
 if(a.id.y>0){int j=int(screen.w)+3*((int)a.id.y-1);float4 local=float4(a.p,1);
 last=float3(dot(local,joints[j]),dot(local,joints[j+1]),dot(local,joints[j+2]));
 float s=sin(oldHero.w),c=cos(oldHero.w);last=float3(c*last.x+s*last.z,last.y,c*last.z-s*last.x)+oldHero.xyz;}
 if(mesh.params.y>=0){last=0;
 [unroll]for(int l=0;l<4;l++){uint j=(uint)screen.w+3*(uint)(mesh.params.y+a.jointIds[l]);
 last+=mul(float3x4(joints[j],joints[j+1],joints[j+2]),float4(a.p,1))*a.weights[l];}}
 last=mul(float4(last,1),mesh.previous).xyz;
 if(weather[0].x>0&&o.id>=0&&o.id<19)last.xz+=response[o.id].y*oldWind.xy*sin(oldWind.w*3+last.y+last.z)*saturate(a.uv.y);
 if(category(o.id)==MAT_WATER)last.y+=swell(last.xz,oldWind.w).x;
 o.prev=mul(float4(last,1),oldVP);return o;
}
float3 linearColor(float3 x){x=saturate(x);return lerp(x/12.92,pow((x+.055)/1.055,2.4),step(.04045,x));}
float4 albedo(V i){
 Instance m=items[i.idx];float4 v=m.base*i.tint;
 if(m.maps.x>=0){float4 t=maps.Sample(wrap7,float3(i.uv,m.maps.x));v*=float4(post.x>0?linearColor(t.rgb):pow(max(t.rgb,0),2.2),t.a);}
 if(m.factors.w==1)clip(v.a-m.factors.z);
 return v;
}
