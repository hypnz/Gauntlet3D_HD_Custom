Texture2DArray skyIBL:register(t6);
float2 latlong(float3 n){return float2(atan2(n.z,n.x)*.15915494+.5,clamp(acos(clamp(n.y,-1,1))*.31830989,.004,.996));}
float3 indirect(float3 n,float3 v,float3 base,float rough,float metal){
 float2 uv=latlong(reflect(-v,n));float f=rough*5;
 float level=floor(f)+1;
 float3 spec=lerp(skyIBL.SampleLevel(wrap7,float3(uv,level),0).rgb,skyIBL.SampleLevel(wrap7,float3(uv,min(6,level+1)),0).rgb,frac(f));
 float2 ab=skyIBL.SampleLevel(wrap7,float3(clamp(float2(dot(n,v),rough),.004,.996),7),0).rg;
 float3 diff=skyIBL.SampleLevel(wrap7,float3(latlong(n),0),0).rgb;
 float3 F=lerp(.04.xxx,base,metal);
 return (diff*base*(1-metal)*(1-F)+spec*(F*ab.x+ab.y))*features.z;
}
