#pragma once
#include "Check.hpp"
#include <DirectXMath.h>
#include <algorithm>
#include <array>
#include <cmath>
#include <map>
#include <span>
#include <vector>
namespace g {
using namespace DirectX;
using DirectX::operator*;
using DirectX::operator+;
using DirectX::operator-;
using V = XMFLOAT3;
using Q = XMFLOAT4;
using M = XMFLOAT4X4;
inline V vec(FXMVECTOR a) {
  V v;
  XMStoreFloat3(&v, a);
  return v;
}
inline Q quat(FXMVECTOR a) {
  Q v;
  XMStoreFloat4(&v, a);
  return v;
}
inline M mat(FXMMATRIX a) {
  M v;
  XMStoreFloat4x4(&v, a);
  return v;
}
inline V operator+(V a, V b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline V operator-(V a, V b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline V operator*(V a, float b) { return {a.x * b, a.y * b, a.z * b}; }
inline float dot(V a, V b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline V cross(V a, V b) {
  return vec(XMVector3Cross(XMLoadFloat3(&a), XMLoadFloat3(&b)));
}
inline float len(V a) { return sqrtf(dot(a, a)); }
inline V unit(V a) { return a * (1 / std::max(1e-12f, len(a))); }
inline bool finite(V a) { return std::isfinite(dot(a, a)); }
inline Q rotation(Q x) {
  auto v = XMLoadFloat4(&x);
  require(XMVectorGetX(XMVector4LengthSq(v)) > 1.e-10f, "Zero quaternion");
  return quat(XMQuaternionNormalize(v));
}
struct TRS {
  V t{};
  Q q{0, 0, 0, 1};
  V s{1, 1, 1};
  M matrix() const {
    return mat(XMMatrixScalingFromVector(XMLoadFloat3(&s)) *
               XMMatrixRotationQuaternion(XMLoadFloat4(&q)) *
               XMMatrixTranslationFromVector(XMLoadFloat3(&t)));
  }
  static TRS decompose(M m) {
    XMVECTOR a, b, c;
    require(XMMatrixDecompose(&a, &b, &c, XMLoadFloat4x4(&m)),
            "Invalid affine transform");
    return {vec(c), quat(b), vec(a)};
  }
};
inline TRS mix(const TRS &a, const TRS &b, float k) {
  return {a.t + (b.t - a.t) * k,
          quat(XMQuaternionSlerp(XMLoadFloat4(&a.q), XMLoadFloat4(&b.q), k)),
          a.s + (b.s - a.s) * k};
}
using Pose = std::vector<TRS>;
struct Rig {
  std::vector<int> parent, order;
  Pose rest;
  void validate() {
    require(parent.size() == rest.size(), "Rig size");
    order.clear();
    std::vector<int> flags(parent.size());
    for (int i = 0; i < int(parent.size()); i++) {
      int k = i;
      std::vector<int> chain;
      while (k != -1) {
        require(k >= 0 && size_t(k) < parent.size() && flags[k] != 1,
                "Cyclic or missing parent");
        if (flags[k] == 2)
          break;
        chain.push_back(k);
        flags[k] = 1;
        k = parent[k];
      }
      for (auto j = chain.rbegin(); j != chain.rend(); ++j) {
        flags[*j] = 2;
        order.push_back(*j);
      }
    }
    for (auto &a : rest) {
      require(finite(a.t) && finite(a.s), "Invalid transform");
      a.q = rotation(a.q);
    }
  }
  std::vector<M> world(const Pose &p) const {
    require(p.size() == order.size(), "Rig not validated");
    std::vector<M> w(p.size());
    for (int i : order) {
      auto a = p[i].matrix();
      w[i] = parent[i] < 0
                 ? a
                 : mat(XMLoadFloat4x4(&a) * XMLoadFloat4x4(&w.at(parent[i])));
    }
    return w;
  }
};
} // namespace g
