Texture2D<float> atlas:register(t8);
cbuffer Face:register(b1){uint faceIndex;}
V localVS(Input a,uint id:SV_InstanceID){V o=mainVS(a,id);o.pos=mul(float4(o.p,1),atlasVP[faceIndex]);return o;}
float lampShade(uint lamp,float3 p,float3 N,float3 toLight){
 float vis=1;
 if(lamp<(uint)quality.x){
 float3 v=-toLight,b=abs(v);
 int face=b.x>=max(b.y,b.z)?(v.x>0?0:1):b.y>=b.z?(v.y>0?2:3):(v.z>0?4:5);
 if(lamps[lamp].cone.w>0)face=0;
 uint id=lamp*6+(uint)face;
 float4 q=mul(float4(p+N*extra.y,1),atlasVP[id]);
 float3 u=q.xyz/max(.001,q.w);float2 uv=u.xy*float2(.5,-.5)+.5;
 if(q.w>.84&&all(uv==saturate(uv))){
 float radius=lerp(.55,1.8,saturate(q.w*.067))/extra.x;
 float sum=0;
 [unroll]for(int j=0;j<4;j++){
 float2 st=uv+float2(j&1,j>>1)*radius*2-radius;
 st=(float2(id%6,id/6)+clamp(st,1/extra.x,1-1/extra.x))/float2(6,5);
 sum+=atlas.SampleCmpLevelZero(cmp,st,u.z-.00073);}
 vis=.13+.87*sum*.25;}}
 return vis;}
