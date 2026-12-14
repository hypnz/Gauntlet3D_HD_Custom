#include "Scene.hpp"
#include "../Resources/LayerPool.hpp"
#include "../Resources/Image.hpp"
#undef GetObject
namespace g {
#include "Actors.inl"
#include "Groups73.inl"
void Scene::load(const fs::path &path,bool allowActors) {
  require(geometry.instances.empty(), "Load into a fresh scene");
  auto o = parse(read(path));
 for(int i=0;i<19;i++)frame.semantic[i]={float((std::min)(i,14)),0,0,i>=12?.18f:1};
  require(num(o, L"version") == 1, "Scene version");
  auto rel = [&](auto k) { return path.parent_path() / fs::u8path(str(o, k)); };
  if(o.HasKey(L"graphics")){
 auto gfx=obj(o,L"graphics");frame.grade=xyzw(arr(gfx,L"grade"));frame.post=xyzw(arr(gfx,L"post"));frame.features=xyzw(arr(gfx,L"features"));frame.shadows=xyzw(arr(gfx,L"shadows"));}
 auto layout = obj(o, L"layout");
  size = num(layout, L"size");
  layers = num(layout, L"layers");
  mips = num(layout, L"mips");
  require(size > 0 && size <= 8192 && layers > 0 && layers <= 2048 &&
              mips > 0 && mips <= 14 && (size >> (mips - 1)) > 0,
          "Invalid array layout");
  if(o.HasKey(L"materials")){
 auto library=parse(read(rel(L"materials")));
 auto specs=arr(library,L"materials");
 if(library.HasKey(L"categories")){
 const std::vector<std::string> names={"Soil", "Stone", "Timber", "Brick", "Vegetation", "Metal", "Gravel", "Wall", "Path", "Dirt", "Mud", "Emissive", "Fabric", "Leather", "Trim", "Skin", "Hair", "Glass", "Water", "Fire", "Imported"};
 for(int idx=0;idx<19;idx++){
 auto spec=specs.GetObjectAt(idx);auto name=str(spec,L"category");auto found=std::find(names.begin(),names.end(),name);
 require(found!=names.end(),"Unknown material semantic");
 auto a=obj(library,L"categories").GetNamedObject(winrt::to_hstring(name));
 frame.semantic[idx]={float(found-names.begin()),real(a,L"roughnessBias"),real(a,L"variation"),real(a,L"snow",1)};}}
 require(specs.Size()==19,"Profile count");
 for(int i=0;i<19;i++){
 auto entry=specs.GetObjectAt(i);int k=0;
 for(auto field:{L"layers",L"uv",L"surface",L"response",L"tint"})frame.recipes[i][k++]=xyzw(arr(entry,field));
 auto& v=frame.recipes[i][0];for(float value:{v.x,v.y,v.z,v.w,frame.recipes[i][2].x})require(value>=-1&&value<layers&&value==floorf(value),"Texture index");
 }}
 bool native = str(o, L"format") == "gltf";
  uint64_t total = 0;
  for (int i = 0; i < mips; i++)
    total += uint64_t(size >> i) * (size >> i) * 4 * layers;
  if (!native) {
    require(layers >= 38, "Missing legacy surface slots");
    surfaces = rel(L"surfaces");
    require(Asset(surfaces, 4).payload().size() == total,
            "Missing surface levels");
  }
  world.load(rel(L"collision"));
  motor.p = xyz(arr(o, L"spawn"));
  heading = real(o, L"heading");
  motor.walk = real(o, L"walk");
  motor.run = real(o, L"run");
  motor.step = real(o, L"step");
  motor.gravity = real(o, L"gravity");
  motor.minY = cosf(XMConvertToRadians(real(o, L"slope")));
  motor.body = {real(o, L"radius"), real(o, L"height")};
  require(motor.body.radius > 0 && motor.body.height >= 2 * motor.body.radius &&
              motor.gravity > 0 && motor.step > 0 && motor.walk > 0 &&
              motor.run >= motor.walk,
          "Invalid motor");
  auto c = obj(o, L"camera");
  camera = {real(c, L"zoom"),        real(c, L"min"),
            real(c, L"max"),         XMConvertToRadians(real(c, L"pitch")),
            real(c, L"lead"),        real(c, L"fov"),
            real(c, L"focusHeight"), real(c, L"near"),
            real(c, L"far"),         real(c, L"obstructionRadius")};
  require(camera.minZoom > 0 && camera.minZoom <= camera.maxZoom &&
              camera.nearZ > 0 && camera.farZ > camera.nearZ &&
              camera.fov > 0 && camera.fov < XM_PI && camera.radius > 0,
          "Invalid lens");
  auto l = obj(o, L"lighting");
  auto pack = [](V v, float a) { return Q{v.x, v.y, v.z, a}; };
  for (auto li : arr(l, L"lights")) {
    auto a = li.GetObject();
    float r = real(a, L"range");
    require(r > 0, "Light range");
    lights.push_back({pack(xyz(arr(a, L"position")), r * r),
                      pack(xyz(arr(a, L"color")), real(a, L"intensity"))});
      if(a.HasKey(L"spot"))lights.back().cone=xyzw(arr(a,L"spot"));
      if(a.HasKey(L"attenuation"))lights.back().attenuation=xyzw(arr(a,L"attenuation"));
  }
  auto sun = xyz(arr(l, L"sun")), center = xyz(arr(l, L"shadowCenter"));
  float span = real(l, L"shadowSpan");
  require(span > 0 && hypotf(sun.x, sun.z) > 0, "Shadow camera");
  frame.sun = pack(sun, float(lights.size()));
  frame.sunColor = pack(xyz(arr(l, L"sunColor")), 1);
  frame.ambient = pack(xyz(arr(l, L"ambient")), real(l, L"exposure"));
  frame.sky = xyzw(arr(l, L"sky"));
  frame.ground = xyzw(arr(o,L"ground"));
  require(frame.ground.y > frame.ground.x && frame.ground.w > 0, "Invalid ground profile");
  frame.contact = xyzw(arr(l, L"contact"));
  auto at = XMLoadFloat3(&center);
  frame.light = mat(
      XMMatrixLookAtLH(at + XMLoadFloat3(&sun), at, XMVectorSet(0, 1, 0, 0)) *
      XMMatrixOrthographicLH(span, span, 1, len(sun) * 2));
  auto &g = geometry;
  auto &lib = g.library;
  auto file = rel(L"geometry");
  auto bindings = arr(o, L"instances");
  if (str(o, L"format") == "gltf") {
    auto model = importModel(file);
    lib = std::move(model.library);

    // Convert node transforms to the same handedness as mirrored vertices.
    for (auto &node : lib.rig.rest) {
      node.t.z *= -1;
      node.q.x *= -1;
      node.q.y *= -1;
    }
    for (auto &[key, clip] : lib.clips)
      for (auto &track : clip.tracks)
        for (auto &v : track.values) {
          if (track.path == "translation")
            v.z *= -1;
          else if (track.path == "rotation") {
            v.x *= -1;
            v.y *= -1;
          }
        }
    layers = int(std::max<size_t>(1, model.images.size()));
    require(layers <= 2048 && uint64_t(layers) * size * size * 6 <= 1073741824,
            "Texture budget");
    for (auto &bytes : model.images) {
      auto pixels = decode(bytes, size, mips);
      g.textures.insert(g.textures.end(), pixels.begin(), pixels.end());
    }
    if (model.images.empty())
      for (int k = 0; k < mips; k++)
        g.textures.resize(g.textures.size() + 4 * (size >> k) * (size >> k),
                          255);
    for (auto &m : model.materials) {
      auto layer = [&](std::string key) {
        auto t = m.textures.find(key);
        if (t == m.textures.end())
          return -1.f;
        require(t->second.uv == 0, "Secondary UV draw unsupported");
        return float(t->second.image);
      };
      Surface u;
      u.base = m.base;
      u.factors = {m.metal, m.rough, m.cutoff,
                   m.alpha == "MASK"    ? 1.f
                   : m.alpha == "BLEND" ? 2.f
                                        : 0.f};
      u.maps = {layer("baseColorTexture"), layer("metallicRoughnessTexture"),
                layer("normalTexture"), layer("occlusionTexture")};
      u.emission = {m.emissive.x, m.emissive.y, m.emissive.z,
                    layer("emissiveTexture")};
      g.materials.push_back(u);
    }
    g.materials.emplace_back();
    std::vector<std::vector<unsigned>> ids;
    std::vector<Vertex> raw;
    for (auto &mesh : model.meshes) {
      auto &parts = ids.emplace_back();
      for (auto &part : mesh) {
        auto start = unsigned(raw.size());
        for (auto index : part.indices) {
          auto attr = [&](std::string name, Q fallback) {
            return part.attributes.contains(name)
                       ? part.attributes.at(name).at(index)
                       : fallback;
          };
          auto p = attr("POSITION", {}), n = attr("NORMAL", {}),
               uv = attr("TEXCOORD_0", {}),
               tint = attr("COLOR_0", {1, 1, 1, 1});
          raw.push_back({{p.x, p.y, -p.z},
                         {n.x, n.y, -n.z},
                         {uv.x, uv.y},
                         tint,
                         0,
                         0,
                         attr("WEIGHTS_0", {}),
                         attr("JOINTS_0", {})});
        }
        parts.push_back(start);
      }
    }
    g.index(raw);
    for (auto v : bindings) {
      auto a = v.GetObject();
      int node = num(a, L"node"), mesh = model.mesh.at(node);

      int part = num(a, L"primitive", 0);
      Instance i{};
      i.node = node;
      int source = num(a, L"material", model.meshes.at(mesh).at(part).material);
      require(source >= -1 && source < int(model.materials.size()),
              "Native material id");
      i.material = 19 + (source < 0 ? int(model.materials.size()) : source);
      i.mesh = g.mesh(ids.at(mesh).at(part),
                      unsigned(model.meshes.at(mesh).at(part).indices.size()));
      i.transform = transform(a);
      i.visible = a.GetNamedBoolean(L"visible", true);
      if (model.skin.at(node) >= 0) {
        i.palette = int(lib.rig.rest.size());
        for (auto &pair : skins)
          i.palette += int(pair.second.joints.size());
        auto skin = model.skins.at(model.skin.at(node));
        auto mirror = XMMatrixScaling(1, 1, -1);
        for (auto &m : skin.inverseBind)
          m = mat(mirror * XMLoadFloat4x4(&m) * mirror);
        skins.emplace_back(node, std::move(skin));
      }
      g.instances.push_back(i);
    }
  } else {
    std::vector<std::string> names;
    for (auto v : arr(o, L"clips"))
      names.push_back(winrt::to_string(v.GetString()));
    g.legacy(file, names);
    if(o.HasKey(L"district")){
      if(o.HasKey(L"foliage")){
        Asset source(surfaces,4);
        auto bytes=source.payload();
        g.textures.assign(bytes.begin(),bytes.end());
        LayerPool pool(g.textures,layers);
        for(auto entry:arr(o,L"foliage")){
          auto spec=entry.GetObject();
          int slot=num(spec,L"slot");
          require(slot>=0&&slot<11&&frame.semantic[slot].x==4,"Invalid grass wall material");
          auto pixels=decode(read(path.parent_path()/fs::u8path(str(spec,L"file"))),size,mips);
          frame.recipes[slot][0].x=float(pool.merge(pixels,1).at(0));
        }
        layers=pool.size();
      }
      std::ifstream input(rel(L"district"));
      unsigned mat,count;
      require(bool(input),"Missing district");
      while(input>>mat>>count){
        require(mat<11&&count>0&&count%3==0&&count<3000000,"Invalid district batch");
        std::vector<Vertex> vv(count);
        for(auto& v:vv){
          require(bool(input>>v.p.x>>v.p.y>>v.p.z>>v.n.x>>v.n.y>>v.n.z>>v.uv.x>>v.uv.y>>v.tint.x>>v.tint.y),"Short district");
          v.tint.z=v.tint.w=1;
        }
        Instance item{};item.material=mat;
        auto first=unsigned(g.indices.size());g.index(vv);
        item.mesh=g.mesh(first,count);item.visible=true;g.instances.push_back(item);
      }
    }
    std::map<std::string,unsigned> art;
  if(o.HasKey(L"art")){
   std::ifstream f(rel(L"art"));require(bool(f),"Missing visual art");
   std::string name;unsigned count;
   while(f>>name>>count){
    require(count>0&&count%3==0&&count<3000000,"Invalid visual mesh");
    std::vector<Vertex> vv(count);
    for(auto& x:vv){
     require(bool(f>>x.p.x>>x.p.y>>x.p.z>>x.n.x>>x.n.y>>x.n.z),"Incomplete art");
     x.uv={x.p.x*.67f,x.p.z*.67f+x.p.y*.22f};x.tint={1,1,1,1};}
    auto first=unsigned(g.indices.size());g.index(vv);art[name]=g.mesh(first,count);
   }
  }
  
    for (auto v : bindings) {
      auto a = v.GetObject();
      Instance i{};
      i.mesh = g.mesh(num(a, L"first"), num(a, L"count"));
        if(auto found=art.find(str(a,L"name"));found!=art.end()){
         i.lod=i.mesh;i.mesh=found->second;i.switchAt=66;
        }
      i.transform = transform(a);
      i.material = num(a, L"material");
      i.visible = a.GetNamedBoolean(L"visible", true);
      i.distance = real(a, L"maxDistance", FLT_MAX);
      if (a.HasKey(L"lod")) {
        auto lod = obj(a, L"lod");
        i.lod = g.mesh(num(lod, L"first"), num(lod, L"count"));
        i.switchAt = real(lod, L"distance");
      }
      g.instances.push_back(i);
    }
  }
  require(!g.instances.empty(), "Scene has no instances");
  for (auto &i : g.instances)
    require(i.material >= 0 && size_t(i.material) < 19 + g.materials.size(),
            "Invalid surface recipe");
  for (auto pair : obj(o, L"states")) {
    auto a = pair.Value().GetObject();
    State s;
    s.loop = a.GetNamedBoolean(L"loop", true);
    s.speed = real(a, L"speed", 1);
    s.fade = real(a, L"fade", .14f);
    for (auto v : arr(a, L"clips"))
      s.clips.push_back(winrt::to_string(v.GetString()));
    float duration = lib.duration(s);
    for (auto v : arr(a, L"events")) {
      auto e = v.GetObject();
      float t = real(e, L"time");
      require(t > 0 && t <= duration, "Event time");
      s.events.emplace_back(t, str(e, L"name"));
    }
    lib.states.emplace(winrt::to_string(pair.Key()), s);
  }
  if (!lib.states.empty())
    for (auto k : {"idle", "walk", "run"})
      require(lib.states.contains(k), "Missing locomotion state");
  if(o.HasKey(L"profile")){
 auto profile=parse(read(rel(L"profile")));
 frame.fogZone=xyzw(arr(profile,L"fogZone"));frame.aa=xyzw(arr(profile,L"aa"));frame.renderOpts=xyzw(arr(profile,L"render"));frame.quality=xyzw(arr(profile,L"quality"));frame.extra=xyzw(arr(profile,L"extra"));
 }
 dry=frame;if(o.HasKey(L"weather")){require(frame.post.x>0,"Weather requires HDR");weather.load(rel(L"weather"),center,span);}
  if(o.GetNamedBoolean(L"groupStatic",false))groupScenery(geometry);
  if(allowActors)addActors(path,o);
  if(o.HasKey(L"fire")){require(frame.post.x>0,"Fire requires HDR");fire.load(path.parent_path(),obj(o,L"fire"),geometry,lights.size());}
  update(0, 0, 0, false, 16.f / 9);
}
} // namespace g
