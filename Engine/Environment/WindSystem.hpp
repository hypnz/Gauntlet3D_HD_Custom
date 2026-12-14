#pragma once
#include "../Core/Json.hpp"
namespace g {
struct WindSystem{
 float angle=0;
 Q sample(float t,float speed,V p){
 float a=angle+.13f*sinf(t*.8f+p.x*.03f);
 float g=speed*(1+.24f*sinf(t*1.1f)+.09f*sinf(t*3+p.z*.1f));
 return {cosf(a)*g,sinf(a)*g,g,a};}
};
}

