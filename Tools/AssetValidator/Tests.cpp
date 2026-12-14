#define NOMINMAX
#include "../../Engine/Core/Json.hpp"
#include "../../Engine/Resources/Image.hpp"
#include "../AssetImporter/Model.hpp"
#include "../../Engine/Resources/LayerPool.hpp"
#include <iostream>
#undef GetObject
using namespace g;
extern "C" __declspec(dllexport) int validate(const wchar_t *name) {
  try {
    Bytes seed{1,2,3,4};
    LayerPool pool(seed,1);
    auto ids=pool.merge(Bytes{1,2,3,4,1,2,3,5,1,2,3,5},3);
    require(ids==std::vector<int>{0,1,1}&&pool.size()==2,"Layer deduplication");
    auto m = importModel(name);
    for (auto &b : m.images)
      require(decode(b, 16, 2).size() == 1280, "Image decoding");
    auto &l = m.library;
    size_t triangles = 0;
    for (auto &mesh : m.meshes)
      for (auto &part : mesh)
        triangles += part.indices.size() / 3;
    std::cout << fs::path(name).stem().string().substr(0, 14) << " nodes "
              << m.names.size() << " tri " << triangles << " materials "
              << m.materials.size() << " images " << m.images.size()
              << " clips " << l.clips.size() << std::endl;
    for (auto &[key, c] : l.clips)
      for (int j = 0; j <= 8; j++) {
        Pose p;
        c.sample(l.rig.rest, c.duration * j / 8, p);
        auto w = l.rig.world(p);
        for (auto &x : w)
          for (auto &row : x.m)
            for (float k : row)
              require(std::isfinite(k), "Invalid world matrix");
        for (size_t n = 0; n < m.skin.size(); n++)
          if (m.skin[n] >= 0)
            m.skins[m.skin[n]].palette(w, n);
      }
    return int(l.clips.size());
  } catch (winrt::hresult_error &e) {
    std::cout << winrt::to_string(e.message()) << std::endl;
  } catch (std::exception &e) {
    std::cout << e.what() << std::endl;
  }
  return -1;
}
#include "../../Engine/Scene/Scene.hpp"
extern "C" __declspec(dllexport) int routes() {
  try {
    Scene scene;
    scene.load("Scenes/Courtyard.json");
    auto &geo = scene.geometry;
    Queue q;
    q.collect(geo, scene.frame.vp, vec(XMLoadFloat4(&scene.frame.eye)),
              scene.matrices);
    std::cout << "Vertices " << geo.vertices.size() << " indices "
              << geo.indices.size() << " meshes " << geo.meshes.size()
              << " visible " << q.transforms.size() << " collision "
              << scene.world.triangles.size() << std::endl;
    require(q.transforms.size() > 0 &&
                q.transforms.size() < geo.instances.size(),
            "Culling did not reduce submissions");
    require(geo.indices.size() == 904476 &&
                geo.vertices.size() < geo.indices.size(),
            "Indexing");
    // Match every indexed element to its original vertex including original
    // UVs.
    Asset snapshot("data/scene.bin", 3);
    Reader raw{snapshot.payload().subspan(8)};
    for (auto id : geo.indices) {
      require(!memcmp(&geo.vertices.at(id), raw.b.data(), 56),
              "Geometry mismatch");
      raw.b = raw.b.subspan(56);
    }
    auto collect = [&]() {
      q.collect(geo, scene.frame.vp, vec(XMLoadFloat4(&scene.frame.eye)),
                scene.matrices);
    };
    auto visible = q.transforms.size();
    auto mesh =
        std::find_if(geo.instances.begin(), geo.instances.end(), [&](auto &i) {
          return i.material == 0 && geo.meshes.at(i.mesh).count > 3000;
        });
    require(mesh != geo.instances.end(), "No floor");
    auto copy = *mesh;
    geo.instances.push_back(copy);
    collect();
    require(q.transforms.size() == visible + 1 &&
                std::any_of(q.draws.begin(), q.draws.end(),
                            [](auto &b) { return b.instances > 1; }),
            "Instanced submission");
    geo.instances.back().visible = false;
    collect();
    require(q.transforms.size() == visible, "Visibility rule");
    geo.instances.pop_back();
    auto blocked =
        scene.world.sweep({0, 0, -28}, scene.motor.body, {0, 0, -20});
    require(blocked.t > 0 && blocked.t < 1, "Portal sweep");
    auto cameraHit = scene.world.sweep({0, 0, -28}, {.22f, .44f}, {0, 0, -20});
    require(cameraHit.t > 0 && cameraHit.t < 1, "Camera sweep");
    std::cout << "Indexed vertex parity, CPU visibility, instancing, gate and "
                 "camera sweeps passed"
              << std::endl;
    auto initial = scene.motor;
    for (int route = 0; route < 4; route++) {
      V baseline{};
      for (int hz : {30, 60, 120, 205}) {
        scene.motor = initial;
        scene.clock = {};
        scene.animator = {};
        if (route == 3)
          scene.motor.p.y += 4;
        int steps = 0;
        for (int i = 0; i < 2 * hz; i++) {
          float dx = route == 1 ? 1.f : 0, dz = route == 0 || route == 1 ? 1.f
                                                : route == 2             ? -1.f
                                                                         : 0;
          scene.update(1. / hz, dx, dz, route == 2, 16.f / 9);
          if (scene.motor.grounded)
            steps++;
        }
        auto p = scene.motor.p;
        if (hz == 30)
          baseline = p;
        std::cout << route << "," << hz << "," << p.x << "," << p.y << ","
                  << p.z << "," << steps << "," << scene.motor.grounded
                  << std::endl;
        require(finite(p) && len(p - baseline) < .001f && p.y > -10,
                "Movement divergence");
      }
    }
    return 0;
  } catch (winrt::hresult_error &e) {
    std::cout << winrt::to_string(e.message()) << std::endl;
  } catch (std::exception &e) {
    std::cout << e.what() << std::endl;
  }
  return -1;
}
extern "C" __declspec(dllexport) int regression() {
  try {
    Scene scene;
    scene.load("Scenes/Courtyard.json");
    auto suite = parse(read("Tools/AssetValidator/movement.v1.json"));
    std::ofstream out("Verification/native.csv");
    out << "id,reverse,hz,x,y,z,remaining,peak,air,grounded,localGap,"
           "supportGap,targetHeight,ticks\n";
    auto initial = scene.motor;
    auto &w = scene.world;
    auto support = [&](V p, float r) {
      V d{0, -4, 0};
      auto h = w.sweep(p + V{0, 1.8f, 0}, {r, r * 2}, d, initial.minY);
      return h.t == 1 ? -999.f : p.y + 1.8f - 4 * h.t;
    };
    int rows = 0;
    for (auto rate : arr(suite, L"rates"))
      for (auto route : arr(suite, L"routes")) {
        auto o = route.GetObject();
        int hz = integer(rate.GetNumber());
        for (int reverse = 0; reverse <= int(o.GetNamedBoolean(L"both"));
             reverse++) {
          Motor m = initial;
          V a = xyz(arr(o, L"a")), b = xyz(arr(o, L"b"));
          if (reverse)
            std::swap(a, b);
          V delta = b - a;
          delta.y = 0;
          float distance = len(delta);
          V dir = unit(delta);
          m.p = a + (b - a) * std::min(.09f, .25f / distance);
          m.p.y = support(m.p, m.body.radius);
          for (int i = 0; i < 18; i++)
            m.move(w, {}, false, float(Clock::step));
          int air = 0, ticks = 0;
          float peak = 0, best = FLT_MAX;
          V pos{};
          bool grounded = false;
          Clock clock;
          for (int f = 0; f < int(hz * (.75f + distance / 10)) && best > .12f;
               f++) {
            clock.advance(1. / hz, [&](float dt) {
              auto last = m.p;
              m.move(w, dir, true, dt);
              ticks++;
              auto drift = m.p - last;
              peak = std::max(peak, hypotf(drift.x, drift.z) / dt);
              if (!m.grounded)
                air++;

              auto e = m.p - b;
              float rem = hypotf(e.x, e.z);
              if (rem < best) {
                best = rem;
                pos = m.p;
                grounded = m.grounded;
              }
            });
            if (dot(m.p - b, dir) > 0)
              break;
          }
          out << str(o, L"id") << "," << reverse << "," << hz << "," << pos.x
              << "," << pos.y << "," << pos.z << "," << best << "," << peak
              << "," << air << "," << grounded << ","
              << pos.y - support(pos, m.body.radius) << ","
              << pos.y - support(pos, .025f) << "," << support(b, .025f) << ","
              << ticks << "\n";
          rows++;
        }
      }
    return rows;
  } catch (...) {
    return -1;
  }
}
extern "C" __declspec(dllexport) int extras(const wchar_t *good,
                                            const wchar_t *bad) {
  try {
    Asset wrapped(good, 1);
    bool rejected = false;
    try {
      Asset broken(bad, 1);
    } catch (...) {
      rejected = true;
    }
    require(rejected, "Bad CRC accepted");
    Scene s;
    s.load("Verification/Imported.json");
    s.update(1. / 30, 0, 0, false, 16.f / 9);
    auto &geo = s.geometry;
    require(geo.materials.size() > 1 && geo.textures.size() > 0,
            "Missing native surfaces");
    auto &l = geo.library;
    auto &a = l.states.at("idle");
    a.loop = false;
    a.speed = 2;
    a.events = {{.1f, "marker"}};
    Animator anim;
    anim.tick(l, "idle", .06f);
    require(anim.fired.size() == 1, "Event");
    anim.tick(l, "idle", 1);
    require(anim.finished, "Non-looping clip");
    anim.tick(l, "run", .01f);
    require(!anim.finished && !anim.from.empty() &&
                anim.age < l.states.at("run").fade,
            "Crossfade");
    Rig rig;
    rig.rest.resize(65);
    rig.parent.resize(65, -1);
    rig.validate();
    rig.parent[0] = 1;
    rig.parent[1] = 0;
    rejected = false;
    try {
      rig.validate();
    } catch (...) {
      rejected = true;
    }
    require(rejected, "Cycle accepted");
    Skin skin;
    skin.inverseBind = {mat(XMMatrixIdentity())};
    skin.joints = {1};
    std::vector<M> transforms = {mat(XMMatrixTranslation(2, 0, 0)),
                                 mat(XMMatrixTranslation(3, 0, 0))};
    require(fabsf(skin.palette(transforms, 0)[0]._41 - 1) < .00001f,
            "Skin matrix order");
    auto m = importModel(good);
    require(m.library.clips.size() == 115, "Wrapped import");
    std::cout << "wrapper, CRC rejection, native glTF scene, events, speed, "
                 "one-shot, crossfade, 65 nodes and cycle rejection passed"
              << std::endl;
    return 0;
  } catch (winrt::hresult_error &e) {
    std::cout << winrt::to_string(e.message()) << std::endl;
  } catch (std::exception &e) {
    std::cout << e.what() << std::endl;
  }
  return -1;
}
