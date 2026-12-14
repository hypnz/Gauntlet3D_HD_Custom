#pragma once
namespace g {
struct Input {
  float x = 0, z = 0, orbit = 0, zoom = 0;
  bool fast = false;
};
Input poll();
} // namespace g
