#pragma once
#include <psapi.h>
struct Meter {
 ofstream out;
 IDXGIAdapter3* adapter;
 DXGI_QUERY_VIDEO_MEMORY_INFO mem{};
 PROCESS_MEMORY_COUNTERS_EX proc{};
 Meter(filesystem::path dir,IDXGIAdapter3* a):out(dir/"Frames.csv"),adapter(a){
 out<<"test,index,view,animation,wallMs,cpuSubmitMs,gpuMs,shadowMs,screenMs,postMs,geometryDraws,instances,visibleTriangles,culled,localBytes,privateBytes,textureBytes,forwardMs,reflectionMs,weatherMs,temporalMs\n";}
 void sample(g::Scene& s,Device& gpu,string label,int i,int view,chrono::steady_clock::time_point start){
 gpu.draw(true);
 double wall=chrono::duration<double,milli>(chrono::steady_clock::now()-start).count();
 if(i%20==0){adapter->QueryVideoMemoryInfo(0,DXGI_MEMORY_SEGMENT_GROUP_LOCAL,&mem);
 GetProcessMemoryInfo(GetCurrentProcess(),(PROCESS_MEMORY_COUNTERS*)&proc,sizeof(proc));}
 auto p=gpu.lastCompleted;
 uint64_t bytes=0;for(int k=0;k<s.mips;k++){auto side=max(1,s.size>>k);bytes+=4ull*s.layers*side*side;}
 out<<label<<','<<i<<','<<poses[view].name<<','<<s.mode<<','<<wall<<','<<p.cpuSubmitMs<<','<<p.gpuMs<<','<<p.shadowMs<<','<<p.aoMs<<','<<p.postMs<<','<<p.draws<<','<<p.instances<<','<<p.triangles<<','<<p.culled<<','<<mem.CurrentUsage<<','<<proc.PrivateUsage<<','<<bytes<<','<<p.lightMs<<','<<p.reflectMs<<','<<p.weatherMs<<','<<p.temporalMs<<'\n';
 }
};
void benchmark(g::Scene& s,Device& gpu,Meter& m){
 auto f=s.frame;auto motor=s.motor;auto lamps=s.lights;
 for(string name:{"Primary","Reference","NoAO","NoContact","NoIBL","NoGGX","NoCascades","NoShadow","NoBloom","NoPoints","NoSpots","NoSun","SDR"}){
 s.frame=f;s.motor=motor;s.animator={};s.heading=0;s.lights=lamps;s.clock={};
 auto& b=s.frame;
 if(name=="NoAO")b.features.x=0;
 if(name=="NoContact")b.features.y=0;
 if(name=="NoIBL")b.features.z=0;
 if(name=="NoGGX")b.features.w=0;
 if(name=="NoCascades")b.shadows.y=0;
 if(name=="NoShadow")b.shadows.x=b.shadows.y=0;
 if(name=="NoBloom")b.post.y=0;
 if(name=="NoSun")b.sunColor={};
 if(name=="SDR"){b.post={};b.features={};b.shadows.y=0;}
 for(auto& l:s.lights)if((name=="NoPoints"&&l.cone.w<0)||(name=="NoSpots"&&l.cone.w>=0))l.colorPower.w=0;
 bool mainRun=name=="Primary";
 for(int i=mainRun?-64:-8;i<(mainRun?1000:64);i++){
 auto start=chrono::steady_clock::now();
 int v=mainRun?array<int,4>{1,0,3,7}[max(i,0)/250]:1;
 int k=max(i,0)%120;
 s.update(1./60,i<0?0.f:k<30||k>=90?1.f:-1.f,0,(i/120)%2!=0,16.f/9);
 camera(s,v,16.f/9);
 if(i<0)gpu.draw(true);else m.sample(s,gpu,name,i,v,start);
 }m.out.flush();}
}

