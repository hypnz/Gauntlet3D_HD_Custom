#include "../Common/Frame.hlsli"
#include "Tone.hlsli"
Texture2D<float4> hdr:register(t5);
Texture2D<float4> bloomA:register(t6);
Texture2D<float4> bloomB:register(t7);
Texture2D<float4> halo:register(t8);
Texture2D<float4> fx:register(t9);
Texture2D<float> depthTex:register(t10);
SamplerState border:register(s2);
struct Pixel{float4 p:SV_Position;float2 uv:TEXCOORD0;};
Pixel fullscreen(uint id:SV_VertexID){
 Pixel o;o.uv=float2((id<<1)&2,id&2);o.p=float4(o.uv*float2(2,-2)+float2(-1,1),0,1);return o;}
float3 blur(Texture2D<float4> tex,float2 uv,float radius){
 uint w,h;tex.GetDimensions(w,h);float2 d=radius/float2(w,h);
 return .25*(tex.SampleLevel(border,uv+d,0).rgb+tex.SampleLevel(border,uv-d,0).rgb+tex.SampleLevel(border,uv+float2(d.x,-d.y),0).rgb+tex.SampleLevel(border,uv+float2(-d.x,d.y),0).rgb);}
float4 bright(Pixel i):SV_TARGET{
 float3 c=hdr.SampleLevel(border,i.uv,0).rgb;float y=max(c.r,max(c.g,c.b));return float4(c*max(y-post.z,0)/max(y,.001),1);}
float4 reduce(Pixel i):SV_TARGET{return float4(blur(bloomA,i.uv,1.3),1);}
float4 expand(Pixel i):SV_TARGET{return float4(.72*blur(bloomB,i.uv,1.25)+.28*blur(bloomA,i.uv,.75),1);}
float3 worldAt(float2 uv){
 uint w,h;depthTex.GetDimensions(w,h);
 float depth=depthTex.Load(int3(clamp(int2(uv*float2(w,h)),0,int2(w-1,h-1)),0));
 float4 wp=mul(float4(uv*float2(2,-2)+float2(-1,1),depth,1),inverseVP);return wp.xyz/wp.w;}
#include "../Weather/Noise.hlsli"
#include "../Atmosphere/Sky.hlsli"
#include "../Volumetrics/Mist.hlsli"
#include "Reflection.hlsli"
float4 effects(Pixel i):SV_TARGET{
 float3 p=worldAt(i.uv),dx=ddx(p),dy=ddy(p);
 float3 n=normalize(cross(dy,dx));if(dot(n,eye.xyz-p)<0)n=-n;
 float oc=0,contactHit=0;
 if(features.x>0){
 float2 scale=float2(.5625,1)*clamp(1.7/length(eye.xyz-p),.012,.12);
 [unroll]for(int k=0;k<12;k++){
 float a=k*2.39996;float2 off=float2(cos(a),sin(a))*scale*(k+1)/12;
 float3 v=worldAt(i.uv+off)-p;float r=length(v);
 oc+=max(0,dot(n,v)/max(r,.001)-.12)*saturate(1-r*.57);}}
 if(features.y>0){
 [unroll]for(int t=1;t<=8;t++){
 float3 test=p+normalize(sun.xyz)*(.12*t)+n*.035;
 float4 q=mul(float4(test,1),vp);float2 uv=q.xy/q.w*float2(.5,-.5)+.5;
 float diff=length(test-eye.xyz)-length(worldAt(uv)-eye.xyz);
 if(all(saturate(uv)==uv)&&diff>.03&&diff<.48)contactHit=1;}}
 float shade=saturate(1-features.x*min(.52,oc*.19)-features.y*contactHit*.24);
 return float4(weather[0].x>0?fogField(p):float3(0,0,0),shade);
}
float3 display(float3 x){return lerp(12.92*x,1.055*pow(max(0,x),1/2.4)-.055,step(.0031308,x));}
float4 finalColor(Pixel i):SV_TARGET{
 float2 sampleUV=i.uv;
 if(fireInfo.y>0){
 [loop]for(uint f=0;f<(uint)fireInfo.y;f++){
 float3 origin=fires[f*6].xyz;
 float size=fires[f*6+1].x;
 if(fires[f*6+2].w<3||length(origin-eye.xyz)>size*15)continue;
 float4 a=mul(float4(origin+float3(0,size,0),1),vp);
 float2 delta=(i.uv-a.xy/a.w*float2(.5,-.5)-.5)*a.w/size;
 if(a.w>0&&dot(delta,delta)<.14&&length(worldAt(i.uv)-eye.xyz)>a.w){
 sampleUV.x+=(noise2(delta*12+float2(0,fireInfo.x*5))-.5)*.0041*saturate(1-dot(delta,delta)*8);}
 }}
 float3 c=hdr.SampleLevel(border,sampleUV,0).rgb;
 if(renderOpts.x>0){
 float4 hit=reflectionTex.SampleLevel(border,i.uv,0);
 float4 n=normalTex.SampleLevel(border,i.uv,0);
 float fres=pow(1-saturate(dot(n.xyz,normalize(eye.xyz-worldAt(i.uv)))),4);
 c+=hit.rgb*hit.a*(.12+.66*fres)*renderOpts.w*saturate(1-n.w);}
 if(features.x>0||features.y>0)c*=fx.SampleLevel(border,i.uv,0).w;
 if(post.y>0)c+=post.y*blur(halo,i.uv,1.5);
 if(weather[0].x>0){
 float3 p=worldAt(i.uv);
 if(weather[6].y>0&&length(p-eye.xyz)>154.9)c=skyRay(normalize(p-eye.xyz));
 float3 fog=fx.SampleLevel(border,i.uv,0).xyz;
 float3 tint=weather[5].rgb*weather[4].w+float3(.42,.095,.013)*weather[4].y;
 c=lerp(c,tint,fog.x)+fog.y*sunColor.rgb+fog.z*float3(1,.49,.18);}
 c=aces(max(0,c*ambient.w*grade.xyz));
 c=lerp(dot(c,float3(.2126,.7152,.0722)).xxx,c,grade.w);
 return float4(saturate((c-.18)*post.w+.18),hdr.SampleLevel(border,i.uv,0).w);
}
#include "Temporal.hlsli"
