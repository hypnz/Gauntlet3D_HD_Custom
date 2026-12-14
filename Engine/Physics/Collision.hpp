#pragma once
#include "../Resources/Asset.hpp"
namespace g {
struct Triangle {
  V a, b, c;
};
struct Capsule {
  float radius, height;
};
struct Hit {
  float t = 1;
  V n{};
};
inline float sat(float x) { return std::clamp(x, 0.f, 1.f); }
inline V closestDelta(V a, V b, Triangle face) {
  // Minimum separating vector from triangle to the capsule axis.
  V d = b - a, n = unit(cross(face.b - face.a, face.c - face.a));
  V best = a - face.a;
  auto test = [&](V v) {
    if (dot(v, v) < dot(best, best))
      best = v;
  };
  float da = dot(a - face.a, n), db = dot(b - face.a, n);
  V p = da * db < 0 ? a + d * (da / (da - db)) : fabsf(da) < fabsf(db) ? a : b;
  auto side = [&](V x, V y) { return dot(cross(y - x, p - x), n) >= -1e-6f; };
  if (len(n) > .9f && side(face.a, face.b) && side(face.b, face.c) &&
      side(face.c, face.a))
    test(n * dot(p - face.a, n));
  // The other possible minima are edge/axis pairs.
  auto edge = [&](V x, V y) {
    V e = y - x, w = a - x;
    float ee = dot(e, e), dd = dot(d, d), de = dot(d, e), dw = dot(d, w),
          ew = dot(e, w);
    if (ee < 1e-12f)
      return;
    float det = dd * ee - de * de,
          s = det > 1e-10f ? sat((de * ew - ee * dw) / det) : 0;
    float t = sat((ew + de * s) / ee);
    s = dd > 1e-12f ? sat((de * t - dw) / dd) : 0;
    test(w + d * s - e * t);
  };
  edge(face.a, face.b);
  edge(face.b, face.c);
  edge(face.c, face.a);
  return best;
}
struct World {
  std::vector<Triangle> triangles;
  std::map<std::pair<int, int>, std::vector<unsigned>> grid;
  static int cell(float v) { return int(floorf(v / 8)); }
  void load(const fs::path &path) {
    Asset file(path, 5);
    Reader r{file.payload()};
    static_assert(sizeof(Triangle) == 36);
    require(!r.b.empty() && r.b.size() % 36 == 0, "Bad collision data");
    triangles.clear();
    grid.clear();
    while (!r.b.empty()) {
      auto t = r.get<Triangle>();
      for (V v : {t.a, t.b, t.c})
        require(finite(v) && len(v) < 100000, "Invalid collision position");
      if (len(cross(t.b - t.a, t.c - t.a)) < 1e-8f)
        continue;
      int x0 = cell(std::min({t.a.x, t.b.x, t.c.x})),
          x1 = cell(std::max({t.a.x, t.b.x, t.c.x})),
          z0 = cell(std::min({t.a.z, t.b.z, t.c.z})),
          z1 = cell(std::max({t.a.z, t.b.z, t.c.z}));
      require((x1 - x0 + 1) * (z1 - z0 + 1) < 65536, "Huge triangle");
      for (int x = x0; x <= x1; x++)
        for (int z = z0; z <= z1; z++)
          grid[{x, z}].push_back(unsigned(triangles.size()));
      triangles.push_back(t);
    }
  }
  Hit sweep(V p, Capsule body, V motion, float floorY = -1) const {
    Hit hit;
    float radius = body.radius;
    V a = p + V{0, radius, 0}, b = p + V{0, body.height - radius, 0};
    for (int x = cell(std::min(p.x, p.x + motion.x) - radius);
         x <= cell(std::max(p.x, p.x + motion.x) + radius); x++)
      for (int z = cell(std::min(p.z, p.z + motion.z) - radius);
           z <= cell(std::max(p.z, p.z + motion.z) + radius); z++) {
        auto it = grid.find({x, z});
        if (it == grid.end())
          continue;
        for (auto id : it->second) {
          auto &tri = triangles[id];
          float t = 0;
          if (floorY > 0 &&
              fabsf(unit(cross(tri.b - tri.a, tri.c - tri.a)).y) < floorY)
            continue;
          for (int k = 0; k < 16 && t < hit.t; k++) {
            auto delta = closestDelta(a + motion * t, b + motion * t, tri);
            float distance = len(delta);
            V n = unit(delta);
            float closing = -dot(n, motion);
            if (closing <= 1e-7f)
              break;
            float gap = distance - radius;
            if (gap <= .0001f) {
              if (n.y < floorY)
                break;
              hit = {t, n};
              break;
            }
            t += gap / closing;
          }
        }
      }
    return hit;
  }
};
struct Motor {
  Capsule body{};
  V p{};
  float walk = 0, run = 0, gravity = 0, step = 0, minY = 0, vertical = 0;
  bool grounded = false;
  void move(const World &w, V input, bool fast, float dt) {
    V delta = unit({input.x, 0, input.z}) * ((fast ? run : walk) * dt);
    bool supported = grounded;
    for (int i = 0; i < 4 && len(delta) > .00001f; i++) {
      auto h = w.sweep(p, body, delta);
      p = p + delta * h.t;
      if (h.t == 1)
        break;
      delta = delta * (1 - h.t);
      if (supported && h.n.y < minY) {
        V up{0, step, 0};
        if (w.sweep(p, body, up).t == 1 &&
            w.sweep(p + up, body, delta).t == 1) {
          auto foot = p + up + delta;
          V down{0, -step - .02f, 0};
          auto landing = w.sweep(foot, body, down, minY);
          if (landing.n.y >= minY) {
            p = foot + down * landing.t;
            break;
          }
        }
      }
      auto n = h.n;
      if (n.y < minY)
        n = unit({n.x, 0, n.z});
      delta = delta - n * dot(n, delta);
    }
    vertical -= gravity * dt;
    float fall = -vertical * dt;
    float probe = supported
                      ? std::max(fall, .025f + dt * (fast ? run : walk) * 1.55f)
                      : fall;
    auto hit = w.sweep(p, body, {0, -probe, 0}, minY);
    if (hit.t == 1)
      hit = w.sweep(p, body, {0, -probe, 0});
    grounded = hit.n.y >= minY;
    if (grounded) {
      p.y -= probe * hit.t;
      vertical = 0;
    } else {
      p.y -= std::min(fall, probe * hit.t);
      if (probe * hit.t < fall) {
        auto slide = V{0, -(fall - probe * hit.t), 0};
        slide = slide - hit.n * dot(hit.n, slide);
        p = p + slide * w.sweep(p, body, slide).t;
      }
    }
  }
};
struct Clock {
  double remainder = 0;
  static constexpr double step = 1. / 120;
  template <class F> void advance(double seconds, F tick) {
    require(seconds >= 0 && std::isfinite(seconds), "Frame delta");
    remainder += seconds;
    while (remainder + 1e-10 >= step) {
      tick(float(step));
      remainder -= step;
    }
  }
};
} // namespace g
