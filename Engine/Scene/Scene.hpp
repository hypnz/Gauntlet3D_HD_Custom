#pragma once
#include "../../Tools/AssetImporter/Model.hpp"
#include "../Camera/Follow.hpp"
#include "../Environment/WeatherSystem.hpp"
#include "../Environment/FireSystem.hpp"
#include "../Core/Json.hpp"
#include "../Graphics/Geometry.hpp"
namespace g {
struct Light {
  Q positionRange, colorPower, cone{0,-1,0,-1}, attenuation{3,1,1,0};
};
struct Frame {
  M vp, light;
  Q eye, hero, sun, ambient, sunColor, contact, sky, ground;
 Q grade{1,1,1,1},post{},features{},shadows{},weather[24]{};
 M inverseVP{},nearShadow{},roofVP{}; Q recipes[19][5]{},response[19]{},fireInfo{},fires[50][6]{};
 M oldVP{};Q oldHero{},oldWind{},aa{},screen{},renderOpts{},quality{},extra{};M atlasVP[30]{};Q fieldOrigin{},fogZone{},semantic[19]{};std::array<uint32_t,4> gridLights[256]{};
};
struct Document{Library lib;std::vector<Instance> parts;std::vector<std::pair<int,Skin>> skins;};
struct Actor{std::string id,doc,key;TRS local;M world;bool visible=true,active=true;int parent=-1;float speed=1;Animator player;size_t begin;};
struct Scene {
 std::map<std::string,Document> docs;std::vector<Actor> actors;
 void addActors(const fs::path&,Obj);
 void tickActors(float);
  Geometry geometry;
  std::vector<std::pair<int, Skin>> skins;
  World world;
  Motor motor;
  Follow camera;
  Clock clock;
  Animator animator;
  Frame frame{},dry{};WeatherSystem weather;FireSystem fire;
  std::vector<Light> lights;
  std::vector<M> matrices;
  float heading = 0;
  fs::path surfaces;
  int size, layers, mips;
  std::string mode = "idle";
  std::vector<std::string> events;
  void load(const fs::path &,bool allowActors=true);
  void update(double dt, float dx, float dz, bool fast, float aspect) {
    auto &l = geometry.library;
    events.clear();
    clock.advance(dt, [&](float step) {
      V input{dx * cosf(camera.yaw) + dz * sinf(camera.yaw), 0,
              dz * cosf(camera.yaw) - dx * sinf(camera.yaw)};
      if (len(input) > .001f)
        heading += remainderf(atan2f(input.x, input.z) - heading, XM_2PI) *
                   (1 - expf(-12 * step));
      auto before = motor.p;
      motor.move(world, input, fast, step);
      auto diff = motor.p - before;
      mode = hypotf(diff.x, diff.z) > .001f ? (fast ? "run" : "walk") : "idle";
      if (!l.states.empty()) {
        animator.tick(l, mode, step);
        events.insert(events.end(), animator.fired.begin(),
                      animator.fired.end());
      }
    });
    if (animator.pose.empty())
      animator.pose = l.rig.rest;
    matrices = l.rig.world(animator.pose);
    for (auto &[node, skin] : skins) {
      auto palette = skin.palette(matrices, node);
      matrices.insert(matrices.end(), palette.begin(), palette.end());
    }
    tickActors(float(dt));
    frame.hero = {motor.p.x, motor.p.y, motor.p.z, heading};
    weather.tick(*this,float(dt));fire.tick(*this,float(dt));
    if(weather.on&&frame.quality.z>0){frame.weather[6].x=frame.quality.z;
    frame.weather[0].w=std::min(50000.f,frame.weather[0].w*frame.quality.w);}
    camera.update(world, motor.p, aspect, frame.vp, frame.eye);
  }
};
} // namespace g
