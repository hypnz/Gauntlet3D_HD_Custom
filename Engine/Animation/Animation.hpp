#pragma once
#include "../Core/Types.hpp"
namespace g {
struct Track {
  int node;
  std::string path, interp;
  std::vector<float> times;
  std::vector<Q> values;
  void apply(Pose &p, float t) const {
    auto last = times.size() - 1;
    auto i = size_t(
        std::max<ptrdiff_t>(0, std::upper_bound(times.begin(), times.end(), t) -
                                   times.begin() - 1));
    auto j = std::min(last, i + 1);
    float dt = times[j] - times[i],
          u = dt > 0 && interp != "STEP"
                  ? std::clamp((t - times[i]) / dt, 0.f, 1.f)
                  : 0;
    bool rot = path == "rotation";
    XMVECTOR a;
    if (interp == "CUBICSPLINE") {
      float b = u * u, c = b * u;
      a = XMLoadFloat4(&values[3 * i + 1]) * (2 * c - 3 * b + 1) +
          XMLoadFloat4(&values[3 * i + 2]) * (dt * (c - 2 * b + u)) +
          XMLoadFloat4(&values[3 * j + 1]) * (3 * b - 2 * c) +
          XMLoadFloat4(&values[3 * j]) * (dt * (c - b));
    } else {
      auto x = XMLoadFloat4(&values[i]), y = XMLoadFloat4(&values[j]);
      a = rot ? XMQuaternionSlerp(x, y, u) : XMVectorLerp(x, y, u);
    }
    auto &r = p.at(node);
    if (rot)
      r.q = rotation(quat(a));
    else if (path == "scale")
      r.s = vec(a);
    else
      r.t = vec(a);
  }
};
struct Clip {
  std::string name;
  float duration = 0;
  std::vector<Track> tracks;
  std::vector<Pose> frames;
  void sample(const Pose &rest, float time, Pose &out) const {
    out = rest;
    float t = std::clamp(time, 0.f, duration);
    if (!frames.empty()) {
      float f =
          std::min(float(frames.size() - 1), t / duration * frames.size());
      size_t i = size_t(f);
      for (size_t n = 0; n < out.size(); n++)
        out[n] = mix(frames[i][n],
                     frames[std::min(i + 1, frames.size() - 1)][n], f - i);
    }
    for (auto &c : tracks)
      c.apply(out, t);
  }
};
struct State {
  std::vector<std::string> clips;
  bool loop = true;
  float speed = 1, fade = .14f;
  std::vector<std::pair<float, std::string>> events;
};
struct Library {
  Rig rig;
  std::map<std::string, Clip> clips;
  std::map<std::string, State> states;
  float duration(const State &s) const {
    float d = 0;
    for (auto &n : s.clips)
      d += clips.at(n).duration;
    require(d > 0, "Empty state");
    return d;
  }
};
struct Animator {
  std::string state;
  Pose pose, from;
  float time = 0, age = 0;
  bool finished = false;
  std::vector<std::string> fired;
  void tick(const Library &lib, const std::string &next, float dt) {
    const auto &s = lib.states.at(next);
    require(dt >= 0 && s.speed >= 0 && std::isfinite(dt * s.speed), "Clock");
    if (state != next) {
      from = pose;
      time = age = 0;
      state = next;
      finished = false;
    }
    auto d = lib.duration(s);
    age += dt;
    fired.clear();
    float end = time + dt * s.speed;
    if (!s.loop) {
      end = std::min(end, d);
      finished = end >= d;
    }
    require(end / d < 10000, "Excessive animation loops");
    for (float base = 0; base <= end; base += d)
      for (auto &[key, name] : s.events)
        if (base + key > time && base + key <= end && (s.loop || base == 0))
          fired.push_back(name);
    time = s.loop ? fmodf(end, d) : end;
    float x = time;
    for (auto &k : s.clips) {
      const auto &clip = lib.clips.at(k);
      if (x < clip.duration || &k == &s.clips.back()) {
        clip.sample(lib.rig.rest, x, pose);
        break;
      }
      x -= clip.duration;
    }
    if (age < s.fade && from.size() == pose.size())
      for (size_t i = 0; i < pose.size(); i++)
        pose[i] = mix(from[i], pose[i], age / s.fade);
  }
};
} // namespace g
