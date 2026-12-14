#pragma once
void fireSuite(g::Scene& s,Device& gpu,Meter& m,filesystem::path dir,int action){
 auto pose=[&](int v){camera(s,v,16.f/9);};
 auto take=[&](int v,string name){
 pose(v);auto path=(dir/(name+".bmp")).string();gpu.draw(true,path.c_str());};
 if(action==-5){take(8,"Original");take(5,"OriginalWide");return;}
 auto& f=s.fire;auto& w=s.weather;
 g::require(f.sources.size()==5&&w.on,"Expected lantern fixtures");
 auto original=f.sources;auto lights=s.lights;
 auto select=[&](const wchar_t* name){
 w.select(name,true);w.t=0;f.seconds=0;
 };
 auto step=[&](float dt){w.tick(s,dt);f.tick(s,dt);};
 if(action==-4){
 for(int i=0;i<3;i++){
 select(i==2?L"04_HeavyRain":L"01_Clear");
 if(i==2)w.wet.value=.79f;
 for(int k=0;k<240;k++){
 if(i==2&&k==105)w.target.air.z=22;
 if(i==2&&k==173)w.target.air.z=6;
 if(i==1)s.update(1./24,k%96<48?1.f:-1.f,0,false,16.f/9);else step(1.f/24);
 take(i==1?1:8,"Seq"+to_string(i)+"_"+to_string(1000+k));}
 }return;}
 select(L"01_Clear");f.enabled=false;step(0);take(8,"Unlit");
 f.enabled=true;step(.43f);
 take(8,"Wick");take(5,"Wide");take(1,"Gameplay");take(9,"Multiple");
 step(.35f);take(8,"WickB");
 select(L"04_HeavyRain");w.wet.value=.92f;step(.5f);take(8,"Rain");take(10,"WetStone");
 select(L"01_Clear");w.current.air.z=w.target.air.z=22;step(.14f);take(8,"Wind");
 select(L"10_Moonlight");step(.63f);take(8,"Night");take(1,"NightGameplay");
 if(action==-6)return;
 select(L"01_Clear");step(0);
 ofstream table(dir/"Fire.csv");table<<"flames,frame,gpuMs,draws,particleSlots,localBytes,extraBytes\n";
 long long base=0;
 for(int count:{0,1,5,10,25,50}){
 f.sources.clear();s.lights.clear();w.powers.clear();
 for(int j=0;j<count;j++){
 auto a=original[j%5];auto l=lights[a.lamp];a.lamp=j;
 if(count>5){a.pos={float(j%10)*2.5f-11,1,float(j/10)*3-6};a.seed+=71*j;}
 f.sources.push_back(a);s.lights.push_back(l);}
 s.dry.sun.w=float(count);s.frame.fireInfo={};
 pose(1);
 for(int j=-16;j<128;j++){
 auto start=chrono::steady_clock::now();step(1.f/60);
 if(j<0){gpu.draw(true);continue;}
 m.sample(s,gpu,"Fire"+to_string(count),j,1,start);
 auto p=gpu.lastCompleted;
 if(!count&&!j)base=m.mem.CurrentUsage;
 table<<count<<','<<j<<','<<p.gpuMs<<','<<p.draws<<','<<count*8<<','<<m.mem.CurrentUsage<<','<<(long long)m.mem.CurrentUsage-base<<'\n';
 }}
}
