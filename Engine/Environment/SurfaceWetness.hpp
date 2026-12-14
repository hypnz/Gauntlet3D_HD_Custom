#pragma once
#include "../Core/Json.hpp"
namespace g {
struct SurfaceWetness{
 float value=0,dry=0,soak=0;
 void tick(float dt,float rain,float runoff){value=std::clamp(value+dt*(soak*rain-dry*(1-rain))+runoff,0.f,1.f);}
};
}

