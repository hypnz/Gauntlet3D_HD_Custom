#include "Device.hpp"
namespace native71{
void Device::initSky(const filesystem::path& path){
 ibl=resource(128,128,fp,D3D12_RESOURCE_FLAG_ALLOW_UNORDERED_ACCESS,D3D12_RESOURCE_STATE_UNORDERED_ACCESS,D3D12_HEAP_TYPE_DEFAULT,8);
 D3D12_UNORDERED_ACCESS_VIEW_DESC view{};view.Format=fp;view.ViewDimension=D3D12_UAV_DIMENSION_TEXTURE2DARRAY;view.Texture2DArray.ArraySize=8;
 dev->CreateUnorderedAccessView(ibl.Get(),nullptr,&view,cpu(srv.Get(),6));
 D3D12_DESCRIPTOR_RANGE r{D3D12_DESCRIPTOR_RANGE_TYPE_UAV,1,0,0,0};
 D3D12_ROOT_PARAMETER p[2]{};p[0].ParameterType=D3D12_ROOT_PARAMETER_TYPE_DESCRIPTOR_TABLE;p[0].DescriptorTable={1,&r};
 p[1].ParameterType=D3D12_ROOT_PARAMETER_TYPE_32BIT_CONSTANTS;p[1].Constants={0,0,8};
 D3D12_ROOT_SIGNATURE_DESC rd{2,p};ComPtr<ID3DBlob> blob,err,cs;
 OK(D3D12SerializeRootSignature(&rd,D3D_ROOT_SIGNATURE_VERSION_1,&blob,&err));
 ComPtr<ID3D12RootSignature> sig;OK(dev->CreateRootSignature(0,blob->GetBufferPointer(),blob->GetBufferSize(),IID_PPV_ARGS(&sig)));
 auto hr=D3DCompileFromFile((path/"Lighting"/"SkyBake.hlsl").c_str(),nullptr,nullptr,"bake","cs_5_1",D3DCOMPILE_OPTIMIZATION_LEVEL3,0,&cs,err.ReleaseAndGetAddressOf());if(err)logFile<<(char*)err->GetBufferPointer();OK(hr);
 D3D12_COMPUTE_PIPELINE_STATE_DESC d{};d.pRootSignature=sig.Get();d.CS={cs->GetBufferPointer(),cs->GetBufferSize()};
 ComPtr<ID3D12PipelineState> pipeline;OK(dev->CreateComputePipelineState(&d,IID_PPV_ARGS(&pipeline)));
 OK(alloc->Reset());OK(cmd->Reset(alloc.Get(),pipeline.Get()));cmd->SetComputeRootSignature(sig.Get());auto h=srv->GetGPUDescriptorHandleForHeapStart();h.ptr+=6*dev->GetDescriptorHandleIncrementSize(D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV);
 ID3D12DescriptorHeap* heaps[]={srv.Get()};cmd->SetDescriptorHeaps(1,heaps);cmd->SetComputeRootDescriptorTable(0,h);cmd->SetComputeRoot32BitConstants(1,4,&scene->frame.ambient,0);cmd->SetComputeRoot32BitConstants(1,4,&scene->frame.sun,4);
 cmd->Dispatch(16,16,8);change(ibl.Get(),D3D12_RESOURCE_STATE_UNORDERED_ACCESS,readTex);wait(submit());
 dev->CreateShaderResourceView(ibl.Get(),nullptr,cpu(srv.Get(),3));
}
}
