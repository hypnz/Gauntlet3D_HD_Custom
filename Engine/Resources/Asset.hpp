#pragma once
#include "../Core/Types.hpp"
#include <filesystem>
#include <fstream>
namespace g {
namespace fs = std::filesystem;
using Bytes = std::vector<uint8_t>;
inline Bytes read(const fs::path &path) {
  std::ifstream f(path, std::ios::binary | std::ios::ate);
  auto n = f.tellg();
  require(f && n >= 0 && n <= 2147483648LL,
          "Missing or oversized " + path.string());
  Bytes b(static_cast<size_t>(n));
  f.seekg(0);
  require(bool(f.read((char *)b.data(), n)), "Short read");
  return b;
}
struct Reader {
  std::span<const uint8_t> b;
  void take(void *dst, size_t n) {
    require(n <= b.size(), "Truncated payload");
    if (n)
      memcpy(dst, b.data(), n);
    b = b.subspan(n);
  }
  template <class T> T get() {
    T t;
    take(&t, sizeof t);
    return t;
  }
};
inline uint32_t crc(std::span<const uint8_t> b) {
  static const auto table = []() {
    std::array<uint32_t, 256> a{};
    for (unsigned i = 0; i < 256; i++) {
      unsigned x = i;
      for (int j = 0; j < 8; j++)
        x = (x >> 1) ^ ((x & 1) ? 0xedb88320u : 0);
      a[i] = x;
    }
    return a;
  }();
  unsigned x = ~0u;
  for (auto v : b)
    x = (x >> 8) ^ table[(x ^ v) & 255];
  return ~x;
}
struct Asset {
  Bytes data;
  size_t offset = 0;
  uint32_t kind = 0;
  std::array<uint8_t, 16> id{};
  std::span<const uint8_t> payload() const {
    return std::span<const uint8_t>(data).subspan(offset);
  }
  explicit Asset(const fs::path &p, uint32_t expected = 0) : data(read(p)) {
    if (p.extension() != ".g71")
      return;
    Reader r{data};
    require(r.get<uint32_t>() == 0x41313747 && r.get<uint32_t>() == 1,
            "Asset magic or version");
    kind = r.get<uint32_t>();
    offset = r.get<uint32_t>();
    auto n = r.get<uint64_t>();
    r.take(id.data(), 16);
    auto sum = r.get<uint32_t>();
    auto header = r.get<uint32_t>();
    require(offset == 48 && n == data.size() - offset && n > 0 && kind > 0 &&
                kind <= 5 && (!expected || expected == kind) &&
                id != decltype(id){},
            "Asset bounds, id or type");
    require(header == crc(std::span<const uint8_t>(data).first(44)) &&
                sum == crc(payload()),
            "Asset CRC mismatch");
  }
};
} // namespace g
