#include "Device.hpp"
namespace native71{
void Device::initPost(const filesystem::path& path){
 D3D12_DESCRIPTOR_RANGE range{D3D12_DESCRIPTOR_RANGE_TYPE_SRV,14,5,0,0};
 D3D12_ROOT_PARAMETER param[3]{};param[0].ParameterType=D3D12_ROOT_PARAMETER_TYPE_CBV;
 param[1].ParameterType=D3D12_ROOT_PARAMETER_TYPE_DESCRIPTOR_TABLE;param[1].DescriptorTable={1,&range};param[1].ShaderVisibility=D3D12_SHADER_VISIBILITY_PIXEL;
 D3D12_STATIC_SAMPLER_DESC ss{};ss.Filter=D3D12_FILTER_MIN_MAG_MIP_LINEAR;ss.AddressU=ss.AddressV=ss.AddressW=D3D12_TEXTURE_ADDRESS_MODE_CLAMP;ss.ShaderRegister=2;ss.MaxLOD=16;ss.ComparisonFunc=D3D12_COMPARISON_FUNC_ALWAYS;
 param[2].ParameterType=D3D12_ROOT_PARAMETER_TYPE_SRV;param[2].Descriptor.ShaderRegister=4;D3D12_ROOT_SIGNATURE_DESC rd{3,param,1,&ss,D3D12_ROOT_SIGNATURE_FLAG_NONE};ComPtr<ID3DBlob> blob,err;
 OK(D3D12SerializeRootSignature(&rd,D3D_ROOT_SIGNATURE_VERSION_1,&blob,&err));OK(dev->CreateRootSignature(0,blob->GetBufferPointer(),blob->GetBufferSize(),IID_PPV_ARGS(&postRoot)));
 auto compile=[&](const char* entry,const char* profile){ComPtr<ID3DBlob> b;auto hr=D3DCompileFromFile((path/"PostProcessing"/"Composite.hlsl").c_str(),nullptr,D3D_COMPILE_STANDARD_FILE_INCLUDE,entry,profile,D3DCOMPILE_OPTIMIZATION_LEVEL3,0,&b,err.ReleaseAndGetAddressOf());if(err)logFile<<(char*)err->GetBufferPointer()<<endl;OK(hr);return b;};
 auto vs=compile("fullscreen","vs_5_1");
 for(int i=0;i<14;i++){
 int factor=i==10?2:i==11?4:i>=12?max(1,int(scene->frame.renderOpts.y)):i>=5||i==0?1:i==2?4:2;
 targets[i]=resource(max(1,W/factor),max(1,H/factor),fp,D3D12_RESOURCE_FLAG_ALLOW_RENDER_TARGET,readTex);
 dev->CreateRenderTargetView(targets[i].Get(),nullptr,cpu(rt.Get(),2+i));
 }
 const char* names[]={"bright","reduce","expand","effects","finalColor","resolveAA","halfDepth","quarterDepth","reflections"};
 for(int pass=0;pass<9;pass++){
 auto ps=compile(names[pass],"ps_5_1");
 D3D12_GRAPHICS_PIPELINE_STATE_DESC p{};p.pRootSignature=postRoot.Get();p.VS={vs->GetBufferPointer(),vs->GetBufferSize()};p.PS={ps->GetBufferPointer(),ps->GetBufferSize()};
 p.BlendState.RenderTarget[0].RenderTargetWriteMask=15;p.SampleMask=UINT_MAX;p.RasterizerState.FillMode=D3D12_FILL_MODE_SOLID;p.RasterizerState.CullMode=D3D12_CULL_MODE_NONE;p.RasterizerState.DepthClipEnable=true;
 p.PrimitiveTopologyType=D3D12_PRIMITIVE_TOPOLOGY_TYPE_TRIANGLE;p.NumRenderTargets=1;p.RTVFormats[0]=pass==5?rgba:fp;if(pass==5){p.NumRenderTargets=2;p.RTVFormats[1]=fp;}p.SampleDesc.Count=1;
 OK(dev->CreateGraphicsPipelineState(&p,IID_PPV_ARGS(&postPSO[pass])));
 for(int parity=0;parity<2;parity++)for(int j=0;j<14;j++){
 D3D12_SHADER_RESOURCE_VIEW_DESC s{};s.Format=j==5?DXGI_FORMAT_R32_FLOAT:fp;s.Shader4ComponentMapping=D3D12_DEFAULT_SHADER_4_COMPONENT_MAPPING;s.ViewDimension=D3D12_SRV_DIMENSION_TEXTURE2D;s.Texture2D.MipLevels=1;
 int src=j==13?12+parity:j==12?13-parity:j<5?j:j==9?8+parity:j>=10?j:j-1;
 int dst=pass==8?13-parity:pass>=6?pass+4:pass==5?9-parity:pass==4?7:pass+1;
 dev->CreateShaderResourceView(j==5?z.Get():src==dst?nullptr:targets[src].Get(),&s,cpu(srv.Get(),16+pass*28+14*parity+j));
 }}
}
void Device::composite(UINT64 addr,int output){
 change(targets[0].Get(),render,readTex);change(z.Get(),depth,readTex);
 cmd->SetGraphicsRootSignature(postRoot.Get());cmd->SetGraphicsRootConstantBufferView(0,addr);cmd->SetGraphicsRootShaderResourceView(2,lightAddress);
 auto& frame=scene->frame;
 int parity=int((serial-1)%2);for(int ix=-3;ix<6;ix++){
 if(ix<0&&frame.renderOpts.x<=0)continue;
 int pass=ix<0?ix+9:ix==0?3:ix>=4?ix:ix-1;
 if(ix==0||ix==1||ix==5)cmd->EndQuery(timestamps.Get(),D3D12_QUERY_TYPE_TIMESTAMP,((serial-1)%3)*9+(ix==0?7:ix==1?3:8));
 if(pass<3&&frame.post.y<=0)continue;
 if(pass==3&&frame.features.x==0&&frame.features.y==0&&frame.weather[0].x==0)continue;
 auto handle=srv->GetGPUDescriptorHandleForHeapStart();handle.ptr+=(16+pass*28+parity*14)*dev->GetDescriptorHandleIncrementSize(D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV);
 cmd->SetGraphicsRootDescriptorTable(1,handle);
 int dst=pass==8?13-parity:pass>=6?pass+4:pass==5?9-parity:pass==4?7:pass+1;auto dest=targets[dst].Get();auto desc=dest->GetDesc();
 D3D12_VIEWPORT v{0,0,float(desc.Width),float(desc.Height),0,1};D3D12_RECT rect{0,0,LONG(desc.Width),LONG(desc.Height)};
 cmd->RSSetViewports(1,&v);cmd->RSSetScissorRects(1,&rect);
 change(dest,readTex,render);
 auto h=cpu(rt.Get(),2+dst);
 cmd->OMSetRenderTargets(1,&h,false,nullptr);if(pass==5){D3D12_CPU_DESCRIPTOR_HANDLE pair[]={cpu(rt.Get(),output),h};cmd->OMSetRenderTargets(2,pair,false,nullptr);}cmd->SetPipelineState(postPSO[pass].Get());cmd->DrawInstanced(3,1,0,0);
 change(dest,render,readTex);
 }
 change(z.Get(),readTex,depth);
}
}
