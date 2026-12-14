float3 sampleMap(int i,float2 uv){return maps.Sample(wrap7,float3(uv,i)).rgb;}
void surface(V i,float3 Vw,out float3 N,out float3 base,out float ao,out float rough,out float metal){
 float3 p=i.p;N=normalize(i.n);
 if(dot(Vw,N)<0)N=-N;
 float2 planar=abs(N.y)>.62?p.xz:abs(N.x)>.66?p.zy:p.xy;
 float2 uv=i.uv;int id=i.id;
 int slot=clamp(id,0,18)*5;float4 indices=recipes[slot],mapping=recipes[slot+1],props=recipes[slot+2];
 bool enhanced=features.w>0&&category(id)<MAT_EMISSIVE;
 if(category(id)==MAT_SOIL)uv=p.xz*.075;
 if(category(id)==MAT_STONE)uv=planar*.146;
 if(category(id)==MAT_TIMBER)uv=planar*float2(.075,.24);
 if(category(id)==MAT_BRICK||category(id)==MAT_WALL)uv=planar*.092;
 if(category(id)==MAT_VEGETATION)uv*=.54;
 if(category(id)==MAT_METAL)uv*=.54;
 if(category(id)==MAT_GRAVEL)uv=planar*.18;

if(enhanced){
 float a=mapping.z;uv=(mapping.w==2?p.xz:mapping.w==1?planar:i.uv)*mapping.xy;
 uv=mul(float2x2(cos(a),-sin(a),sin(a),cos(a)),uv);
 if(indices.w>=0){float2 slope=Vw.xz*props.z/max(.25,abs(dot(Vw,N)));
 [unroll]for(int k=0;k<8;k++){float h=sampleMap((int)indices.w,uv).r;uv-=slope*step(k*.125,1-h)*.125;}}
 }
 bool oak=category(id)==MAT_TIMBER&&enhanced;
 float2 boardUV=i.tint.x==2?p.zx:p.xz;
 float row=floor(boardUV.y/.69);
 float variation=rand2(float2(row,3.8));
 bool deck=oak&&i.tint.x>=2;
 if(deck){
  uv=float2(boardUV.x*.123+variation,frac(boardUV.y/.69)*.105+variation*.86);
  uv.y+=.003*sin(boardUV.x*2.7+row);
 }
 if(category(id)==MAT_VEGETATION&&indices.x>=38)uv=i.uv;
 float3 tn=float3(0,0,1);ao=1;rough=.66;metal=0;
 if(category(id)>=MAT_IMPORTED){
 Instance m=items[i.idx];base=albedo(i).rgb;
 float2 mr=m.factors.xy;
 if(m.maps.y>=0)mr*=sampleMap((int)m.maps.y,uv).bg;
 metal=mr.x;rough=max(.05,mr.y);
 if(m.maps.w>=0)ao=sampleMap((int)m.maps.w,uv).r;
 if(m.maps.z>=0){
 float3 bump=sampleMap((int)m.maps.z,uv)*2-1;
 float3 a=cross(ddy(p),N),b=cross(N,ddx(p));
 float3 T=a*ddx(uv.x)+b*ddy(uv.x),B=a*ddx(uv.y)+b*ddy(uv.y);
 N=normalize(N*bump.z+(bump.x*T+bump.y*B)*rsqrt(max(1.e-10,max(dot(T,T),dot(B,B)))));
 }
 }else if(category(id)>=MAT_FABRIC){
 base=category(id)==MAT_FABRIC?max(.01,i.tint.rgb):float3(.22,.094,.035);
 if(category(id)>=MAT_TRIM){float4 t=layer(i);clip(t.a-.42);base=post.x>0?linearColor(t.rgb):pow(max(t.rgb,.0001),2.2);}
 if(base.b>base.r*1.6)base=lerp(base,float3(.054,.065,.09),.24)*.54;
 metal=category(id)==MAT_FABRIC?smoothstep(.64,.8,i.tint.a):.28;rough=lerp(.71,.34,metal);
 if(category(i.id)==MAT_FABRIC&&quality.z>0){
 float a=i.tint.a;
 if(abs(a-.22)<.009){rough=.62;metal=0;base*=float3(1.04,.98,.97);}
 else if(a>.305&&a<.335){rough=.55+.08*sin(i.uv.y*132);metal=0;}
 else if(a<.21){rough=.81;base*=.98+.02*cos(i.uv.x*260);}
 else if(a<.305){rough=.64;metal=.015;}
 else {rough=lerp(.46,.29,smoothstep(.78,.89,a))+.055*noise2(i.uv*48);metal=saturate(metal*.89);}
 }
 }else{
 base=sampleMap(enhanced?(int)indices.x:id*3,uv);tn=sampleMap(enhanced?(int)indices.y:id*3+1,uv)*2-1;
 if(enhanced&&props.x>=0){float3 detail=sampleMap((int)props.x,uv*3.71)*2-1;tn.xy+=props.y*detail.xy;}
 float3 arm=sampleMap(enhanced?(int)indices.z:id*3+2,uv);ao=arm.r;rough=clamp(arm.g,.38,.96);metal=enhanced?props.w:(category(id)==MAT_METAL?.64:0);
 if(category(id)==MAT_SOIL){
 float2 a=p.xz;float3 dirt=sampleMap(27,a*.057+.45),trail=sampleMap(24,a*.092);
 float blend=smoothstep(.16,.59,sampleMap(30,a*.026).r+.13*sin(a.x*.6+a.y*.22));
 float wear=1-smoothstep(1,ground.w,abs(a.x-ground.z+2*sin(a.y*.29)));
 base=lerp(lerp(base,dirt,blend*.81),trail,.42*wear);
 tn=lerp(tn,sampleMap(25,a*.092)*2-1,.46);base*=float3(.86,.81,.82);
 }
 base=post.x>0?linearColor(base):pow(max(.002,base),2.2);if(enhanced)base*=recipes[slot+4].rgb;
 if(category(id)==MAT_SOIL||category(id)==MAT_GRAVEL){
 base=lerp(base,dot(base,float3(.25,.55,.2)).xxx,.34)*float3(.57,.60,.69);
 base=lerp(base,float3(.066,.058,.056),.21);
 }
 if(category(id)==MAT_STONE){base=lerp(base,dot(base,float3(.3,.55,.15)).xxx,.5)*float3(.345,.365,.408);
 float edge=1-smoothstep(ground.x,ground.y,p.y);
 base*=1-.4*edge;
 }
 if(category(id)==MAT_VEGETATION&&indices.x<38)base=lerp(base,float3(.42,.27,.078),.34);
 if(category(id)==MAT_TIMBER||category(id)==MAT_BRICK)base*=float3(.87,.86,.92);
 if(oak){
  float age=noise2(uv*float2(6,24));
  float stain=deck?variation:age;
  base*=lerp(float3(.64,.51,.42),float3(1.16,1.05,.94),stain);
  rough=clamp(rough+.09*age,.46,.91);
  tn.xy*=1.24;
  if(deck){
   float edge=min(frac(boardUV.y/.69),1-frac(boardUV.y/.69));
   base*=.26+.74*smoothstep(0,.067,edge);
   float2 peg=float2(abs(frac(boardUV.x/3.5)-.5)*3.5-.12,abs(frac(boardUV.y/.69)-.5)*.69-.19);
   float nail=1-smoothstep(.018,.031,length(peg));
   base=lerp(base,float3(.082,.064,.043),nail);metal=.78*nail;
  }
 }
 float4 parameters=semantic[clamp(id,0,18)];
 float grain=(noise2(planar*.24)+noise2(planar*2.7)-1)*parameters.z;
 base*=1+grain;rough=clamp(rough+parameters.y+grain,.05,1);
 float3 dp1=ddx(p),dp2=ddy(p);float2 du=ddx(uv),dv=ddy(uv);
 float3 u=cross(dp2,N),v=cross(N,dp1);
 float3 T=u*du.x+v*dv.x,B=u*du.y+v*dv.y;
 float scale=rsqrt(max(1e-10,max(dot(T,T),dot(B,B))));
 N=normalize(N*max(.48,tn.z)+.68*scale*(T*tn.x+B*tn.y));
 }
}
