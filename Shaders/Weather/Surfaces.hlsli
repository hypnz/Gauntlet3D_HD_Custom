float exposed(float3 p,float eps){
 float3 v=mul(float4(p,1),roofVP).xyz;float2 uv=v.xy*float2(.5,-.5)+.5;
 uint x,y;roofMap.GetDimensions(x,y);
 return all(uv==saturate(uv))&&v.z<=roofMap.Load(int3(uv*float2(x,y),0))+eps/192?1:0;
}
#include "Weather/Storage.hlsli"
void moisture(float3 p,int id,float ao,inout float3 n,inout float3 c,inout float rough,inout float metal){
 float4 cell=storageMap.SampleLevel(wrap7,cellUV(p),0);
 float2 stored=extra.z>0?cell.xy:weather[3].xy;
 if(stored.x+stored.y<=0||exposed(p,.092)==0)return;
 float up=saturate(n.y);
 float2 q=p.xz+.13*p.y;
 float grain=noise2(q*3.1),patch=.65*noise2(q*.48)+.35*grain;
 float absorb=category(id)>=MAT_IMPORTED?.48:response[clamp(id,0,18)].x;
 float wet=stored.x*(.47+.53*up)*saturate(.64+.64*patch+.46*(1-ao));
 float pool=wet*smoothstep(.55,.75,patch+.25*(1-ao))*smoothstep(.76,.98,up)*step(.89,absorb);
 if(extra.z>0)pool=saturate(pool*(.45+cell.z));
 c*=1-absorb*wet*(.39+.34*grain);c=lerp(c,float3(.031,.029,.026),pool*.6);
 rough=lerp(rough,.145,wet*.82);rough=lerp(rough,.058,pool);
 float2 uv=q*1.6;float seed=rand2(floor(uv));
 float2 d=frac(uv)-.5+.28*(float2(seed,rand2(floor(uv)+7))-.5);float r=length(d),t=frac(weather[0].y*2+seed);
 float pulse=step(.49,seed)*exp(-abs(r-t*.46)*45)*(1-t)*weather[1].x;
 n=normalize(lerp(n,float3(0,1,0),pool)+float3(d.x,0,d.y)*pulse*pool*2);
 c+=pulse*smoothstep(.91,1,up)*.12;
 if(metal>.4)rough*=1-wet*.51*smoothstep(.68,.77,noise2((q+p.y)*63));
 if(stored.y>0){
 float heat=0;
 [loop]for(uint k=0;k<(uint)sun.w;k++){float3 v=lamps[k].positionRange.xyz-p;heat+=saturate(1-dot(v,v)/36);}
 float mask=-cell.w*extra.z+stored.y*(up*1.32+.22*patch)-.32*(1-grain)-heat;
 [unroll]for(int j=8;j<16;j++){float4 a=weather[j];float3 dist=(p-a.xyz)*float3(4,2,2);
 mask-=a.w*1.7*saturate(1-dot(dist,dist));}
 mask=smoothstep(.05,.66,mask)*(id>=19?.18:semantic[clamp(id,0,18)].w);
 c=lerp(c,float3(.74,.82,.93)*(.82+.18*grain),mask);rough=lerp(rough,.81,mask);metal*=1-mask;
 n=normalize(lerp(n,float3(0,1,0),mask*.35));}
}
