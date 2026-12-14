#pragma once
#include "../Physics/Collision.hpp"
namespace g {
struct Follow {
  float zoom, minZoom, maxZoom, pitch, lead, fov, focusHeight, nearZ, farZ,
      radius, yaw = 0;
  void update(const World &w, V player, float aspect, M &vp, Q &eye) {
    zoom = std::clamp(zoom, minZoom, maxZoom);
    V back{-sinf(yaw), 0, -cosf(yaw)}, up{0, 1, 0};
    float close = sat((20 - zoom) / 7);
    V focus = player + up * (focusHeight + close * 1.65f) -
              back * (lead * (1 - close));
    V arm = (back * (cosf(pitch) * (1 - close) + .85f * close) +
             up * (sinf(pitch) * (1 - close) + .525f * close)) *
            zoom;
    auto hit = w.sweep(focus - up * radius, {radius, 2 * radius}, arm);
    auto pos = focus + arm * std::max(.01f, hit.t - .002f);
    eye = {pos.x, pos.y, pos.z, 1};
    vp = mat(XMMatrixLookAtLH(XMLoadFloat3(&pos), XMLoadFloat3(&focus),
                              XMLoadFloat3(&up)) *
             XMMatrixPerspectiveFovLH(fov, aspect, nearZ, farZ));
  }
};
} // namespace g
