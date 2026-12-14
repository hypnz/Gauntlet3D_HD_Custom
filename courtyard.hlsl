cbuffer State : register(b0){
 row_major float4x4 vp,lightVP;
 float4 eye,hero;
 float4 joints[96];
};
Texture2DArray maps:register(t0);
Texture2D<float> depthMap:register(t1);
SamplerState wrap7:register(s0);
SamplerComparisonState cmp:register(s1);
struct Input{float3 p:POSITION;float3 n:NORMAL;float2 uv:TEXCOORD0;float4 tint:COLOR;float2 id:TEXCOORD1;};
struct V{float4 pos:SV_POSITION;float3 p:TEXCOORD0;float3 n:TEXCOORD1;float2 uv:TEXCOORD2;float4 tint:COLOR;nointerpolation int id:TEXCOORD3;};
float3 rotate(float3 v){float s=sin(hero.w),c=cos(hero.w);return float3(c*v.x+s*v.z,v.y,c*v.z-s*v.x);}
V mainVS(Input a){
 V o;o.p=a.p;o.n=a.n;
 if(a.id.y>0){int i=3*((int)a.id.y-1);float4 p=float4(a.p,1);
 o.p=rotate(float3(dot(p,joints[i]),dot(p,joints[i+1]),dot(p,joints[i+2])))+hero.xyz;
 o.n=rotate(mul(float3x3(joints[i].xyz,joints[i+1].xyz,joints[i+2].xyz),a.n));}
 o.uv=a.uv;o.id=(int)a.id.x;o.tint=a.tint;o.pos=mul(float4(o.p,1),vp);return o;
}
V shadowVS(Input a){V o=mainVS(a);o.pos=mul(float4(o.p,1),lightVP);return o;}
float4 layer(V i){return maps.Sample(wrap7,float3(i.uv.x,1-i.uv.y,i.id+19));}
void maskPS(V i){if(i.id>=14)clip(layer(i).a-.42);}
float visibility(float3 p){
 float3 q=mul(float4(p,1),lightVP).xyz;q.xy=q.xy*float2(.5,-.5)+.5;
 float value=0;
 [unroll]for(int x=-2;x<=2;x++)[unroll]for(int y=-2;y<=2;y++)value+=depthMap.SampleCmpLevelZero(cmp,q.xy+float2(x,y)*.00092,q.z-.00021);
 return value*.04;
}
float3 sampleMap(int i,float2 uv){return maps.Sample(wrap7,float3(uv,i)).rgb;}
float3 lightBRDF(float3 base,float metal,float rough,float3 n,float3 v,float3 l){
 float3 h=normalize(l+v);float nv=max(.02,dot(n,v)),nl=saturate(dot(n,l)),nh=saturate(dot(n,h));
 float3 f0=lerp(.04.xxx,base,metal),F=f0+(1-f0)*pow(1-saturate(dot(h,v)),5);
 float a=rough*rough,d=nh*nh*(a*a-1)+1,k=(rough+1)*(rough+1)/8;
 float spec=a*a/(max(.0001,d*d)*4*lerp(nv,1,k)*lerp(nl,1,k));
 return nl*((1-metal)*base*(1-F)+spec*F);
}
float3 aces(float3 c){return saturate(c*(2.51*c+.03)/(c*(2.43*c+.59)+.14));}
float4 mainPS(V i):SV_TARGET{
 float3 p=i.p,N=normalize(i.n),Vw=normalize(eye.xyz-p);
 if(dot(Vw,N)<0)N=-N;
 float2 planar=abs(N.y)>.62?p.xz:abs(N.x)>.66?p.zy:p.xy;
 float2 uv=i.uv;int id=i.id;
 if(id==0)uv=p.xz*.075;
 if(id==1)uv=planar*.146;
 if(id==2)uv=planar*float2(.075,.24);
 if(id==3||id==7)uv=planar*.092;
 if(id==4)uv*=.54;
 if(id==5)uv*=.54;
 if(id==6)uv=planar*.18;
 if(id==11)return float4(1,.87,.49,1);
 float3 base,tn=float3(0,0,1);float ao=1,rough=.66,metal=0;
 if(id>=12){
 base=id==12?max(.01,i.tint.rgb):float3(.22,.094,.035);
 if(id>=14){float4 t=layer(i);clip(t.a-.42);base=pow(max(t.rgb,.0001),2.2);}
 if(base.b>base.r*1.6)base=lerp(base,float3(.054,.065,.09),.24)*.54;
 metal=id==12?smoothstep(.64,.8,i.tint.a):.28;rough=lerp(.71,.34,metal);
 }else{
 base=sampleMap(id*3,uv);tn=sampleMap(id*3+1,uv)*2-1;
 float3 arm=sampleMap(id*3+2,uv);ao=arm.r;rough=clamp(arm.g,.38,.96);metal=id==5?.64:0;
 if(id==0){
 float2 a=p.xz;float3 dirt=sampleMap(27,a*.057+.45),trail=sampleMap(24,a*.092);
 float blend=smoothstep(.16,.59,sampleMap(30,a*.026).r+.13*sin(a.x*.6+a.y*.22));
 float wear=1-smoothstep(1,6,abs(a.x+2*sin(a.y*.29)));
 base=lerp(lerp(base,dirt,blend*.81),trail,.42*wear);
 tn=lerp(tn,sampleMap(25,a*.092)*2-1,.46);base*=float3(.86,.81,.82);
 }
 base=pow(max(.002,base),2.2);
 if(id==0||id==6){
 base=lerp(base,dot(base,float3(.25,.55,.2)).xxx,.34)*float3(.57,.60,.69);
 base=lerp(base,float3(.066,.058,.056),.21);
 }
 if(id==1){base=lerp(base,dot(base,float3(.3,.55,.15)).xxx,.5)*float3(.345,.365,.408);
 float edge=1-smoothstep(-2.51,-2.425,p.y);
 base*=1-.4*edge;
 }
 if(id==4)base=lerp(base,float3(.42,.27,.078),.34);
 if(id==2||id==3)base*=float3(.87,.86,.92);
 float3 dp1=ddx(p),dp2=ddy(p);float2 du=ddx(uv),dv=ddy(uv);
 float3 u=cross(dp2,N),v=cross(N,dp1);
 float3 T=u*du.x+v*dv.x,B=u*du.y+v*dv.y;
 float scale=rsqrt(max(1e-10,max(dot(T,T),dot(B,B))));
 N=normalize(N*max(.48,tn.z)+.68*scale*(T*tn.x+B*tn.y));
 }
 float3 L=normalize(float3(-22,55,26));
 float sh=visibility(p+N*.016);
 float3 col=base*float3(.32,.425,.65)*(.65+.35*saturate(N.y))*ao;
 col+=lightBRDF(base,metal,rough,N,Vw,L)*float3(.65,.665,.75)*sh;
 float2 feet=p.xz-hero.xz;
 float2 cart=p.xz-float2(-9.9,0);
 float2 lamps[4]={float2(15.61,-.45),float2(-15.58,.59),float2(15.76,-15.41),float2(-15.53,-15.47)};
 [unroll]for(int k=0;k<4;k++){
 float3 vec=float3(lamps[k].x,8.75,lamps[k].y)-p;float r=dot(vec,vec);
 col+=lightBRDF(base,metal,rough,N,Vw,normalize(vec))*float3(1,.476,.152)*90/(r+3)*saturate(1-r/338);
 float ray=clamp(dot(vec,Vw),0,length(eye.xyz-p));
 float3 closest=vec-ray*Vw;
 float rad=dot(closest,closest);
 col+=float3(1,.48,.098)*(.43*exp(-r*.53)+.36*exp(-rad*.5)+.058*exp(-rad*.087));
 }
 if(id<12&&p.y< -2.13)col*=1-.58*exp(-dot(feet,feet)*.64)-.48*exp(-dot(cart,cart)*.117);
 if(id>=12)col+=base*.12+float3(.18,.15,.09)*pow(1-saturate(dot(N,Vw)),3);
 float3 camDir=normalize(float3(hero.x,hero.y+1.6,hero.z)-eye.xyz);
 float off=1-saturate(dot(camDir,-Vw));
 col*=1-.275*smoothstep(.04,.19,off);
 return float4(pow(aces(col*.68),1/2.2),1);
}
