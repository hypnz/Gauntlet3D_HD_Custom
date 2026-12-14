#pragma once
#undef GetObject
#include "TimeOfDay.hpp"
#include "Atmosphere.hpp"
#include "LightningSystem.hpp"
#include "WindSystem.hpp"
#include "WeatherZones.hpp"
#include "Precipitation.hpp"
#include "SurfaceWetness.hpp"
#include "SnowAccumulation.hpp"
namespace g {
struct WeatherSystem{
 struct State {Q particles,air,tint;};
 State current{},target{};
 TimeOfDay clock;Atmosphere sky;WeatherZones zones;Precipitation pool;
 WindSystem wind;SurfaceWetness wet;SnowAccumulation snow;LightningSystem bolt;
 bool on=false,legacy=false,shafts=false,surfaces=false,volume=false;
 Obj presets{nullptr},flags{nullptr};
 int seed=0,steps=0;
 float t=0,blend=0,goal=0;
 std::vector<float> powers;
 Q response[19]{};
 void select(winrt::hstring name,bool reset=false){
 auto o=presets.GetNamedObject(name);
 V tint=xyz(arr(o,L"tint"));
 target={{real(o,L"rain"),real(o,L"snow"),real(o,L"motes"),real(o,L"storm")},
 {real(o,L"cloud"),real(o,L"fog"),real(o,L"wind"),real(o,L"temp")},
 {tint.x,tint.y,tint.z,real(o,L"mist")}};
 goal=real(o,L"hour");
 if(reset){current=target;clock.hour=goal;wet.value=real(o,L"wet");snow.value=real(o,L"pack");}
 }
 void load(fs::path file,V center,float span){
 auto cfg=parse(read(file));sky={center,span};on=true;
 presets=parse(read(file.parent_path()/str(cfg,L"library")));
 zones.load(cfg);flags=obj(cfg,L"features");
 auto quality=obj(cfg,L"budgets").GetNamedArray(cfg.GetNamedString(L"quality"));
 pool.budget=int(component(quality,0));steps=int(component(quality,1));
 require(pool.budget>=0&&pool.budget<=250000&&steps>0&&steps<=32,"weather quality");
 seed=num(cfg,L"seed");bolt.state=seed;wind.angle=real(cfg,L"windAngle");
 wet.dry=real(cfg,L"dry");wet.soak=real(cfg,L"soak");snow.freeze=real(cfg,L"freeze");snow.melt=real(cfg,L"melt");
 bolt.dist=real(cfg,L"thunderMeters");bolt.power=real(cfg,L"flashIntensity");
 bolt.reduced=cfg.GetNamedBoolean(L"reducedFlashes");
 clock.speed=real(cfg,L"hoursPerSecond");blend=real(cfg,L"blend");
 legacy=cfg.GetNamedBoolean(L"legacySky");
 for(int i=0;i<19;i++)response[i]={component(arr(cfg,L"responses"),i),component(arr(cfg,L"flex"),i),0,0};
 select(cfg.GetNamedString(L"preset"),true);
 }
 template<class SceneType>void tick(SceneType& s,float dt){
 if(!on)return;
 auto& f=s.frame;auto w=f.weather;
 auto p=s.motor.p;auto z=zones.at(p);
 float a=blend>0?1-expf(-dt/blend):1;
 auto mix=[&](Q& v,Q dst){XMStoreFloat4(&v,XMVectorLerp(XMLoadFloat4(&v),XMLoadFloat4(&dst),a));};
 mix(current.air,target.air);mix(current.tint,target.tint);mix(current.particles,target.particles);
 if(!clock.speed)clock.hour+=a*remainderf(goal-clock.hour,24);
 clock.advance(dt);t+=dt;
 auto air=current.air,types=current.particles;
 types.x*=z.x;types.y*=z.x;types.z*=z.x;
 bolt.tick(dt,flags.GetNamedBoolean(L"lightning")?types.w:0,s.events);
 wet.tick(dt,types.x,snow.tick(dt,types.y,air.w+z.w,p,s.heading,s.motor.grounded));
 w[0]={1,t,float(seed),float(flags.GetNamedBoolean(L"particles")?pool.count(types):0)};
 w[7].x=air.w+z.w;w[1]=types;w[2]=wind.sample(t,flags.GetNamedBoolean(L"wind")?air.z*z.y:0,p);
 bool surf=flags.GetNamedBoolean(L"surfaces");
 w[3]={surf?wet.value:0,surf?snow.value:0,air.x,air.y*z.z};
 w[5]=current.tint;
 w[6]={float(flags.GetNamedBoolean(L"atmosphere")?steps:0),legacy?0.f:1.f,float(flags.GetNamedBoolean(L"shafts")),1.4f-.53f*clock.day()};
 for(int i=0;i<8;i++)w[i+8]=snow.tracks[i];
 for(int i=0;i<19;i++)f.response[i]=response[i];
 sky.update(f,s.dry,clock,air.x,bolt.flash);
 if(powers.empty())for(auto& l:s.lights)powers.push_back(l.colorPower.w);
 for(size_t i=0;i<powers.size();i++)s.lights[i].colorPower.w=powers[i]*w[6].w;
 }
};
}
