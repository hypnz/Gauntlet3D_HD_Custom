#include "Device.hpp"
namespace native71 {
void Device::wait(UINT64 value) {
  if (!value)
    return;
  if (fence->GetCompletedValue() < value) {
    OK(fence->SetEventOnCompletion(value, evt));
    if (WaitForSingleObject(evt, 15000) != WAIT_OBJECT_0)
      throw runtime_error("GPU timeout");
  }
  OK(dev->GetDeviceRemovedReason());
}
UINT64 Device::submit() {
  OK(cmd->Close());
  ID3D12CommandList *l[] = {cmd.Get()};
  queue7->ExecuteCommandLists(1, l);
  UINT64 next = signal7 + 1;
  OK(queue7->Signal(fence.Get(), next));
  return signal7 = next;
}
void Device::drain() { wait(signal7); }
Device::~Device() {
  try {
    drain();
  } catch (...) {
  }
  if (evt)
    CloseHandle(evt);
}
void Device::init(HWND hwnd, int width, int height, const g::Scene &source,
                  const filesystem::path &shader) {
  g::require(!dev && width > 0 && height > 0 && width <= 8192 && height <= 8192,
             "Device initialization");
  scene = &source;
  W = width;
  H = height;
  ComPtr<IDXGIFactory6> factory;
  OK(CreateDXGIFactory2(0, IID_PPV_ARGS(&factory)));
  ComPtr<IDXGIAdapter1> adapter;
  for (UINT i = 0;; i++) {
    if (FAILED(factory->EnumAdapterByGpuPreference(
            i, DXGI_GPU_PREFERENCE_HIGH_PERFORMANCE,
            IID_PPV_ARGS(adapter.ReleaseAndGetAddressOf())))) {
      OK(factory->EnumWarpAdapter(IID_PPV_ARGS(&adapter)));
      OK(D3D12CreateDevice(adapter.Get(), D3D_FEATURE_LEVEL_11_0,
                           IID_PPV_ARGS(&dev)));
      break;
    }
    if (SUCCEEDED(D3D12CreateDevice(adapter.Get(), D3D_FEATURE_LEVEL_11_0,
                                    IID_PPV_ARGS(&dev))))
      break;
  }
  DXGI_ADAPTER_DESC1 desc{};
  adapter->GetDesc1(&desc);
  logFile << filesystem::path(desc.Description).string() << " " << W << "x" << H
          << endl;
  D3D12_COMMAND_QUEUE_DESC q{};
  OK(dev->CreateCommandQueue(&q, IID_PPV_ARGS(&queue7)));
  OK(dev->CreateCommandAllocator(q.Type, IID_PPV_ARGS(&alloc)));
  OK(dev->CreateCommandList(0, q.Type, alloc.Get(), nullptr,
                            IID_PPV_ARGS(&cmd)));
  OK(dev->CreateFence(0, D3D12_FENCE_FLAG_NONE, IID_PPV_ARGS(&fence)));
  evt = CreateEvent(nullptr, FALSE, FALSE, nullptr);
  auto heap = [this](D3D12_DESCRIPTOR_HEAP_TYPE type, auto &out) {
    D3D12_DESCRIPTOR_HEAP_DESC a{type, 320,
                                 type == D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV
                                     ? D3D12_DESCRIPTOR_HEAP_FLAG_SHADER_VISIBLE
                                     : D3D12_DESCRIPTOR_HEAP_FLAG_NONE};
    OK(dev->CreateDescriptorHeap(&a, IID_PPV_ARGS(&out)));
  };
  heap(D3D12_DESCRIPTOR_HEAP_TYPE_RTV, rt);
  heap(D3D12_DESCRIPTOR_HEAP_TYPE_DSV, ds);
  heap(D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV, srv);
  if (hwnd) {
    DXGI_SWAP_CHAIN_DESC1 d{};
    d.Width = W;
    d.Height = H;
    d.Format = rgba;
    d.BufferCount = 2;
    d.SampleDesc.Count = 1;
    d.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
    d.SwapEffect = DXGI_SWAP_EFFECT_FLIP_DISCARD;
    ComPtr<IDXGISwapChain1> sc;
    OK(factory->CreateSwapChainForHwnd(queue7.Get(), hwnd, &d, nullptr, nullptr,
                                       &sc));
    OK(sc.As(&swap7));
    factory->MakeWindowAssociation(hwnd, DXGI_MWA_NO_ALT_ENTER);
    for (int i = 0; i < 2; i++)
      OK(swap7->GetBuffer(i, IID_PPV_ARGS(&color[i])));
  } else {
    color[0] = resource(W, H, rgba, D3D12_RESOURCE_FLAG_ALLOW_RENDER_TARGET,
                        D3D12_RESOURCE_STATE_COMMON);
    readback =
        resource(((W * 4 + 255) & ~255) * H, 1, DXGI_FORMAT_UNKNOWN,
                 D3D12_RESOURCE_FLAG_NONE, D3D12_RESOURCE_STATE_COPY_DEST,
                 D3D12_HEAP_TYPE_READBACK);
  }
  for (int i = 0; i < 2; i++)
    if (color[i])
      dev->CreateRenderTargetView(color[i].Get(), nullptr, cpu(rt.Get(), i));
  z = resource(W, H, DXGI_FORMAT_R32_TYPELESS,
               D3D12_RESOURCE_FLAG_ALLOW_DEPTH_STENCIL, depth);
  shadow = resource(S, S, DXGI_FORMAT_R32_TYPELESS,
                    D3D12_RESOURCE_FLAG_ALLOW_DEPTH_STENCIL, readTex);
  
  D3D12_DEPTH_STENCIL_VIEW_DESC dd{};
  dd.Format = DXGI_FORMAT_D32_FLOAT;
  dd.ViewDimension = D3D12_DSV_DIMENSION_TEXTURE2D;
  dev->CreateDepthStencilView(z.Get(),&dd,cpu(ds.Get()));
  dev->CreateDepthStencilView(shadow.Get(), &dd, cpu(ds.Get(), 1));
  D3D12_SHADER_RESOURCE_VIEW_DESC s{};
  s.Format = DXGI_FORMAT_R32_FLOAT;
  s.Shader4ComponentMapping = D3D12_DEFAULT_SHADER_4_COMPONENT_MAPPING;
  s.ViewDimension = D3D12_SRV_DIMENSION_TEXTURE2D;
  s.Texture2D.MipLevels = 1;
  dev->CreateShaderResourceView(shadow.Get(), &s, cpu(srv.Get(), 1));
  nearDepth=resource(S,S,DXGI_FORMAT_R32_TYPELESS,D3D12_RESOURCE_FLAG_ALLOW_DEPTH_STENCIL,readTex);
  roof=resource(S,S,DXGI_FORMAT_R32_TYPELESS,D3D12_RESOURCE_FLAG_ALLOW_DEPTH_STENCIL,readTex);
  dev->CreateDepthStencilView(nearDepth.Get(),&dd,cpu(ds.Get(),2));
  dev->CreateDepthStencilView(roof.Get(),&dd,cpu(ds.Get(),3));
  dev->CreateShaderResourceView(nearDepth.Get(),&s,cpu(srv.Get(),2));
  dev->CreateShaderResourceView(roof.Get(),&s,cpu(srv.Get(),4));
  tile=clamp(int(scene->frame.extra.x),128,768);
 localDepth=resource(tile*6,tile*5,DXGI_FORMAT_R32_TYPELESS,D3D12_RESOURCE_FLAG_ALLOW_DEPTH_STENCIL,readTex);
 dev->CreateDepthStencilView(localDepth.Get(),&dd,cpu(ds.Get(),4));
 dev->CreateShaderResourceView(localDepth.Get(),&s,cpu(srv.Get(),5));
 for(int i=0;i<2;i++){
 fields[i]=resource(512,512,fp,D3D12_RESOURCE_FLAG_ALLOW_RENDER_TARGET,readTex);
 dev->CreateRenderTargetView(fields[i].Get(),nullptr,cpu(rt.Get(),20+i));
 dev->CreateShaderResourceView(fields[i].Get(),nullptr,cpu(srv.Get(),8+i));}
 g::require(evt != nullptr, "Fence event");
  for (auto &slot : ring)
    OK(dev->CreateCommandAllocator(q.Type, IID_PPV_ARGS(&slot.commands)));
  D3D12_QUERY_HEAP_DESC query{D3D12_QUERY_HEAP_TYPE_TIMESTAMP, 27, 0};
  OK(dev->CreateQueryHeap(&query, IID_PPV_ARGS(&timestamps)));
  OK(queue7->GetTimestampFrequency(&hz));
  times = resource(216, 1, DXGI_FORMAT_UNKNOWN, D3D12_RESOURCE_FLAG_NONE,
                   D3D12_RESOURCE_STATE_COPY_DEST, D3D12_HEAP_TYPE_READBACK);
  shaders(shader);
  data();initSky(shader.parent_path());initPost(shader.parent_path());
}
} // namespace native71
