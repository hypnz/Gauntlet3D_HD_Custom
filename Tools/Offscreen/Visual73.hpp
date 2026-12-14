#pragma once
void visuals(g::Scene& s,Device& gpu,filesystem::path dir,bool movie){
 auto motor=s.motor;auto initial=s.weather;auto fire=s.fire;
 auto reset=[&](const wchar_t* preset){
 s.motor=motor;s.animator={};s.animator.tick(s.geometry.library,"idle",0);s.frame.weather[23].x+=1;s.heading=0;s.clock={};s.weather=initial;s.weather.t=0;s.fire=fire;
 s.weather.select(preset,true);s.update(0,0,0,false,16.f/9);};
 auto shot=[&](string name){gpu.draw(true,(dir/(name+".bmp")).string().c_str());};
 auto settle=[&](int v,string name){
 camera(s,v,16.f/9);for(int i=0;i<16;i++)gpu.draw();shot(name);};
 if(!movie){
 reset(L"01_Clear");
 for(int v=0;v<=11;v++)settle(v,poses[v].name);
 for(auto n:{L"04_HeavyRain",L"05_Thunderstorm",L"07_Mist",L"10_Moonlight",L"12_Snowpack",L"13_Blizzard",L"06_AfterRain"}){
 reset(n);
 if(s.weather.current.particles.x>0)s.weather.wet.value=.61f;
 if(s.weather.current.particles.y>0)s.weather.snow.value=.43f;
 if(s.weather.current.particles.w>0)s.weather.bolt.flash=1.1f;
 s.weather.tick(s,0);s.fire.tick(s,0);settle(1,winrt::to_string(n));
 if(s.weather.wet.value>.4f){settle(10,"Pool_"+winrt::to_string(n));settle(8,"Glass_"+winrt::to_string(n));}
 }
 reset(L"10_Moonlight");s.update(1./60,1,0,true,16.f/9);settle(2,"Shadow");
 return;}
 int seq=0;
 for(string name:{"Off","FXAA","TAA","Flame","Rain","Snow","Transition","Puddle","Day","Shadow"}){
 reset(seq==5?L"16_HeavySnow":seq==7?L"04_HeavyRain":seq==9?L"10_Moonlight":L"01_Clear");
 s.frame.aa.x=float(min(seq,2));
 if(seq==7)s.weather.wet.value=.96f;
 if(seq==8){s.weather.clock.hour=12;s.weather.clock.speed=2.7f;}
 if(seq==6)s.weather.blend=.48f;
 if(seq==4){s.weather.select(L"04_HeavyRain");s.weather.blend=.65f;}
 auto base=poses[1];
 for(int k=-12;k<96;k++){
 float t=max(0,k)/24.f;
 if(seq==6&&k==2)s.weather.select(L"04_HeavyRain");
 if(seq==6&&k==52)s.weather.select(L"13_Blizzard");
 float dt=k<0?0:1.f/24;
 int view=seq==3?8:seq==7?10:seq==9?2:1;
 bool move=seq<=2||seq==9;
 s.update(dt,move?(k<24||k>=72?1.f:-1.f):0.f,0,false,16.f/9);
 if(seq==4||seq==5)s.weather.tick(s,dt*11);
 if(seq<=2){float a=t*XM_PI*.5f;poses[1].eye={6*sinf(a),base.eye.y-3*sinf(.5f*a),base.eye.z+3*(1-cosf(a))};}
 camera(s,view,16.f/9);
 if(k<0)gpu.draw();else shot(name+"_"+to_string(1000+k));
 }
 poses[1]=base;seq++;}
}
