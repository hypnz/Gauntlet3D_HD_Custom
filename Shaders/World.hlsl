#define WORLD_PASS
#include "Common/Frame.hlsli"
#include "Shadows/Depth.hlsli"
#include "Shadows/Local.hlsli"
#include "Weather/Noise.hlsli"
#include "Fire/Volume.hlsli"
#include "Weather/Surfaces.hlsli"
#include "Precipitation/Particles.hlsli"
#include "Materials/Surface.hlsli"
#include "Lighting/BRDF.hlsli"
#include "Lighting/Environment.hlsli"
#include "PostProcessing/Tone.hlsli"
#include "Materials/Water.hlsli"
float4 shadeSurface(V i,out float4 material){material=float4(0,1,0,1);
 float3 p=i.p,Vw=normalize(eye.xyz-p),N=0,base=0;float ao=1,rough=1,metal=0;int id=i.id;
 float4 shaded=0;
 if(category(id)==MAT_EMISSIVE){
 float3 light=post.x>0?float3(6,3,.54)*(weather[0].x>0?weather[6].w:1):float3(1,.87,.49);
 shaded=float4(light,1);}
 else if(category(id)==MAT_WATER)shaded=float4(canalLight(i,Vw,material),1);
 else if(extra.w>0){float4 cell=storageMap.SampleLevel(wrap7,cellUV(p),0);float vis=exposed(p,.1);
 shaded=float4(extra.w==1?float3(1-vis,vis,0):extra.w==2?float3(.02,.4,1)*cell.x*vis:extra.w==3?cell.y*vis:1-vis,1);}
 else {surface(i,Vw,N,base,ao,rough,metal);if(weather[0].x>0)moisture(p,id,ao,N,base,rough,metal);
 material=float4(N,rough);
 if(category(id)>=MAT_IMPORTED&&items[i.idx].emission.w==-2){
 float fres=.042+.958*pow(1-saturate(abs(dot(N,Vw))),5);
 float soot=smoothstep(.35,1,noise2(i.p.xz*9+i.p.y*3))*.11;
 float3 reflection=skyIBL.SampleLevel(wrap7,float3(latlong(reflect(-Vw,N)),1),0).rgb;
 shaded=float4(reflection*fres+float3(.12,.082,.043)*(.55+soot),saturate(.039+fres*.48+soot));
 }
 else {if(fireInfo.y>0&&metal>.5&&category(id)<MAT_FABRIC){rough=max(.55,rough);base*=float3(.78,.79,.84);}
 float3 L=normalize(sun.xyz);
 float sh=visibility(p+N*shadows.z);
 if(weather[0].x>0)sh*=1-.27*weather[3].z*smoothstep(.25,.78,noise2(p.xz*.052+weather[0].y*weather[2].xy*.009));
 float3 col=base*ambient.xyz*(.65+.35*saturate(N.y))*ao;
 if(features.z>0)col=indirect(N,Vw,base,rough,metal)*ao;
 if(weather[0].x>0)col*=weather[4].w;
 col+=lightBRDF(base,metal,rough,N,Vw,L)*sunColor.xyz*sh;
 if(category(id)==MAT_FABRIC&&quality.z>0&&abs(i.tint.a-.22)<.009)
 col+=base*float3(.22,.098,.064)*saturate(.54-dot(N,L))*(.2+.8*weather[4].x);
 if(quality.z>0)col+=base*float3(.042,.053,.085)*(.45+.55*weather[4].x)*ao;
 float2 feet=p.xz-hero.xz;
 float2 cart=p.xz-contact.xy;
 int2 tile=int2(floor((p.xz-hero.xz)/6))+8;
 uint2 mask=uint2(0xffffffff,0xffffffff);
 if(sun.w>6&&sun.w<=64&&all(tile>=0)&&all(tile<16))mask=gridLights[tile.y*16+tile.x].xy;
 [loop]for(uint k=0;k<(uint)sun.w;k++){
 if(k<64&&!(mask[min(k/32,1u)]&(1u<<(k%32))))continue;
 float3 vec=lamps[k].positionRange.xyz-p;float r=dot(vec,vec);
 float cone=1;
 if(lamps[k].cone.w>=0)cone=smoothstep(lamps[k].cone.w,lamps[k].attenuation.z,dot(-normalize(vec),normalize(lamps[k].cone.xyz)));
 [branch]if(r<lamps[k].positionRange.w && dot(N,vec)>0 && cone>0)col+=lampShade(k,p,N,vec)*cone*lightBRDF(base,metal,rough,N,Vw,normalize(vec))*lamps[k].colorPower.xyz*lamps[k].colorPower.w/max(.001,r+lamps[k].attenuation.x)*pow(saturate(1-r/lamps[k].positionRange.w),lamps[k].attenuation.y);
 float ray=clamp(dot(vec,Vw),0,length(eye.xyz-p));
 float3 closest=vec-ray*Vw;
 float rad=dot(closest,closest);
 col+=(fireInfo.y>0?.094:1)*cone*lamps[k].colorPower.xyz*(lamps[k].colorPower.w/90)*(.43*exp(-r*.53)+.36*exp(-rad*.5)+.058*exp(-rad*.087));
 }
 if(category(id)<MAT_FABRIC&&p.y<contact.z)col*=1-.58*exp(-dot(feet,feet)*.64)-contact.w*exp(-dot(cart,cart)*.117);
 float opacity=1;
 if(category(id)>=MAT_IMPORTED){
 Instance m=items[i.idx];float3 e=m.emission.rgb;
 if(m.emission.w>=0)e*=linearColor(sampleMap((int)m.emission.w,i.uv));
 col+=e;if(m.factors.w==2)opacity=albedo(i).a;
 }
 else if(category(id)>=MAT_FABRIC)col+=base*.12+float3(.18,.15,.09)*pow(1-saturate(dot(N,Vw)),3);
 float3 camDir=normalize(float3(hero.x,hero.y+1.6,hero.z)-eye.xyz);
 float off=1-saturate(dot(camDir,-Vw));
 col*=1-.275*smoothstep(.04,.19,off);
 shaded=float4(post.x>0?max(col,0):pow(aces(col*ambient.w),1/2.2),opacity);}}return shaded;
}

float4 mainPS(V i):SV_TARGET{float4 m;return shadeSurface(i,m);}
struct ScenePixel{float4 c:SV_TARGET0;float4 motion:SV_TARGET1;float4 surfaceData:SV_TARGET2;};
[earlydepthstencil]
ScenePixel opaquePS(V i){
 ScenePixel o;o.c=shadeSurface(i,o.surfaceData);
 float2 oldUV=i.prev.xy/max(.001,i.prev.w)*float2(.5,-.5)+.5;
 o.motion=float4(i.pos.xy*screen.xy-oldUV,i.prev.w,rcp(i.pos.w));return o;}
