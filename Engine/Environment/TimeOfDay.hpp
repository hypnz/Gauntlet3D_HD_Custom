#pragma once
#include "../Core/Json.hpp"
namespace g {
struct TimeOfDay{
 float hour=14,speed=0;
 void advance(float dt){hour=fmodf(hour+dt*speed,24);if(hour<0)hour+=24;}
 float altitude()const{return sinf((hour-6)*XM_PI/12);}
 float day()const{return std::clamp(.5f+3*altitude(),0.f,1.f);}
 V direction()const{return {48*cosf((hour-6)*XM_PI/12)*(altitude()<0?-1:1),8+48*fabsf(altitude()),23};}
};
}

