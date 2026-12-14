float rand2(float2 p){float3 s=frac(p.xyx*float3(.1031,.103,.0973));s+=dot(s,s.yzx+33.33);return frac((s.x+s.y)*s.z);}
float noise2(float2 p){float2 i=floor(p),f=frac(p);f=f*f*(3-2*f);return lerp(lerp(rand2(i),rand2(i+float2(1,0)),f.x),lerp(rand2(i+float2(0,1)),rand2(i+1),f.x),f.y);}
