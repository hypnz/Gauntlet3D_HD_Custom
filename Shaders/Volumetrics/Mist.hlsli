float3 fogField(float3 p){
 float3 v=p-eye.xyz;float dist=length(v);float3 dir=v/max(.001,dist);
 int taps=(int)weather[6].x;float3 result=0;if(taps>0){
 float sum=0,beam=0,local=0;float3 L=normalize(sun.xyz);
 [loop]for(int k=0;k<taps;k++){
 float3 q=eye.xyz+dir*(min(115,dist)*(k+.5)/taps);
 float2 u=q.xz*.099+weather[2].xy*weather[0].y*.017;
 float density=exp(-max(q.y-ground.x,0)*weather[5].w)*(.45+noise2(u));
 if(fogZone.w>0)density*=1+.72*saturate(1-length(q-fogZone.xyz)/fogZone.w);
 sum+=density;
 [loop]for(uint m=0;m<min(5u,(uint)sun.w);m++){
 float3 vec=lamps[m].positionRange.xyz-q;local+=density*lamps[m].colorPower.w/(12+dot(vec,vec));}
 if(weather[6].z>0){
 float4 projected=mul(float4(q+L*3,1),vp);float2 uv=projected.xy/projected.w*float2(.5,-.5)+.5;
 if(all(saturate(uv)==uv)&&length(worldAt(uv)-eye.xyz)>length(q-eye.xyz))beam+=density;}
 }
 float optical=weather[3].w*min(115,dist)/taps;
 float guard=.5+.5*saturate(length(p-hero.xyz)/8);result=float3((1-exp(-sum*optical))*guard,beam*optical*.13*(.22+pow(saturate(dot(dir,L)),4)),min(.11,local*optical*.045));}return result;
}
