#pragma once
#include <string_view>
namespace g {
struct AudioEvents {
  virtual void cue(std::string_view event) = 0;
  virtual ~AudioEvents() = default;
};
} // namespace g
