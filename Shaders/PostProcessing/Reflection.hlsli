Texture2D<float4> historyTex:register(t14);
Texture2D<float4> oldReflection:register(t18);
Texture2D<float4> motionTex:register(t11);
Texture2D<float4> normalTex:register(t12);
Texture2D<float4> zHalf:register(t15);
Texture2D<float4> zQuarter:register(t16);
Texture2D<float4> reflectionTex:register(t17);
float4 halfDepth(Pixel i):SV_TARGET{
 float4 a=depthTex.GatherRed(border,i.uv);
 return float4(min(min(a.x,a.y),min(a.z,a.w)),max(max(a.x,a.y),max(a.z,a.w)),0,0);}
float4 quarterDepth(Pixel i):SV_TARGET{
 float4 a=zHalf.GatherRed(border,i.uv),b=zHalf.GatherGreen(border,i.uv);
 return float4(min(min(a.x,a.y),min(a.z,a.w)),max(max(b.x,b.y),max(b.z,b.w)),0,0);}
float4 reflections(Pixel i):SV_TARGET{
 float4 data=normalTex.SampleLevel(border,i.uv,0);
 float rough=data.w;
 float3 origin=worldAt(i.uv),v=normalize(origin-eye.xyz);
 float3 d=reflect(v,normalize(data.xyz));
 float4 result=0;
 if(rough<renderOpts.z&&dot(data.xyz,-v)>.01){
 float3 p=origin+data.xyz*.063;
 [loop]for(int k=0;k<int(renderOpts.x);k++){
 float len=.125+.043*k;
 p+=d*len;
 float4 q=mul(float4(p,1),vp);float2 u=q.xy/q.w*float2(.5,-.5)+.5;
 if(q.w<.2||any(saturate(u)!=u))break;
 float z=q.z/q.w;
 float2 span=zQuarter.SampleLevel(border,u,0).rg;
 if(z<span.x-.00015)continue;
 if(z<zHalf.SampleLevel(border,u,0).x-.00008)continue;
 float diff=length(p-eye.xyz)-length(worldAt(u)-eye.xyz);
 if(diff>0&&diff<len*1.7+.14){
 float2 edge=min(u,1-u);
 float strength=saturate(min(edge.x,edge.y)*12)*saturate(1-rough/renderOpts.z);
 result=float4(lerp(hdr.SampleLevel(border,u,0).rgb,blur(hdr,u,rough*6),rough),strength);break;}
 }}
 // Reproject only confident hits. Reject depth discontinuities and clamp radiance.
 if(result.a>0&&screen.z>0&&aa.x==2){
  float4 mv=motionTex.SampleLevel(border,i.uv,0);
  float2 old=i.uv-mv.xy;
  if(all(saturate(old)==old)&&abs(historyTex.SampleLevel(border,old,0).w-mv.z)<max(.035,mv.z*.004)){
   float4 prior=oldReflection.SampleLevel(border,old,0);
   float3 bound=.04+result.rgb*.32;
   float trust=.68*saturate(4*prior.a)*saturate(1-abs(prior.a-result.a)*3);
   result.rgb=lerp(result.rgb,clamp(prior.rgb,result.rgb-bound,result.rgb+bound),trust);
  }
 }
 return result;}
