#define NOMINMAX
#include <cmath>
#include "../Input/Input.hpp"
#include <windows.h>
#include <Xinput.h>
#pragma comment(lib, "xinput9_1_0.lib")
namespace g {
Input poll() {
  auto key = [](int k) { return (GetAsyncKeyState(k) & 0x8000) != 0; };
  float yaw = key('E') - key('Q'), zoom = 0, dx = key('D') - key('A'),
        dz = key('W') - key('S');
  bool fast = key(VK_SHIFT);
  XINPUT_STATE pad{};
  static ULONGLONG retry = 0;
  if (GetTickCount64() >= retry) {
    if (XInputGetState(0, &pad) == ERROR_SUCCESS) {
      auto &g = pad.Gamepad;
      float a = g.sThumbLX / 32768.f, b = g.sThumbLY / 32768.f;
      if (hypotf(a, b) > .22f) {
        dx = a;
        dz = b;
        fast = hypotf(a, b) > .8f;
      }
      if (abs(g.sThumbRX) > 8200)
        yaw += g.sThumbRX / 22000.f;
      zoom = (g.bLeftTrigger - g.bRightTrigger) * .05f;
    } else
      retry = GetTickCount64() + 1500;
  }
  return {dx, dz, yaw, zoom, fast};
}
} // namespace g
