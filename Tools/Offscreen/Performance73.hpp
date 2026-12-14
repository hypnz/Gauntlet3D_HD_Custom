#pragma once
void perf73(g::Scene& s,Device& gpu,Meter& m,int action){
 auto lamps=s.lights;auto sources=s.fire.sources;auto motor=s.motor;
 auto clock=s.clock;auto w=s.weather;
 auto run=[&](string name,int length,int warm){
 for(int i=-warm;i<length;i++){
 auto start=chrono::steady_clock::now();
 int v=length==1000?array<int,4>{1,0,3,7}[max(i,0)/250]:1;
 int k=max(i,0)%120;
 s.update(1./60,i<0?0.f:k<30||k>=90?1.f:-1.f,0,(i/120)%2!=0,16.f/9);
 camera(s,v,16.f/9);
 if(i<0)gpu.draw(true);else m.sample(s,gpu,name,i,v,start);
 }m.out.flush();};
 auto reset=[&](){s.frame.weather[23].x+=1;s.clock=clock;s.weather=w;s.weather.t=0;s.motor=motor;s.animator={};s.fire.seconds=0;s.heading=0;};
 if(action==-11){
 for(int k=1;k<=3;k++){reset();run("Primary"+to_string(k),1000,64);}
 return;}
 for(auto preset:{L"01_Clear",L"04_HeavyRain",L"05_Thunderstorm",L"13_Blizzard"}){
 for(int count:{1,5,10,25,50}){
 reset();s.weather.select(preset,true);
 if(s.weather.current.particles.x>0)s.weather.wet.value=.82f;
 if(s.weather.current.particles.y>0)s.weather.snow.value=.52f;
 s.lights.clear();s.weather.powers.clear();s.fire.sources.clear();
 for(int j=0;j<count;j++){
 auto a=sources[j%5];auto l=lamps[a.lamp];a.lamp=j;
 if(count>5){a.pos={float(j%10)*2.5f-11,1,float(j/10)*3-6};a.seed+=71*j;}
 s.fire.sources.push_back(a);s.lights.push_back(l);}
 s.dry.sun.w=float(count);
 run(winrt::to_string(preset)+"-"+to_string(count),128,16);
 }}
}
