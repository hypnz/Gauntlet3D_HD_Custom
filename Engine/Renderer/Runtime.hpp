#pragma once
#include "../Audio/Events.hpp"
#include "../Input/Input.hpp"
#include "D3D12/Device.hpp"
namespace g {
class Runtime {
  Scene scene;
  native71::Device renderer;
  float aspect = 1;

public:
  void attach(HWND window, int width, int height, const fs::path &definition,
              const fs::path &shader);
  Profile frame(Input input, double dt, bool deterministic = false,
                AudioEvents *sink = nullptr, const char *capture = nullptr);
};
} // namespace g
