#define NOMINMAX
#include "Model.hpp"
#include "../../Engine/Core/Json.hpp"
#include <windows.h>
#include <wincrypt.h>
#undef GetObject
namespace g {
namespace {
using Span = std::span<const uint8_t>;
Bytes uri(const fs::path &dir, std::string u) {
  if (u.starts_with("data:")) {
    auto sep = u.find(";base64,");
    require(sep != u.npos, "Unsupported data URI");
    auto s = u.substr(sep + 8);
    DWORD count = 0;
    require(CryptStringToBinaryA(s.c_str(), DWORD(s.size()),
                                 CRYPT_STRING_BASE64, nullptr, &count, nullptr,
                                 nullptr),
            "Invalid base64");
    Bytes b(count);
    require(CryptStringToBinaryA(s.c_str(), DWORD(s.size()),
                                 CRYPT_STRING_BASE64, b.data(), &count, nullptr,
                                 nullptr),
            "Invalid base64");
    return b;
  }
  auto p = fs::weakly_canonical(dir / fs::u8path(u));
  auto rel = p.lexically_relative(fs::weakly_canonical(dir));
  require(!rel.empty() && !rel.is_absolute() && *rel.begin() != ".." &&
              u.find(':') == u.npos,
          "External path");
  return read(p);
}
struct View {
  Span bytes;
  int stride;
};
template <class T> T scalar(const uint8_t *b) {
  T v;
  memcpy(&v, b, sizeof v);
  return v;
}
struct Access {
  Span data;
  int count, stride, n, bytes, type;
  bool norm;
  double get(int i, int k = 0) const {
    require(i >= 0 && i < count && k >= 0 && k < n, "Accessor range");
    auto p = data.data() + size_t(i) * stride + k * bytes;
    double v = 0, div = 1;
    switch (type) {
    case 5120:
      v = scalar<int8_t>(p);
      div = 127;
      break;
    case 5121:
      v = *p;
      div = 255;
      break;
    case 5122:
      v = scalar<int16_t>(p);
      div = 32767;
      break;
    case 5123:
      v = scalar<uint16_t>(p);
      div = 65535;
      break;
    case 5125:
      v = scalar<uint32_t>(p);
      div = 4294967295.;
      break;
    case 5126:
      v = scalar<float>(p);
      break;
    default:
      throw std::runtime_error("Component type");
    }
    require(std::isfinite(v), "Nonfinite accessor");
    return norm ? std::max(-1., v / div) : v;
  }
  Q row(int i) const {
    require(n <= 4, "Expected vector");
    return {float(get(i)), n > 1 ? float(get(i, 1)) : 0,
            n > 2 ? float(get(i, 2)) : 0, n > 3 ? float(get(i, 3)) : 1};
  }
};
} // namespace
Model importModel(const fs::path &path) {
  Asset source(path);
  Span json = source.payload(), bin;
  if (source.kind)
    require(source.kind <= 2, "Wrong GLTF asset type");
  if (json.size() >= 4 && scalar<uint32_t>(json.data()) == 0x46546c67) {
    Reader r{json};
    r.get<unsigned>();
    require(r.get<unsigned>() == 2 && r.get<unsigned>() == json.size(),
            "GLB size/version");
    json = {};
    while (!r.b.empty()) {
      auto size = r.get<unsigned>(), tag = r.get<unsigned>();
      require(size <= r.b.size() && size % 4 == 0, "Chunk bounds");
      if (tag == 0x4e4f534a) {
        require(json.empty(), "Repeated JSON");
        json = r.b.first(size);
      } else if (tag == 0x004e4942) {
        require(bin.empty(), "Repeated BIN");
        bin = r.b.first(size);
      }
      r.b = r.b.subspan(size);
    }
  }
  auto root = parse(json);
  require(str(obj(root, L"asset"), L"version") == "2.0" &&
              !arr(root, L"extensionsRequired").Size(),
          "Expected glTF 2.0 core");
  Model m;
  auto &lib = m.library;
  auto &rig = lib.rig;
  auto dir = fs::absolute(path).parent_path();
  std::vector<Bytes> buffers;
  std::vector<View> views;
  std::vector<Access> ac;
  for (auto v : arr(root, L"buffers")) {
    auto o = v.GetObject();
    auto data = o.HasKey(L"uri") ? uri(dir, str(o, L"uri"))
                                 : Bytes(bin.begin(), bin.end());
    size_t n = num(o, L"byteLength");
    require(n > 0 && n <= data.size(), "Buffer bounds");
    data.resize(n);
    buffers.push_back(std::move(data));
  }
  for (auto v : arr(root, L"bufferViews")) {
    auto o = v.GetObject();
    Span b = buffers.at(num(o, L"buffer"));
    size_t off = num(o, L"byteOffset", 0), n = num(o, L"byteLength");
    require(off <= b.size() && n <= b.size() - off, "View range");
    views.push_back({b.subspan(off, n), num(o, L"byteStride", 0)});
  }
  for (auto v : arr(root, L"accessors")) {
    auto o = v.GetObject();
    require(!o.HasKey(L"sparse"), "Sparse accessors unsupported");
    auto view = views.at(num(o, L"bufferView"));
    size_t off = num(o, L"byteOffset", 0);
    static const std::map<std::string, int> widths = {
        {"SCALAR", 1}, {"VEC2", 2}, {"VEC3", 3}, {"VEC4", 4}, {"MAT4", 16}};
    int n = widths.at(str(o, L"type")), type = num(o, L"componentType"),
        count = num(o, L"count");
    int bytes = type >= 5125   ? 4
                : type >= 5122 ? 2
                               : 1,
        stride = view.stride ? view.stride : bytes * n;
    require(count > 0 && stride >= bytes * n && stride <= 252 &&
                off <= view.bytes.size() &&
                size_t(count - 1) * stride + n * bytes <=
                    view.bytes.size() - off,
            "Accessor size");
    ac.push_back({view.bytes.subspan(off), count, stride, n, bytes, type,
                  o.GetNamedBoolean(L"normalized", false)});
  }
  for (auto v : arr(root, L"images")) {
    auto o = v.GetObject();
    if (o.HasKey(L"uri"))
      m.images.push_back(uri(dir, str(o, L"uri")));
    else {
      auto b = views.at(num(o, L"bufferView")).bytes;
      m.images.emplace_back(b.begin(), b.end());
    }
    auto &b = m.images.back();
    require(b.size() >= 8 &&
                ((b[0] == 137 && b[1] == 'P') || (b[0] == 255 && b[1] == 216)),
            "Image header");
  }
  std::vector<int> tex;
  for (auto v : arr(root, L"textures")) {
    int id = num(v.GetObject(), L"source");
    require(size_t(id) < m.images.size(), "Texture reference");
    tex.push_back(id);
  }
  for (auto v : arr(root, L"materials")) {
    auto o = v.GetObject(), p = obj(o, L"pbrMetallicRoughness");
    Material a;
    if (p.HasKey(L"baseColorFactor"))
      a.base = xyzw(arr(p, L"baseColorFactor"));
    if (o.HasKey(L"emissiveFactor"))
      a.emissive = xyz(arr(o, L"emissiveFactor"));
    a.metal = real(p, L"metallicFactor", 1);
    a.rough = real(p, L"roughnessFactor", 1);
    a.alpha = str(o, L"alphaMode", L"OPAQUE");
    a.twoSided = o.GetNamedBoolean(L"doubleSided", false);
    a.cutoff = real(o, L"alphaCutoff", .5f);
    require(a.alpha == "MASK" || a.alpha == "OPAQUE" || a.alpha == "BLEND",
            "Alpha mode");
    auto map = [&](Obj from, const wchar_t *k) {
      if (from.HasKey(k)) {
        auto t = obj(from, k);
        a.textures[winrt::to_string(k)] = {tex.at(num(t, L"index")),
                                           num(t, L"texCoord", 0)};
      }
    };
    map(p, L"baseColorTexture");
    map(p, L"metallicRoughnessTexture");
    for (auto k : {L"normalTexture", L"occlusionTexture", L"emissiveTexture"})
      map(o, k);
    m.materials.push_back(a);
  }
  for (auto mesh : arr(root, L"meshes")) {
    auto &parts = m.meshes.emplace_back();
    for (auto item : arr(mesh.GetObject(), L"primitives")) {
      auto o = item.GetObject();
      auto &p = parts.emplace_back();
      require(num(o, L"mode", 4) == 4, "Triangles only");
      p.material = num(o, L"material");
      require(p.material >= -1 && p.material < int(m.materials.size()),
              "Bad material");
      auto attrs = obj(o, L"attributes");
      auto pos = ac.at(num(attrs, L"POSITION"));
      require(pos.n == 3, "POSITION width");
      for (auto pair : attrs) {
        auto key = winrt::to_string(pair.Key());
        auto &stream = p.attributes[key];
        auto &a = ac.at(integer(pair.Value().GetNumber()));
        require(a.count == pos.count, "Attribute mismatch");
        stream.reserve(a.count);
        for (int i = 0; i < a.count; i++)
          stream.push_back(a.row(i));
      }
      if (o.HasKey(L"indices")) {
        auto &a = ac.at(num(o, L"indices"));
        require(a.n == 1 && !a.norm &&
                    (a.type == 5121 || a.type == 5123 || a.type == 5125),
                "Bad index type");
        for (int i = 0; i < a.count; i++) {
          auto index = uint32_t(a.get(i));
          require(index < unsigned(pos.count), "Bad index");
          p.indices.push_back(index);
        }
      } else
        for (int i = 0; i < pos.count; i++)
          p.indices.push_back(i);
      require(p.indices.size() % 3 == 0, "Index count");
      if (!p.attributes.contains("NORMAL")) {
        auto &ns = p.attributes["NORMAL"];
        ns.resize(pos.count, Q{0, 0, 0, 0});
        auto &vs = p.attributes.at("POSITION");
        for (size_t i = 0; i < p.indices.size(); i += 3) {
          auto at = [&](int k) {
            auto v = vs[p.indices[i + k]];
            return V{v.x, v.y, v.z};
          };
          auto n = cross(at(1) - at(0), at(2) - at(0));
          for (int k = 0; k < 3; k++) {
            auto &q = ns[p.indices[i + k]];
            q.x += n.x;
            q.y += n.y;
            q.z += n.z;
          }
        }
        for (auto &q : ns) {
          auto n = unit({q.x, q.y, q.z});
          q = {n.x, n.y, n.z, 0};
        }
      }
    }
  }

  auto nodes = arr(root, L"nodes");
  rig.parent.resize(nodes.Size(), -1);
  for (unsigned i = 0; i < nodes.Size(); i++) {
    auto o = nodes.GetObjectAt(i);
    rig.rest.push_back(transform(o));
    m.names.push_back(str(o, L"name"));
    int mesh = num(o, L"mesh");
    require(mesh >= -1 && mesh < int(m.meshes.size()), "Unknown mesh");
    m.mesh.push_back(mesh);
    m.skin.push_back(num(o, L"skin"));
    for (auto c : arr(o, L"children")) {
      auto &k = rig.parent.at(integer(c.GetNumber()));
      require(k == -1, "Multiple parents");
      k = i;
    }
  }
  rig.validate();
  auto scenes = arr(root, L"scenes");
  if (scenes.Size()) {
    for (auto c : arr(scenes.GetObjectAt(num(root, L"scene", 0)), L"nodes")) {
      auto i = integer(c.GetNumber());
      require(rig.parent.at(i) == -1, "Invalid scene root");
      m.roots.push_back(i);
    }
  } else
    for (unsigned i = 0; i < nodes.Size(); i++)
      if (rig.parent[i] < 0)
        m.roots.push_back(i);
  for (auto v : arr(root, L"skins")) {
    auto o = v.GetObject();
    auto &s = m.skins.emplace_back();
    for (auto c : arr(o, L"joints")) {
      int id = integer(c.GetNumber());
      require(unsigned(id) < nodes.Size(), "Joint reference");
      s.joints.push_back(id);
    }
    s.inverseBind.resize(s.joints.size(), mat(XMMatrixIdentity()));
    if (o.HasKey(L"inverseBindMatrices")) {
      auto a = ac.at(num(o, L"inverseBindMatrices"));
      require(a.n == 16 && a.count == int(s.joints.size()),
              "Joint matrix count");
      for (int i = 0; i < a.count; i++)
        for (int j = 0; j < 16; j++)
          s.inverseBind[i].m[j / 4][j % 4] = float(a.get(i, j));
    }
  }
  for (size_t i = 0; i < m.skin.size(); i++)
    if (m.skin[i] != -1) {
      auto &s = m.skins.at(m.skin[i]);
      for (auto &part : m.meshes.at(m.mesh[i])) {
        auto &weights = part.attributes.at("WEIGHTS_0");
        auto &joints = part.attributes.at("JOINTS_0");
        for (size_t j = 0; j < weights.size(); j++) {
          auto &w = weights[j];
          float sum = w.x + w.y + w.z + w.w;
          require(sum > 0 && std::min({w.x, w.y, w.z, w.w}) >= 0,
                  "Skin weights");
          w = quat(XMLoadFloat4(&w) / sum);
          auto q = joints.at(j);
          for (float k : {q.x, q.y, q.z, q.w})
            require(k >= 0 && floor(k) == k && k < s.joints.size(),
                    "Joint index");
        }
      }
    }
  for (auto v : arr(root, L"animations")) {
    auto o = v.GetObject();
    auto samplers = arr(o, L"samplers");
    Clip clip;
    clip.name = str(o, L"name");
    if (clip.name.empty() || lib.clips.contains(clip.name))
      clip.name += "#" + std::to_string(lib.clips.size());
    for (auto cv : arr(o, L"channels")) {
      auto c = cv.GetObject(), target = obj(c, L"target"),
           s = samplers.GetObjectAt(num(c, L"sampler"));
      Track t;
      t.node = num(target, L"node");
      t.path = str(target, L"path");
      t.interp = str(s, L"interpolation", L"LINEAR");
      require(unsigned(t.node) < nodes.Size() &&
                  (t.path == "translation" || t.path == "rotation" ||
                   t.path == "scale"),
              "Unsupported channel");
      require(t.interp == "STEP" || t.interp == "LINEAR" ||
                  t.interp == "CUBICSPLINE",
              "Unknown interpolation");
      auto a = ac.at(num(s, L"input")), b = ac.at(num(s, L"output"));
      require(a.n == 1 && b.n == (t.path == "rotation" ? 4 : 3) &&
                  b.count == a.count * (t.interp == "CUBICSPLINE" ? 3 : 1),
              "Track shape");
      for (int i = 0; i < a.count; i++) {
        float k = float(a.get(i));
        require(k >= 0 && (i == 0 || k > t.times.back()), "Invalid key times");
        t.times.push_back(k);
      }
      for (int i = 0; i < b.count; i++) {
        auto q = b.row(i);
        if (t.path == "rotation" && (t.interp != "CUBICSPLINE" || i % 3 == 1))
          q = rotation(q);
        t.values.push_back(q);
      }
      clip.duration = std::max(clip.duration, t.times.back());
      clip.tracks.push_back(std::move(t));
    }
    auto name = clip.name;
    require(lib.clips.emplace(name, std::move(clip)).second, "Duplicate clip");
  }
  return m;
}
} // namespace g
