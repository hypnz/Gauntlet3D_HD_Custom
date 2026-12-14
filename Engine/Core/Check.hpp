#pragma once
#include <stdexcept>
#include <string>
namespace g {
inline void require(bool test, const std::string &msg) {
  if (!test)
    throw std::runtime_error(msg);
}
} // namespace g
