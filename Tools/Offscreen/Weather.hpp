#pragma once
void weatherSuite(g::Scene& s,Device& gpu,Meter& m,filesystem::path dir){
 auto original=s.weather;
 ofstream report(dir/"Conditions.csv");report<<"preset,hour,wet,snow,wind,particles,flash,thunder\n";
 map<string,winrt::hstring> names;
 for(auto pair:original.presets)names[winrt::to_string(pair.Key())]=pair.Key();
 for(auto& [key,name]:names){
 s.weather=original;s.weather.select(name,true);
 auto& w=s.weather;
 int ticks=key=="05_Thunderstorm"?62:key=="16_HeavySnow"?1800:480;
 int thunder=0;
 for(int k=0;k<ticks;k++){s.events.clear();w.tick(s,1.f/60);thunder+=int(s.events.size());}
 camera(s,1,16.f/9);
 auto take=[&](string label,int v){camera(s,v,16.f/9);auto path=(dir/(label+".bmp")).string();gpu.draw(true,path.c_str());};
 take(key,1);
 if(key=="04_HeavyRain"){take("WetStoneMud",4);take("WetTimber",7);}
 if(key=="06_AfterRain")take("Puddles",4);
 if(key=="12_Snowpack")take("SnowDetail",4);
 if(key=="01_Clear"){take("DryStone",4);take("DryTimber",7);}
 camera(s,1,16.f/9);
 report<<key<<','<<w.clock.hour<<','<<w.wet.value<<','<<w.snow.value<<','<<s.frame.weather[2].z<<','<<s.frame.weather[0].w<<','<<w.bolt.flash<<','<<thunder<<endl;
 auto startWeather=w;
 auto measure=[&](string test,int opt){
 w=startWeather;
 for(int j=-8;j<64;j++){
 auto start=chrono::steady_clock::now();w.tick(s,1.f/60);
 auto b=s.frame.weather;
 if(opt==1)b[0].w=0;
 if(opt==2)b[6].x=0;
 if(opt==3)b[6].z=0;
 if(opt==4)b[3].x=b[3].y=0;
 if(opt==5)b[2]={};
 if(opt==6)b[6].y=0;
 if(j<0)gpu.draw(true);else m.sample(s,gpu,test,j,1,start);
 }};
 measure(key,0);
 if(key=="04_HeavyRain"){int opt=0;for(string effect:{"Particles","Fog","Shafts","Wet","Wind","Sky"})measure("RainNo"+effect,++opt);}
 if(key=="13_Blizzard"){measure("NoSnowParticles",1);measure("NoSnowCover",4);}
 }
 auto& w=s.weather;w=original;w.select(L"05_Thunderstorm",true);w.bolt.reduced=true;
 bool heard=false;for(int i=0;i<300;i++){s.events.clear();w.tick(s,1.f/60);heard|=!s.events.empty();g::require(!w.bolt.flash,"Reduced flash");}
 g::require(heard,"Thunder missing");w.select(L"01_Clear");
 auto before=w.current.particles.x;w.tick(s,.2f);g::require(w.current.particles.x>0&&w.current.particles.x<before,"Transition");
}
