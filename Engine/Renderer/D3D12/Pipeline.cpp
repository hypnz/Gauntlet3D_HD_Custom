#include "Device.hpp"
namespace native71 {
void Device::shaders(const filesystem::path &shader) {
  D3D12_DESCRIPTOR_RANGE range[]={{D3D12_DESCRIPTOR_RANGE_TYPE_SRV, 2, 0, 0, 0},{D3D12_DESCRIPTOR_RANGE_TYPE_SRV, 4, 5,0,2}};
  D3D12_ROOT_PARAMETER param[7]{};
  param[0].ParameterType = D3D12_ROOT_PARAMETER_TYPE_CBV;
  param[1].ParameterType = D3D12_ROOT_PARAMETER_TYPE_DESCRIPTOR_TABLE;
  param[1].DescriptorTable = {2, range};
  param[1].ShaderVisibility = D3D12_SHADER_VISIBILITY_PIXEL;
  for (int i = 2; i <= 4; i++) {
    param[i].ParameterType = D3D12_ROOT_PARAMETER_TYPE_SRV;
    param[i].Descriptor.ShaderRegister = i;
  }
  param[5].ParameterType=D3D12_ROOT_PARAMETER_TYPE_32BIT_CONSTANTS;
  param[5].Constants={1,0,1};param[5].ShaderVisibility=D3D12_SHADER_VISIBILITY_VERTEX;
  D3D12_DESCRIPTOR_RANGE field{D3D12_DESCRIPTOR_RANGE_TYPE_SRV,1,9,0,0};
 param[6].ParameterType=D3D12_ROOT_PARAMETER_TYPE_DESCRIPTOR_TABLE;param[6].DescriptorTable={1,&field};param[6].ShaderVisibility=D3D12_SHADER_VISIBILITY_PIXEL;
  D3D12_STATIC_SAMPLER_DESC samp[2]{};
  for (int i = 0; i < 2; i++) {
    auto &s = samp[i];
    s.Filter = i ? D3D12_FILTER_COMPARISON_MIN_MAG_LINEAR_MIP_POINT
                 : D3D12_FILTER_ANISOTROPIC;
    s.MaxAnisotropy = 8;
    s.AddressU = s.AddressV = s.AddressW =
        i ? D3D12_TEXTURE_ADDRESS_MODE_CLAMP : D3D12_TEXTURE_ADDRESS_MODE_WRAP;
    s.ComparisonFunc = D3D12_COMPARISON_FUNC_LESS_EQUAL;
    s.MaxLOD = 16;
    s.ShaderRegister = i;
    s.ShaderVisibility = D3D12_SHADER_VISIBILITY_PIXEL;
  }
  D3D12_ROOT_SIGNATURE_DESC rd{
      7, param, 2, samp,
      D3D12_ROOT_SIGNATURE_FLAG_ALLOW_INPUT_ASSEMBLER_INPUT_LAYOUT};
  ComPtr<ID3DBlob> blob, err;
  OK(D3D12SerializeRootSignature(&rd, D3D_ROOT_SIGNATURE_VERSION_1, &blob,
                                 &err));
  OK(dev->CreateRootSignature(0, blob->GetBufferPointer(),
                              blob->GetBufferSize(), IID_PPV_ARGS(&root)));
  D3D12_INPUT_ELEMENT_DESC el[] = {
      {"POSITION", 0, DXGI_FORMAT_R32G32B32_FLOAT, 0, 0},
      {"NORMAL", 0, DXGI_FORMAT_R32G32B32_FLOAT, 0, 12},
      {"TEXCOORD", 0, DXGI_FORMAT_R32G32_FLOAT, 0, 24},
      {"COLOR", 0, DXGI_FORMAT_R32G32B32A32_FLOAT, 0, 32},
      {"TEXCOORD", 1, DXGI_FORMAT_R32G32_FLOAT, 0, 48},
      {"TEXCOORD", 2, DXGI_FORMAT_R32G32B32A32_FLOAT, 0, 56},
      {"TEXCOORD", 3, DXGI_FORMAT_R32G32B32A32_FLOAT, 0, 72}};
  auto compile = [&](const char *entry, const char *target) {
    ComPtr<ID3DBlob> b;
    auto hr = D3DCompileFromFile(shader.c_str(), nullptr,
                                 D3D_COMPILE_STANDARD_FILE_INCLUDE, entry,
                                 target, D3DCOMPILE_OPTIMIZATION_LEVEL3, 0, &b,
                                 err.ReleaseAndGetAddressOf());
    if (err)
      logFile << (char *)err->GetBufferPointer() << endl;
    OK(hr);
    return b;
  };
  auto vs = compile("mainVS", "vs_5_1"), sv = compile("shadowVS", "vs_5_1"),
       ps = compile("mainPS", "ps_5_1"), mask = compile("maskPS", "ps_5_1");
  D3D12_GRAPHICS_PIPELINE_STATE_DESC p{};
  p.pRootSignature = root.Get();
  p.InputLayout = {el, 7};
  p.VS = {vs->GetBufferPointer(), vs->GetBufferSize()};
  p.PS = {ps->GetBufferPointer(), ps->GetBufferSize()};
  p.BlendState.RenderTarget[0].RenderTargetWriteMask = 15;
  p.SampleMask = UINT_MAX;
  p.RasterizerState.FillMode = D3D12_FILL_MODE_SOLID;
  p.RasterizerState.CullMode = D3D12_CULL_MODE_NONE;
  p.RasterizerState.DepthClipEnable = true;
  p.DepthStencilState.DepthEnable = true;
  p.DepthStencilState.DepthWriteMask = D3D12_DEPTH_WRITE_MASK_ALL;
  p.DepthStencilState.DepthFunc = D3D12_COMPARISON_FUNC_LESS;
  p.PrimitiveTopologyType = D3D12_PRIMITIVE_TOPOLOGY_TYPE_TRIANGLE;
  p.NumRenderTargets = 1;
  p.RTVFormats[0] = rgba;
  p.DSVFormat = DXGI_FORMAT_D32_FLOAT;
  p.SampleDesc.Count = 1;
  OK(dev->CreateGraphicsPipelineState(&p, IID_PPV_ARGS(&lit)));
  auto alpha = p;
  auto &rtBlend = alpha.BlendState.RenderTarget[0];
  rtBlend.BlendEnable = true;
  rtBlend.SrcBlend = D3D12_BLEND_SRC_ALPHA;
  rtBlend.DestBlend = D3D12_BLEND_INV_SRC_ALPHA;
  rtBlend.BlendOp = D3D12_BLEND_OP_ADD;
  rtBlend.SrcBlendAlpha = D3D12_BLEND_ONE;
  rtBlend.DestBlendAlpha = D3D12_BLEND_INV_SRC_ALPHA;
  rtBlend.BlendOpAlpha = D3D12_BLEND_OP_ADD;
  alpha.DepthStencilState.DepthWriteMask = D3D12_DEPTH_WRITE_MASK_ZERO;
  OK(dev->CreateGraphicsPipelineState(&alpha, IID_PPV_ARGS(&blend)));
  p.RTVFormats[0]=fp;alpha.RTVFormats[0]=fp;
 auto zOnly=p;
 zOnly.NumRenderTargets=0;zOnly.RTVFormats[0]=DXGI_FORMAT_UNKNOWN;
 zOnly.PS={mask->GetBufferPointer(),mask->GetBufferSize()};
 OK(dev->CreateGraphicsPipelineState(&zOnly,IID_PPV_ARGS(&preDepth)));
 auto opaque=p;
 opaque.DepthStencilState.DepthFunc=D3D12_COMPARISON_FUNC_EQUAL;
 opaque.DepthStencilState.DepthWriteMask=D3D12_DEPTH_WRITE_MASK_ZERO;
 auto gbuffer=compile("opaquePS","ps_5_1");
 opaque.PS={gbuffer->GetBufferPointer(),gbuffer->GetBufferSize()};
 opaque.NumRenderTargets=3;opaque.RTVFormats[1]=opaque.RTVFormats[2]=fp;
 OK(dev->CreateGraphicsPipelineState(&opaque,IID_PPV_ARGS(&high)));
 rtBlend.SrcBlendAlpha=D3D12_BLEND_ZERO;rtBlend.DestBlendAlpha=D3D12_BLEND_INV_SRC_ALPHA;
 OK(dev->CreateGraphicsPipelineState(&alpha,IID_PPV_ARGS(&alphaHigh)));
 auto drop=alpha;drop.InputLayout={};
 auto dv=compile("rainVS","vs_5_1"),dp=compile("rainPS","ps_5_1");
 drop.VS={dv->GetBufferPointer(),dv->GetBufferSize()};drop.PS={dp->GetBufferPointer(),dp->GetBufferSize()};
 OK(dev->CreateGraphicsPipelineState(&drop,IID_PPV_ARGS(&drops)));
 auto fieldPass=drop;
 auto fv=compile("fieldVS","vs_5_1"),fpix=compile("fieldPS","ps_5_1");
 fieldPass.VS={fv->GetBufferPointer(),fv->GetBufferSize()};fieldPass.PS={fpix->GetBufferPointer(),fpix->GetBufferSize()};
 fieldPass.BlendState.RenderTarget[0].BlendEnable=false;fieldPass.DepthStencilState.DepthEnable=false;fieldPass.DSVFormat=DXGI_FORMAT_UNKNOWN;
 OK(dev->CreateGraphicsPipelineState(&fieldPass,IID_PPV_ARGS(&fieldPSO)));
 auto firePSO=[&](const char* vsName,const char* psName,ComPtr<ID3D12PipelineState>& target){
 auto v=compile(vsName,"vs_5_1"),q=compile(psName,"ps_5_1");
 drop.VS={v->GetBufferPointer(),v->GetBufferSize()};drop.PS={q->GetBufferPointer(),q->GetBufferSize()};
 OK(dev->CreateGraphicsPipelineState(&drop,IID_PPV_ARGS(&target)));};
 firePSO("fireVS","firePS",flames);firePSO("cinderVS","cinderPS",cinders);
 p.VS = {sv->GetBufferPointer(), sv->GetBufferSize()};
  p.PS = {mask->GetBufferPointer(), mask->GetBufferSize()};
  p.NumRenderTargets = 0;
  p.RTVFormats[0] = DXGI_FORMAT_UNKNOWN;
  p.RasterizerState.DepthBias = 340;
  p.RasterizerState.SlopeScaledDepthBias = 1.6f;
  OK(dev->CreateGraphicsPipelineState(&p, IID_PPV_ARGS(&cast7)));
  auto n=compile("nearVS","vs_5_1");p.VS={n->GetBufferPointer(),n->GetBufferSize()};
  OK(dev->CreateGraphicsPipelineState(&p,IID_PPV_ARGS(&nearCast)));
  auto loc=compile("localVS","vs_5_1");p.VS={loc->GetBufferPointer(),loc->GetBufferSize()};
 p.RasterizerState.DepthBias=80;p.RasterizerState.SlopeScaledDepthBias=1;
 OK(dev->CreateGraphicsPipelineState(&p,IID_PPV_ARGS(&localCast)));
 auto roofShader=compile("roofVS","vs_5_1");p.VS={roofShader->GetBufferPointer(),roofShader->GetBufferSize()};
  p.RasterizerState.DepthBias=0;p.RasterizerState.SlopeScaledDepthBias=0;
  OK(dev->CreateGraphicsPipelineState(&p,IID_PPV_ARGS(&roofCast)));
}
} // namespace native71
