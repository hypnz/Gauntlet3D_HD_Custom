// Phase in seconds. Return displacement and its analytic XZ gradient.
float3 swell(float2 p,float t){
 float4 kx=float4(1.13,-1.69,.67,3.8),kz=float4(.48,1.3,-2.62,1.74);
 float4 angle=p.x*kx+p.y*kz-t*float4(1.67,2.24,2.52,3.11);
 float4 amplitude=float4(.043,.021,.014,.006);
 float4 slope=cos(angle)*amplitude;
 return float3(dot(sin(angle),amplitude),dot(slope,kx),dot(slope,kz));
}
