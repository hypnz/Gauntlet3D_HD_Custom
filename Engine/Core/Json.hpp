#pragma once
#include "Types.hpp"
#include <winrt/Windows.Data.Json.h>
#include <winrt/Windows.Foundation.Collections.h>
namespace g {
namespace j = winrt::Windows::Data::Json;
using Obj = j::JsonObject;
using Arr = j::JsonArray;
inline Obj parse(std::span<const uint8_t> b) {
  return Obj::Parse(
      winrt::to_hstring(std::string_view((const char *)b.data(), b.size())));
}
inline int integer(double n) {
  require(n >= INT_MIN && n <= INT_MAX && floor(n) == n, "Invalid integer");
  return int(n);
}
inline int num(Obj o, const wchar_t *k, int fallback = -1) {
  return integer(o.GetNamedNumber(k, fallback));
}
inline float real(Obj o, const wchar_t *k, float fallback = 0) {
  float x = float(o.GetNamedNumber(k, fallback));
  require(std::isfinite(x), "Invalid number");
  return x;
}
inline std::string str(Obj o, const wchar_t *k, const wchar_t *fallback = L"") {
  return winrt::to_string(o.GetNamedString(k, fallback));
}
inline Arr arr(Obj o, const wchar_t *k) {
  return o.HasKey(k) ? o.GetNamedArray(k) : Arr{};
}
inline Obj obj(Obj o, const wchar_t *k) {
  return o.HasKey(k) ? o.GetNamedObject(k) : Obj{};
}
inline float component(Arr a, unsigned i) {
  float x = float(a.GetNumberAt(i));
  require(std::isfinite(x), "Non-finite component");
  return x;
}
inline V xyz(Arr a) {
  require(a.Size() == 3, "Expected vec3");
  return {component(a, 0), component(a, 1), component(a, 2)};
}
inline Q xyzw(Arr a) {
  require(a.Size() == 4, "Expected vec4");
  return {component(a, 0), component(a, 1), component(a, 2), component(a, 3)};
}
inline TRS transform(Obj o) {
  TRS v;
  if (o.HasKey(L"matrix")) {
    auto a = arr(o, L"matrix");
    require(a.Size() == 16, "matrix size");
    M m;
    for (int i = 0; i < 16; i++)
      m.m[i / 4][i % 4] = component(a, i);
    return TRS::decompose(m);
  }
  if (o.HasKey(L"translation"))
    v.t = xyz(arr(o, L"translation"));
  if (o.HasKey(L"rotation"))
    v.q = rotation(xyzw(arr(o, L"rotation")));
  if (o.HasKey(L"scale"))
    v.s = xyz(arr(o, L"scale"));
  return v;
}
} // namespace g
