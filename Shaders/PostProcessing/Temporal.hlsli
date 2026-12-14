
Texture2D<float4> currentTex:register(t13);

struct ResultAA{float4 image:SV_TARGET0;float4 history:SV_TARGET1;};
float lumin(float3 c){return dot(c,float3(.299,.587,.114));}
ResultAA resolveAA(Pixel i){
 float2 uv=i.uv,d=screen.xy;
 float4 current=currentTex.SampleLevel(border,uv,0);
 float3 c=current.rgb,outRGB=c;
 float4 mv=motionTex.SampleLevel(border,uv,0);
 float3 lo=c,hi=c,sum=0;
 if(aa.x>0){
 float3 n=currentTex.SampleLevel(border,uv-float2(0,d.y),0).rgb;
 float3 s=currentTex.SampleLevel(border,uv+float2(0,d.y),0).rgb;
 float3 e=currentTex.SampleLevel(border,uv+float2(d.x,0),0).rgb;
 float3 w=currentTex.SampleLevel(border,uv-float2(d.x,0),0).rgb;
 lo=min(c,min(min(n,s),min(e,w)));hi=max(c,max(max(n,s),max(e,w)));sum=(n+s+e+w)*.25;
 if(aa.x==1){
 float2 dir=float2(lumin(n-s),lumin(e-w));float span=lumin(hi-lo);
 if(span>max(.025,lumin(hi)*.1)){
 dir=clamp(dir/(min(abs(dir.x),abs(dir.y))+.035),-6,6)*d;
 float3 a=.5*(currentTex.SampleLevel(border,uv+dir/6,0).rgb+currentTex.SampleLevel(border,uv-dir/6,0).rgb);
 float3 b=.5*a+.25*(currentTex.SampleLevel(border,uv+dir*.5,0).rgb+currentTex.SampleLevel(border,uv-dir*.5,0).rgb);
 outRGB=lerp(c,clamp(b,lo,hi),.75);}}
 else if(screen.z>0&&mv.z>0){
 float2 oldUV=uv-mv.xy;
 float4 h=historyTex.SampleLevel(border,oldUV,0);
 float dz=abs(mv.z-h.w);
 float valid=(all(oldUV==saturate(oldUV))&&dz<max(.04,aa.w*mv.z))?1:0;
 float3 past=clamp(h.rgb,lo,hi);
 float react=saturate((1-current.a)*4+abs(lumin(past-c))*2);
 float speed=length(mv.xy/d);
 outRGB=lerp(c,past,valid*aa.y*(1-react)*(1-.48*saturate(speed/16)));
 }}
 ResultAA o;o.history=float4(outRGB,mv.w);
 if(aa.x==2)outRGB=clamp(outRGB+aa.z*(c-sum),lo,hi);
 o.image=float4(display(saturate(outRGB)),1);return o;}
