float3 skyRay(float3 d){
 float day=weather[4].x;
 float3 l=normalize(sun.xyz);float mu=saturate(dot(d,l));float h=max(.02,d.y);
 float3 beta=float3(.12,.27,.54);
 float3 ray=(1-exp(-beta/h))*(.75+.75*mu*mu);
 float3 scatter=ray*lerp(float3(.018,.034,.079),float3(.56,.73,1),day);
 float2 q=d.xz/(h+.08)*2+weather[0].y*weather[2].xy*.008;
 float cover=smoothstep(.55,.82,.59*noise2(q)+.29*noise2(q*2.7)+.12*noise2(q*6)+weather[3].z-.44);
 float3 c=scatter+sunColor.rgb*(pow(mu,32)*.18+pow(mu,1600)*3);
 c=lerp(c,weather[5].rgb*(.08+day*.74+weather[4].z),cover);
 float flash=weather[4].z;
 if(flash>0){float x=atan2(d.x,d.z)+.24;
 [unroll]for(int k=0;k<4;k++){
 float dx=x+(noise2(float2(d.y*39,k))-.5)*.045+(noise2(float2(d.y*11,k))-.5)*.12+(k-1)*max(0,.27-d.y)*.65;
 c+=flash*exp(-abs(dx)*530)*float3(2,2.4,4);}}
 return c;}
