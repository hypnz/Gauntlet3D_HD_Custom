#pragma once
#include "../Core/Json.hpp"
namespace g {
struct LightningSystem{
 float due=1,flash=0,dist=900,power=1;bool reduced=false;
 std::vector<float> pending;unsigned state=1;
 void tick(float dt,float period,std::vector<std::string>& events){
 flash*=expf(-dt*9);
 if(period>0&&(due-=dt)<=0){
 state=1664525u*state+1013904223u;due=std::max(.6f,period*(.7f+.6f*(state>>8)/16777216.f));
 flash=reduced?0:power;pending.push_back(dist/343);}
 for(auto& t:pending){t-=dt;if(t<=0)events.push_back("weather.thunder");}
 std::erase_if(pending,[](float t){return t<=0;});
 }
};
}

