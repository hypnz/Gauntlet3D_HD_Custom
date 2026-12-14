#include "Device.hpp"
namespace native71 {
void Device::data() {
  // One immutable GPU copy of each dataset shared by all instances and passes.
  vector<R> pending;
  auto buffer = [&](auto &src, D3D12_RESOURCE_STATES state) {
    auto bytes = src.size() * sizeof(src[0]);
    g::require(bytes && bytes <= UINT_MAX, "Buffer bounds");
    auto &stage = pending.emplace_back(upload(bytes));
    void *ptr;
    OK(stage->Map(0, nullptr, &ptr));
    memcpy(ptr, src.data(), bytes);
    stage->Unmap(0, nullptr);
    auto gpu = resource(bytes, 1, DXGI_FORMAT_UNKNOWN, D3D12_RESOURCE_FLAG_NONE,
                        D3D12_RESOURCE_STATE_COPY_DEST);
    cmd->CopyBufferRegion(gpu.Get(), 0, stage.Get(), 0, bytes);
    change(gpu.Get(), D3D12_RESOURCE_STATE_COPY_DEST, state);
    return gpu;
  };
  vb = buffer(scene->geometry.vertices,
              D3D12_RESOURCE_STATE_VERTEX_AND_CONSTANT_BUFFER);
  ib = buffer(scene->geometry.indices, D3D12_RESOURCE_STATE_INDEX_BUFFER);
  view = {vb->GetGPUVirtualAddress(), UINT(vb->GetDesc().Width),
          sizeof(g::Vertex)};
  indices = {ib->GetGPUVirtualAddress(), UINT(ib->GetDesc().Width),
             DXGI_FORMAT_R32_UINT};
  auto n = scene->size;
  tex = resource(n, n, DXGI_FORMAT_B8G8R8A8_UNORM, D3D12_RESOURCE_FLAG_NONE,
                 D3D12_RESOURCE_STATE_COPY_DEST, D3D12_HEAP_TYPE_DEFAULT,
                 scene->layers, scene->mips);
  auto d = tex->GetDesc();
  UINT count = scene->layers * scene->mips;
  vector<D3D12_PLACED_SUBRESOURCE_FOOTPRINT> fp(count);
  UINT64 bytes;
  dev->GetCopyableFootprints(&d, 0, count, 0, fp.data(), nullptr, nullptr,
                             &bytes);
  void *p;
  auto u = upload(bytes);
  OK(u->Map(0, nullptr, &p));
  std::unique_ptr<g::Asset> srcData;
  g::Reader r{scene->geometry.textures};
  if (r.b.empty()) {
    srcData = std::make_unique<g::Asset>(scene->surfaces, 4);
    r.b = srcData->payload();
  }
  for (UINT i = 0; i < count; i++) {
    auto &a = fp[i];
    for (UINT y = 0; y < a.Footprint.Height; y++)
      r.take((char *)p + a.Offset + y * a.Footprint.RowPitch,
             4 * a.Footprint.Width);
    D3D12_TEXTURE_COPY_LOCATION src{}, dst{};
    src.pResource = u.Get();
    src.Type = D3D12_TEXTURE_COPY_TYPE_PLACED_FOOTPRINT;
    src.PlacedFootprint = a;
    dst.pResource = tex.Get();
    dst.SubresourceIndex = i;
    cmd->CopyTextureRegion(&dst, 0, 0, 0, &src, nullptr);
  }
  u->Unmap(0, nullptr);
  change(tex.Get(), D3D12_RESOURCE_STATE_COPY_DEST, readTex);
  wait(submit());
  dev->CreateShaderResourceView(tex.Get(), nullptr, cpu(srv.Get()));
}
} // namespace native71
