#pragma once
#include "../Core/Json.hpp"
namespace g {
struct Atmosphere{
 V center{};float span=0;
 template<class F> void update(F& f,const F& dry,TimeOfDay clock,float cloud,float flash){
 auto sun=clock.direction();auto at=XMLoadFloat3(&center);
 f.light=mat(XMMatrixLookAtLH(at+XMLoadFloat3(&sun),at,XMVectorSet(0,1,0,0))*XMMatrixOrthographicLH(span,span,1,len(sun)*2));
 f.sun={sun.x,sun.y,sun.z,dry.sun.w};
 float day=clock.day(),gold=expf(-fabsf(clock.altitude())*5)*day;
 float light=(1-cloud*.83f)*(.13f+.95f*day);
 f.sunColor={light*(.34f+.38f*day+gold)+flash,light*(.5f+.21f*day-.32f*gold)+flash,light*(.92f-.19f*day-.6f*gold)+flash*1.2f,1};
 f.ambient.w=dry.ambient.w*(1+.16f*(1-day));
 f.weather[4]={day,gold,flash,.08f+day*(.98f-.24f*cloud)+flash*.3f};
 }
};
}

