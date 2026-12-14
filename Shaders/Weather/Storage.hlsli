Texture2D<float4> storageMap:register(t9);
float2 cellUV(float3 p){return mul(float4(p,1),roofVP).xy*float2(.5,-.5)+.5;}

float4 fieldVS(uint id:SV_VertexID):SV_POSITION{
 return float4(float2((id<<1)&2,id&2)*float2(2,-2)+float2(-1,1),0,1);}
float4 fieldPS(float4 pix:SV_POSITION):SV_TARGET{
 float2 uv=pix.xy/512;
 float4 last=storageMap.Load(int3(pix.xy,0));
 float h=roofMap.Load(int3(pix.xy*6,0));
 float3 p=fieldOrigin.xyz+float3((uv.x-.5)*128,96-h*192,(.5-uv.y)*128);
 float slope=rsqrt(1+dot(float2(ddx(h),ddy(h))*768,float2(ddx(h),ddy(h))*768));
 float heat=0;
 [loop]for(uint k=0;k<min(8u,(uint)sun.w);k++){
 float3 delta=lamps[k].positionRange.xyz-p;
 heat+=saturate(1-dot(delta,delta)/72)*saturate(lamps[k].colorPower.w/90);}
 float sunlit=visibility(p+.04);
 float exposure=slope*exposed(p+float3(-weather[2].x*.19,2,-weather[2].y*.19),.1);
 float dt=fieldOrigin.w;
 if(dt<0)last=float4(weather[3].xy*exposure,0,0);
 dt=abs(dt);
 float melt=min(last.y,dt*(max(0,weather[7].x)*.006+heat*.2));
 float wet=saturate(last.x+dt*(weather[1].x*.075*exposure-(1-weather[1].x)*(.005+sunlit*.011*weather[4].x+.055*heat))+melt);
 float snow=saturate(last.y+dt*.023*weather[1].y*exposure-melt);
 float puddle=saturate(last.z+dt*(max(0,wet-.4)*.26*slope-.03-.06*heat));
 float foot=max(0,last.w-dt*(.018+weather[1].y*.19));
 [unroll]for(int j=8;j<16;j++){float3 delta=(weather[j].xyz-p)*float3(3,1.8,1.65);foot=max(foot,saturate(1-dot(delta,delta))*weather[j].w);}
 return float4(wet,snow,puddle,foot);}
