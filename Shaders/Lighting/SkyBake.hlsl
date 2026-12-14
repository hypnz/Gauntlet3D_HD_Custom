RWTexture2DArray<float4> outputTex:register(u0);
cbuffer Environment:register(b0){float4 fill,key;};
static const float PI=3.14159265;
float3 radiance(float3 l){
 return lerp(float3(.105,.078,.058),fill.rgb*1.52,smoothstep(-.35,.8,l.y))+
 float3(1,.9,.72)*2.5*pow(saturate(dot(l,normalize(key.xyz))),70);}
[numthreads(8,8,1)]void bake(uint3 id:SV_DispatchThreadID){
 float2 uv=(id.xy+.5)/128;
 float phi=(uv.x-.5)*2*PI,theta=uv.y*PI;
 float3 N=float3(cos(phi)*sin(theta),cos(theta),sin(phi)*sin(theta));
 float3 T=normalize(cross(N,float3(0,1,0))),B=cross(N,T);
 float rough=id.z==7?uv.y:max(.025,(id.z-1.)/5);
 float nv=uv.x;float3 V=float3(sqrt(1-nv*nv),0,nv);
 float3 sum=0;float weight=0;
 for(uint i=0;i<96;i++){
 float2 xi=float2((i+.5)/96,reversebits(i)*2.3283064365386963e-10);
 float c=id.z==0?sqrt(1-xi.x):sqrt((1-xi.x)/(1+(rough*rough*rough*rough-1)*xi.x));
 float s=sqrt(saturate(1-c*c));
 float3 h=float3(s*cos(xi.y*2*PI),s*sin(xi.y*2*PI),c);
 if(id.z==7){
 float3 l=reflect(-V,h);float k=rough*rough*.5;float nl=saturate(l.z);
 float vh=saturate(dot(V,h));float f=pow(1-vh,5);
 float g=vh*nl/max(.00001,c*lerp(nv,1,k)*lerp(nl,1,k));
 sum+=float3(1-f,f,0)*g;weight++;
 }else{
 float3 H=T*h.x+B*h.y+N*h.z;
 float3 l=id.z==0?H:reflect(-N,H);float w=id.z==0?1:saturate(dot(l,N));
 sum+=radiance(l)*w;weight+=w;}}
 outputTex[id]=float4(sum/max(weight,.0001),1);
}
