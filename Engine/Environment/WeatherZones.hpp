#pragma once
#include "../Core/Json.hpp"
namespace g {
struct WeatherZones{
 struct Box{V center,extent;float feather;Q profile;};
 std::vector<Box> zones;
 Q base{};
 void load(Obj cfg){
 auto profiles=obj(cfg,L"profiles");
 base=xyzw(profiles.GetNamedArray(cfg.GetNamedString(L"zone")));
 for(auto entry:arr(cfg,L"zones")){
 auto z=entry.GetObject();zones.push_back({xyz(arr(z,L"center")),xyz(arr(z,L"extent")),real(z,L"feather",2),xyzw(profiles.GetNamedArray(z.GetNamedString(L"zone")))});
 }}
 Q at(V p)const{
 Q out=base;
 for(auto& z:zones){
 auto a=p-z.center;
 float d=std::max({fabsf(a.x)-z.extent.x,fabsf(a.y)-z.extent.y,fabsf(a.z)-z.extent.z});
 float t=std::clamp(1-d/std::max(.01f,z.feather),0.f,1.f);
 XMStoreFloat4(&out,XMVectorLerp(XMLoadFloat4(&out),XMLoadFloat4(&z.profile),t*t*(3-2*t)));}
 return out;}
};
}

