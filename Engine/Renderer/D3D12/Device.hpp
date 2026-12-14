#pragma once
#include "../../Diagnostics/Profile.hpp"
#include "../../Scene/Scene.hpp"
#include <DirectXMath.h>
#include <algorithm>
#include <chrono>
#include <cmath>
#include <d3d12.h>
#include <d3dcompiler.h>
#include <dxgi1_6.h>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>
#include <windows.h>
#include <wrl.h>
namespace native71 {
using namespace DirectX;
using Microsoft::WRL::ComPtr;
using R = ComPtr<ID3D12Resource>;
using namespace std;
constexpr auto depth = D3D12_RESOURCE_STATE_DEPTH_WRITE,
               readTex = D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE,
               copyOut = D3D12_RESOURCE_STATE_COPY_SOURCE,
               render = D3D12_RESOURCE_STATE_RENDER_TARGET;
constexpr auto rgba = DXGI_FORMAT_R8G8B8A8_UNORM;
#define OK(x) check((x), __LINE__)
class Device {
  std::ostream& logFile = std::clog;
  void check(HRESULT hr, int line) {
    if (FAILED(hr)) {
      logFile << "HRESULT " << hex << hr << dec << " at " << line << endl;
      throw runtime_error("Graphics initialization or execution failed");
    }
  }
  int W = 1600, H = 900;
  static constexpr int S = 3072;
  ComPtr<ID3D12Device> dev;
  ComPtr<ID3D12CommandQueue> queue7;
  ComPtr<ID3D12GraphicsCommandList> cmd;
  ComPtr<ID3D12CommandAllocator> alloc;
  ComPtr<ID3D12Fence> fence;
  ComPtr<IDXGISwapChain3> swap7;
  ComPtr<ID3D12RootSignature> root;
  ComPtr<ID3D12PipelineState> lit, cast7, blend;
  ComPtr<ID3D12DescriptorHeap> rt, ds, srv;
  R color[2], z, shadow, tex, ib, vb, readback;
  D3D12_VERTEX_BUFFER_VIEW view;
  HANDLE evt = nullptr;
  UINT64 signal7 = 0;
  D3D12_INDEX_BUFFER_VIEW indices{};
  ComPtr<ID3D12QueryHeap> timestamps;
  struct Slot {
    ComPtr<ID3D12CommandAllocator> commands;
    R upload;
    UINT64 done = 0;
    size_t capacity = 0;
    g::Profile sample;
  };
  Slot ring[3];
  UINT64 serial = 0, hz = 0;
  g::Queue lists[2];
  R times;
  const g::Scene *scene = nullptr;
  auto cpu(ID3D12DescriptorHeap *h, int i = 0) {
    auto a = h->GetCPUDescriptorHandleForHeapStart();
    a.ptr += i * dev->GetDescriptorHandleIncrementSize(h->GetDesc().Type);
    return a;
  }
  R resource(size_t w, UINT h, DXGI_FORMAT fmt, D3D12_RESOURCE_FLAGS flags,
             D3D12_RESOURCE_STATES state,
             D3D12_HEAP_TYPE type = D3D12_HEAP_TYPE_DEFAULT, int layers = 1,
             int mips = 1) {
    D3D12_HEAP_PROPERTIES heap{};
    heap.Type = type;
    D3D12_RESOURCE_DESC d{};
    d.Width = w;
    d.Height = h;
    d.MipLevels = mips;
    d.DepthOrArraySize = layers;
    d.Format = fmt;
    d.SampleDesc.Count = 1;
    d.Flags = flags;
    bool buffer = fmt == DXGI_FORMAT_UNKNOWN;
    d.Dimension = buffer ? D3D12_RESOURCE_DIMENSION_BUFFER
                         : D3D12_RESOURCE_DIMENSION_TEXTURE2D;
    d.Layout =
        buffer ? D3D12_TEXTURE_LAYOUT_ROW_MAJOR : D3D12_TEXTURE_LAYOUT_UNKNOWN;
    R a;
    D3D12_CLEAR_VALUE clear{};auto cv=(D3D12_CLEAR_VALUE*)nullptr;
 if(flags&D3D12_RESOURCE_FLAG_ALLOW_DEPTH_STENCIL){clear.Format=DXGI_FORMAT_D32_FLOAT;clear.DepthStencil.Depth=1;cv=&clear;}
 if(flags&D3D12_RESOURCE_FLAG_ALLOW_RENDER_TARGET){clear.Format=fmt;memcpy(clear.Color,&scene->frame.sky,16);cv=&clear;}
 if(buffer&&type==D3D12_HEAP_TYPE_DEFAULT)state=D3D12_RESOURCE_STATE_COMMON;
 OK(dev->CreateCommittedResource(&heap, D3D12_HEAP_FLAG_NONE, &d, state,cv, IID_PPV_ARGS(&a)));
    return a;
  }
  R upload(size_t bytes) {
    return resource(bytes, 1, DXGI_FORMAT_UNKNOWN, D3D12_RESOURCE_FLAG_NONE,
                    D3D12_RESOURCE_STATE_GENERIC_READ, D3D12_HEAP_TYPE_UPLOAD);
  }
  void change(ID3D12Resource *r, D3D12_RESOURCE_STATES from,
              D3D12_RESOURCE_STATES to) {
    D3D12_RESOURCE_BARRIER b{};
    b.Transition = {r, D3D12_RESOURCE_BARRIER_ALL_SUBRESOURCES, from, to};
    cmd->ResourceBarrier(1, &b);
  }
  void wait(UINT64 value);
  UINT64 submit();
static constexpr DXGI_FORMAT fp=DXGI_FORMAT_R16G16B16A16_FLOAT;
 int tile=256,cachedCount=0;g::M atlasVP[30]{};R fields[2];ComPtr<ID3D12PipelineState> fieldPSO;float simTime=0;g::V anchorPos{};bool roofValid=false;R localDepth;ComPtr<ID3D12PipelineState> localCast;
 R nearDepth,roof,ibl;
 void initSky(const filesystem::path&);
 g::Frame prev{};vector<g::M> oldPose;
 UINT64 lightAddress=0;R targets[14];ComPtr<ID3D12RootSignature> postRoot;ComPtr<ID3D12PipelineState> flames,cinders,drops,preDepth,high,alphaHigh,nearCast,roofCast,postPSO[12];
 void initPost(const filesystem::path&);
 void composite(UINT64 addr,int output);
 void data();
  void shaders(const filesystem::path &);

public:
  ID3D12Device* native()const{return dev.Get();}
  Device() = default;
  Device(const Device &) = delete;
  Device &operator=(const Device &) = delete;
  ~Device();
  void init(HWND, int, int, const g::Scene &, const filesystem::path &);
  void draw(bool deterministic = false, const char *capture = nullptr);
  g::Profile lastCompleted;
  void drain();
};
} // namespace native71
