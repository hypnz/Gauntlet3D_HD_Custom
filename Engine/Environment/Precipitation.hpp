#pragma once
#include "../Core/Json.hpp"
namespace g {
struct Precipitation{
 int budget=0;
 int count(Q types)const{return int(budget*std::clamp(types.x+types.y+types.z,0.f,1.f));}
};
}

