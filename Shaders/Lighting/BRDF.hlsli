float3 lightBRDF(float3 base,float metal,float rough,float3 n,float3 v,float3 l){
 float3 h=normalize(l+v);float nv=max(.02,dot(n,v)),nl=saturate(dot(n,l)),nh=saturate(dot(n,h));
 float3 f0=lerp(.04.xxx,base,metal),F=f0+(1-f0)*pow(1-saturate(dot(h,v)),5);
 float a=rough*rough,d=nh*nh*(a*a-1)+1,k=(rough+1)*(rough+1)/8;
 float spec=a*a/(max(.0001,d*d)*4*lerp(nv,1,k)*lerp(nl,1,k));
 float3 result=nl*((1-metal)*base*(1-F)+spec*F);
 if(features.w>0){
 float alpha2=a*a;
 float D=alpha2/(3.14159265*max(1e-8,d*d));
 float Gv=2*nv/(nv+sqrt(alpha2+(1-alpha2)*nv*nv));
 float Gl=2*nl/(nl+sqrt(alpha2+(1-alpha2)*nl*nl));
 result=nl*3.14159265*((1-metal)*base*(1-F)/3.14159265+D*Gv*Gl*F/max(.0001,4*nl*nv));
 }
 return result;
}
