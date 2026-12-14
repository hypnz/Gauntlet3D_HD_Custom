// Opaque deep water. Fresnel environment and reflected scene are resolved separately.
float3 canalLight(V i,float3 view,out float4 surfaceData){
 float t=weather[0].y;
 float2 p=i.p.xz;
 float bank=max(i.tint.x,0);
 float2 flow=float2(.29,.094)*t;
 float2 a=p-flow,b=p.yx+flow*.47;
 float2 gradient=swell(p,t).yz;
 float2 distort=gradient*.18;
 float2 capillary=sampleMap(1,a*.35+distort).xy-.5;
 capillary+=sampleMap(25,b*.52-distort).yx-.5;
 gradient+=capillary*.28+.032*sin(9*a+3*sin(b*2.7)+t);
 float3 n=normalize(float3(-gradient.x,1,-gradient.y));
 float nv=saturate(dot(view,n));
 float3 r=reflect(-view,n);
 float fres=.022+.978*pow(1-nv,5);
 float ripple=noise2(a*1.17+distort);
 float3 skyLight=skyIBL.SampleLevel(wrap7,float3(latlong(r),1),0).rgb;
 float shelf=exp(-bank*1.45);
 float3 tint=recipes[5*i.id+4].rgb;
 float3 body=lerp(tint*.41,tint*1.23,saturate(.34+.45*noise2(a*.51)+shelf*.62+gradient.y));
 float foam=(1-smoothstep(.02,.18+.18*ripple,bank))*smoothstep(.42,.85,noise2(b*6+distort));
 float sh=visibility(i.p+n*shadows.z);
 float3 sunDir=normalize(sun.xyz);
 float spec=pow(saturate(dot(r,sunDir)),230);
 // Refracted shallows and wind-driven variation break up flat sky radiance.
 float2 bottom=p*.48+gradient*.53+flow*.035;
 float minerals=sampleMap(27,bottom).r;
 float caustic=1-smoothstep(.02,.17,abs(noise2(bottom*4+distort+t*.13)-.5));
 body*=.65+.65*minerals+(.05+.22*shelf)*caustic;
 float cloud=noise2(r.xz*6+p*.16+flow*.27);
 float3 col=body*(.34+.66*sh)*weather[4].w+skyLight*(fres+.033)*(.54+.46*sh)*(.53+.75*cloud);
 col+=float3(.037,.062,.068)*saturate(-gradient.x*4+gradient.y*2)*sh;
 col+=sunColor.xyz*sh*(spec*.53+foam*.18);
 surfaceData=float4(n,.158+.065*ripple+foam*.2);
 return col;
}
