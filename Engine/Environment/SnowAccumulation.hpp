#pragma once
#include "../Core/Json.hpp"
namespace g {
struct SnowAccumulation{
 float value=0,freeze=0,melt=0;
 Q tracks[8]{};int next=0;V prev{};
 float tick(float dt,float snow,float temp,V p,float heading,bool grounded){
 float loss=std::min(value,dt*melt*std::max(0.f,temp));
 value=std::clamp(value+dt*freeze*snow-loss,0.f,1.f);
 for(auto& a:tracks)a.w=std::max(0.f,a.w-dt*(.014f+snow*.2f));
 if(grounded&&value>.02f&&len(p-prev)>.95f){
 float sign=next%2?.28f:-.28f;
 tracks[next]={p.x+sign*cosf(heading),p.y,p.z-sign*sinf(heading),1};
 next=(next+1)%8;prev=p;}
 return loss;}
};
}

