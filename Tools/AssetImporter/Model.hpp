#pragma once
#include "../../Engine/Animation/Animation.hpp"
#include "../../Engine/Resources/Asset.hpp"
namespace g {
struct Primitive {
  std::vector<uint32_t> indices;
  std::map<std::string, std::vector<Q>> attributes;
  int material = -1;
};
struct Material {
  Q base{1, 1, 1, 1};
  V emissive{};
  float metal = 1, rough = 1, cutoff = .5f;
  std::string alpha;
  bool twoSided = false;
  struct Map {
    int image, uv;
  };
  std::map<std::string, Map> textures;
};
struct Skin {
  std::vector<int> joints;
  std::vector<M> inverseBind;
  std::vector<M> palette(const std::vector<M> &world, int meshNode) const {
    auto inv = XMMatrixInverse(nullptr, XMLoadFloat4x4(&world.at(meshNode)));
    std::vector<M> result;
    for (size_t i = 0; i < joints.size(); i++)
      result.push_back(mat(XMLoadFloat4x4(&inverseBind.at(i)) *
                           XMLoadFloat4x4(&world.at(joints[i])) * inv));
    return result;
  }
};
struct Model {
  Library library;
  std::vector<std::vector<Primitive>> meshes;
  std::vector<Material> materials;
  std::vector<Bytes> images;
  std::vector<std::string> names;
  std::vector<int> mesh, skin, roots;
  std::vector<Skin> skins;
};
Model importModel(const fs::path &);
} // namespace g
