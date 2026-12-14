#pragma once
#include <cstdint>
namespace g {
struct Profile {
  uint64_t frame = 0;
  double cpuSubmitMs = 0, gpuMs = 0;
  double lightMs=0,reflectMs=0,weatherMs=0,temporalMs=0;double shadowMs=0,aoMs=0,postMs=0;unsigned triangles=0,culled=0;unsigned draws = 0, instances = 0;
};
} // namespace g
