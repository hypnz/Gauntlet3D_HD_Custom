Texture2D<float> nearMap:register(t5);
Texture2D<float> roofMap:register(t7);
V shadowVS(Input a,uint id:SV_InstanceID){V o=mainVS(a,id);o.pos=mul(float4(o.p,1),lightVP);return o;}
V nearVS(Input a,uint id:SV_InstanceID){V o=mainVS(a,id);o.pos=mul(float4(o.p,1),nearShadow);return o;}
V roofVS(Input a,uint id:SV_InstanceID){V o=mainVS(a,id);o.pos=mul(float4(o.p,1),roofVP);if(items[id].params.z>0)o.pos=float4(0,0,-1,1);return o;}
float4 layer(V i){return maps.Sample(wrap7,float3(i.uv.x,1-i.uv.y,i.id+19));}
void maskPS(V i){if(category(i.id)==MAT_WATER)return;else if(category(i.id)>=MAT_IMPORTED)albedo(i);else if(category(i.id)>=MAT_TRIM)clip(layer(i).a-.42);}
float pcf(Texture2D<float> source,float3 q,float radius){
 q.xy=q.xy*float2(.5,-.5)+.5;
 float value=0;
 [unroll]for(int x=-2;x<=2;x++)[unroll]for(int y=-2;y<=2;y++)value+=source.SampleCmpLevelZero(cmp,q.xy+float2(x,y)*radius,q.z-.00021);
 return value*.04;
}
float visibility(float3 p){
 float result=1; [branch]if(shadows.x>0){
 float3 q=mul(float4(p,1),lightVP).xyz;
 float v=1;
 if(shadows.y>0){
 float3 a=mul(float4(p,1),nearShadow).xyz;float d=max(abs(a.x),abs(a.y));
 [branch]if(d<=.78)v=pcf(nearMap,a,.0014*shadows.w);else{
 v=pcf(depthMap,q,.00092*shadows.w);
 [branch]if(d<.98)v=lerp(pcf(nearMap,a,.0014*shadows.w),v,smoothstep(.78,.98,d));}}
 else v=pcf(depthMap,q,.00092*shadows.w);result=v;}return result;
}
