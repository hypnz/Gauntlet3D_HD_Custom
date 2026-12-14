#pragma once
#include "../Animation/Animation.hpp"
#include "../Resources/Asset.hpp"
#include <DirectXCollision.h>
#include <unordered_map>
namespace g {
struct Vertex {
  V p, n;
  XMFLOAT2 uv;
  Q tint;
  float material, bone;
  Q weights{}, jointIds{};
};
static_assert(offsetof(Vertex, weights) == 56 && sizeof(Vertex) == 88);
struct VertexHash {
  size_t operator()(const Vertex &v) const noexcept {
    return std::hash<std::string_view>{}({(const char *)&v, sizeof v});
  }
};
struct Same {
  bool operator()(const Vertex &a, const Vertex &b) const noexcept {
    return memcmp(&a, &b, sizeof a) == 0;
  }
};
struct Mesh {
  unsigned first, count;
  BoundingBox bounds;
  bool moving;
};
struct Instance {
  unsigned mesh;
  int material;
  TRS transform;
  bool visible = true;
  float distance = FLT_MAX;
  int lod = -1;
  float switchAt = FLT_MAX;
  int node = -1;
  int palette = -1;
};
struct Surface {
  Q base{1, 1, 1, 1}, factors{1, 1, .5f, 0}, maps{-1, -1, -1, -1},
      emission{0, 0, 0, -1};
};
struct Geometry {
  std::vector<Surface> materials;
  Bytes textures;
  Library library;
  std::vector<Vertex> vertices;
  std::vector<uint32_t> indices;
  std::vector<Mesh> meshes;
  std::vector<Instance> instances;
  std::map<std::pair<unsigned, unsigned>, unsigned> ranges;
  void index(std::span<const Vertex> src) {
    std::unordered_map<Vertex, uint32_t, VertexHash, Same> cache;
    cache.reserve(src.size() / 3);
    for (auto &v : src) {
      require(finite(v.p) && finite(v.n) && std::isfinite(v.uv.x) &&
                  std::isfinite(v.uv.y) &&
                  std::isfinite(v.tint.x + v.tint.y + v.tint.z + v.tint.w) &&
                  v.bone >= 0 && v.bone <= library.rig.rest.size() &&
                  floorf(v.bone) == v.bone,
              "Invalid vertex");
      auto [it, added] = cache.emplace(v, unsigned(vertices.size()));
      if (added)
        vertices.push_back(v);
      indices.push_back(it->second);
    }
  }
  unsigned mesh(unsigned first, unsigned count) {
    require(count > 0 && count % 3 == 0 && first % 3 == 0 &&
                first <= indices.size() && count <= indices.size() - first,
            "Invalid index range");
    auto [it, added] =
        ranges.emplace(std::pair{first, count}, unsigned(meshes.size()));
    if (added) {
      V low{FLT_MAX, FLT_MAX, FLT_MAX}, high = low * (-1);
      bool moving = false;
      for (unsigned i = first; i < first + count; i++) {
        auto &v = vertices[indices[i]];
        moving |= v.bone > 0;
        low = vec(XMVectorMin(XMLoadFloat3(&low), XMLoadFloat3(&v.p)));
        high = vec(XMVectorMax(XMLoadFloat3(&high), XMLoadFloat3(&v.p)));
      }
      meshes.push_back({first, count,
                        BoundingBox((low + high) * .5f, (high - low) * .5f),
                        moving});
    }
    return it->second;
  }
  void legacy(const fs::path &path, const std::vector<std::string> &names) {
    Asset asset(path, 3);
    Reader r{asset.payload()};
    auto bones = r.get<uint32_t>(), count = r.get<uint32_t>();
    require(bones && count && count % 3 == 0 && count <= r.b.size() / 56 &&
                bones <= r.b.size() / (32 * 48),
            "Legacy bounds");
    library.rig.rest.resize(bones);
    library.rig.parent.resize(bones, -1);
    library.rig.validate();
    std::vector<Vertex> v(count);
    for (auto &vertex : v)
      r.take(&vertex, 56);
    index(v);
    for (auto &key : names) {
      Clip c;
      c.name = key;
      c.duration = r.get<float>();
      require(std::isfinite(c.duration) && c.duration > 0,
              "Invalid clip duration");
      for (int i = 0; i < 32; i++) {
        auto &pose = c.frames.emplace_back();
        for (unsigned k = 0; k < bones; k++) {
          auto x = XMMatrixIdentity();
          for (int j = 0; j < 3; j++) {
            auto row = r.get<Q>();
            x.r[j] = XMLoadFloat4(&row);
          }
          auto a = TRS::decompose(mat(XMMatrixTranspose(x)));
          require(finite(a.t) && finite(a.s), "Invalid key");
          pose.push_back(a);
        }
      }
      require(library.clips.emplace(key, std::move(c)).second,
              "Duplicate legacy clip");
    }
    require(r.b.empty(), "Legacy clip list mismatch");
  }
};
struct GPUInstance {
  M matrix;
  Q parameters;
  Surface surface; M previous{};
};
struct Batch {
  unsigned first, count, start, instances;
  bool blend = false;
};
struct Queue {
  // Stable instance slots retain object motion independently of batch sorting.
  struct Prior {M model{};unsigned mesh=~0u;int node=-1;bool visible=false;};
  std::vector<Prior> poses;
  std::vector<GPUInstance> transforms;
  std::vector<Batch> draws;
  void collect(const Geometry &geo, const M &vp, V eye,
               const std::vector<M> &world,bool cull=true,const std::vector<M>* old=nullptr,bool track=false) {
    transforms.clear();
    draws.clear();
    // Group by material then geometry. A repeated range is a single instanced
    // draw.
    std::map<std::pair<int, unsigned>, std::vector<GPUInstance>> buckets;
    std::multimap<float, std::pair<unsigned, GPUInstance>> blended;
    Prior dummy;
    if(track&&poses.size()!=geo.instances.size())poses.assign(geo.instances.size(),Prior{});
    size_t slot=0;
    for (auto &obj : geo.instances) {
      auto &saved=track?poses[slot++]:dummy;
      auto previous=saved;
      saved.visible=false;
      if (!obj.visible)
        continue;
      auto m = obj.transform.matrix();
      if (obj.node >= 0)
        m = mat(XMLoadFloat4x4(&world.at(obj.node)) * XMLoadFloat4x4(&m));
      auto box = geo.meshes.at(obj.mesh).bounds;
      box.Transform(box, XMLoadFloat4x4(&m));
      float distance = len(box.Center - eye);
      auto id = (obj.lod >= 0 && distance > obj.switchAt) ? unsigned(obj.lod)
                                                          : obj.mesh;
      auto &part = geo.meshes.at(id);
      if (cull&&!part.moving && obj.palette < 0) {
        if (distance > obj.distance)
          continue;
        BoundingBox bounds;
        part.bounds.Transform(bounds, XMLoadFloat4x4(&m));
        V corners[8];
        bounds.GetCorners(corners);
        unsigned mask = 63;
        for (auto &v : corners) {
          auto q = quat(XMVector4Transform(XMVectorSet(v.x, v.y, v.z, 1),
                                           XMLoadFloat4x4(&vp)));
          mask &= (q.x < -q.w) | ((q.x > q.w) << 1) | ((q.y < -q.w) << 2) |
                  ((q.y > q.w) << 3) | ((q.z < 0) << 4) | ((q.z > q.w) << 5);
        }
        if (mask)
          continue;
      }
      GPUInstance instance{m, {float(obj.material), float(obj.palette),float(part.moving||obj.node>=0),0}};
      instance.previous=m;
      if(old&&previous.visible&&previous.node==obj.node&&previous.mesh==id)instance.previous=previous.model;
      if(track)saved={m,id,obj.node,true};
      if(old&&!previous.visible&&obj.node>=0&&size_t(obj.node)<old->size()){
        auto local=obj.transform.matrix();instance.previous=mat(XMLoadFloat4x4(&old->at(obj.node))*XMLoadFloat4x4(&local));}
      if (obj.material >= 19) {
        instance.surface = geo.materials.at(obj.material - 19);
        if (instance.surface.factors.w == 2) {
          blended.emplace(-distance, std::pair{id, instance});
          continue;
        }
      }
      buckets[{obj.material, id}].push_back(instance);
    }
    for (auto &[key, items] : buckets) {
      auto &mesh = geo.meshes[key.second];
      draws.push_back({mesh.first, mesh.count, unsigned(transforms.size()),
                       unsigned(items.size())});
      transforms.insert(transforms.end(), items.begin(), items.end());
    }
    for (auto &[dist, item] : blended) {
      auto &mesh = geo.meshes[item.first];
      draws.push_back(
          {mesh.first, mesh.count, unsigned(transforms.size()), 1, true});
      transforms.push_back(item.second);
    }
  }
};
} // namespace g
