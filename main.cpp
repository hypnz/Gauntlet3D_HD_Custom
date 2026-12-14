// Library adapter. Window creation and application entry points are
// deliberately outside this target.
#include "Engine/Renderer/Runtime.hpp"
namespace g {
void Runtime::attach(HWND window, int width, int height,
                     const fs::path &definition, const fs::path &shader) {
  scene.load(definition);
  renderer.init(window, width, height, scene, shader);
  aspect = float(width) / height;
}
Profile Runtime::frame(Input input, double dt, bool deterministic,
                       AudioEvents *sink, const char *capture) {
  if (deterministic)
    dt = 1. / 60;
  scene.camera.zoom += float(dt) * input.zoom;
  scene.camera.yaw += float(dt) * input.orbit;
  scene.update(dt, input.x, input.z, input.fast, aspect);
  if (sink)
    for (auto &event : scene.events)
      sink->cue(event);
  renderer.draw(deterministic, capture);
  return renderer.lastCompleted;
}
} // namespace g
