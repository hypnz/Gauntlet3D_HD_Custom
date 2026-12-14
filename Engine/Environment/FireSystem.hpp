#pragma once
#include "../Graphics/Geometry.hpp"
#include "../Core/Json.hpp"
#undef GetObject
namespace g {
struct FireSource {
 V pos;int lamp,seed,mode;
 float height,width,temp,turb,brightness,wind,smoke,embers,power,radius,speed,rain,quality;
 V edge,mid,core;
};
struct FireSystem{
 std::vector<FireSource> sources;
 double seconds=0;bool enabled=true;
 void load(fs::path dir,Obj cfg,Geometry& geo,size_t n){
 auto presets=parse(read(dir/str(cfg,L"library")));
 for(auto entry:arr(cfg,L"emitters")){
 auto a=entry.GetObject(),p=presets.GetNamedObject(a.GetNamedString(L"preset"));
 auto mode=str(a,L"shelter");
 int index=num(a,L"light");require(index>=0&&size_t(index)<n,"Invalid flame light");
 sources.push_back({xyz(arr(a,L"position")),index,num(a,L"seed"),mode=="indoor"?2:mode=="enclosed"?1:0,
 real(p,L"height"),real(p,L"width"),real(p,L"temperature"),real(p,L"turbulence"),real(p,L"brightness"),real(p,L"windSensitivity"),real(p,L"smoke"),real(p,L"embers"),real(p,L"light"),real(p,L"radius"),real(p,L"speed"),real(p,L"rainSensitivity"),real(p,L"quality"),xyz(arr(p,L"edge")),xyz(arr(p,L"middle")),xyz(arr(p,L"core"))});
 }
 require(sources.size()<=50,"Fire budget exceeded");
 if(!cfg.HasKey(L"insert"))return;
 Surface glass;glass.base={.42f,.31f,.19f,.095f};glass.factors={.05f,.24f,0,2};glass.emission.w=-2;
 for(auto& i:geo.instances)if(i.material==11)i.material=19+int(geo.materials.size());
 geo.materials.push_back(glass);
 auto doc=parse(read(dir/str(cfg,L"insert")));
 for(auto item:arr(doc,L"parts")){
 auto part=item.GetObject();std::vector<Vertex> verts;
 for(auto v:arr(part,L"vertices")){
 auto a=v.GetArray();Vertex x{};x.p={component(a,0),component(a,1),component(a,2)};x.n={component(a,3),component(a,4),component(a,5)};x.tint={1,1,1,1};verts.push_back(x);}
 auto first=unsigned(geo.indices.size());geo.index(verts);
 auto mesh=geo.mesh(first,unsigned(verts.size()));
 Surface m;m.base=xyzw(arr(part,L"color"));m.factors={real(part,L"metal"),.39f,0,0};
 for(auto& src:sources)if(src.mode==1){Instance i{mesh,19+int(geo.materials.size())};i.transform.t=src.pos;geo.instances.push_back(i);}
 geo.materials.push_back(m);}
 }
 template<class SceneType>void tick(SceneType& s,float dt){
 seconds+=dt;
 if(sources.empty())return;
 auto& f=s.frame;f.fireInfo={float(seconds),enabled?float(sources.size()):0,1,0};
 int i=0;
 for(auto& a:sources){
 auto& l=s.lights.at(a.lamp);
 float t=float(seconds)*a.speed,seed=float(a.seed);
 float noise=.44f*sinf(t*7+seed)+.27f*sinf(t*13.39f+seed*3)+.29f*sinf(t*3.1f+seed*.5f);
 float shrink=a.mode?1:std::max(.08f,1-f.weather[1].x*a.rain);
 float intensity=enabled?shrink*(1+.09f*noise):0;
 float base=a.mode==1?.305f:0;
 auto q=f.fires[i++];
 q[0]={a.pos.x,a.pos.y+base,a.pos.z,seed};
 q[1]={a.height*shrink*(1+.14f*noise),a.width*(1-.09f*noise),a.turb,t};
 float bend=a.mode==2?0:a.wind;
 q[2]={f.weather[2].x*bend,f.weather[2].y*bend,a.brightness*intensity,a.quality};
 q[3]={a.edge.x,a.edge.y,a.edge.z,a.smoke};
 q[4]={a.mid.x,a.mid.y,a.mid.z,a.embers};
 q[5]={a.core.x,a.core.y,a.core.z,float(a.mode)};
 float range=a.radius*(1+.033f*noise);
 l.positionRange={a.pos.x+.025f*noise,a.pos.y+base+q[1].x*.5f,a.pos.z+.018f*sinf(t*7+seed),range*range};
 float warmth=std::clamp(a.temp/1960.f+.06f*noise,.6f,1.4f);
 float day=f.weather[0].x?f.weather[6].w:1;
 l.colorPower={a.mid.x,a.mid.y*warmth,(a.mid.z+.085f)*warmth,a.power*intensity*day};
 }
 }
};
}
