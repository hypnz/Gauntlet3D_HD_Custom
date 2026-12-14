#include "Device.hpp"
namespace native71 {
void Device::draw(bool deterministic, const char *shot) {
  g::require(scene && (!shot || !swap7), "Capture requires offscreen target");
  auto frame = scene->frame;
 bool hdr=frame.post.x>0;
 bool restart=!serial||frame.weather[23].x!=prev.weather[23].x;
 bool cut=restart||prev.renderOpts.x!=frame.renderOpts.x||prev.aa.x!=frame.aa.x||oldPose.size()!=scene->matrices.size();
 for(int k=0;k<4;k++)for(int l=0;l<4;l++)cut|=abs(frame.vp.m[k][l]-prev.vp.m[k][l])>(k==3?7.f:.52f);
 auto halton=[](int i,int b){float v=0,w=1;while(i){w/=b;v+=w*(i%b);i/=b;}return v;};
 if(frame.aa.x==2){
 int j=int(serial%16)+1;
 for(auto& row:frame.vp.m){row[0]+=(2*halton(j,2)-1)*row[3]/W;row[1]+=(2*halton(j,3)-1)*row[3]/H;}}
 frame.oldVP=cut?frame.vp:prev.vp;frame.oldHero=cut?frame.hero:prev.hero;
 frame.oldWind=cut?frame.weather[2]:prev.weather[2];frame.oldWind.w=cut?frame.weather[0].y:prev.weather[0].y;
 frame.screen={1.f/W,1.f/H,cut?0.f:1.f,float(scene->matrices.size()*3)};
 prev=frame;
 // 16 x 16 conservative world tiles. Bits select lights intersecting the tile.
 if(scene->lights.size()>6&&scene->lights.size()<=64){
 for(unsigned k=0;k<scene->lights.size();k++){
 auto a=scene->lights[k].positionRange;
 float r=sqrtf(a.w)+6;
 auto cell=[](float v){return int(floorf(v/6))+8;};
 for(int z=max(0,cell(a.z-frame.hero.z-r));z<=min(15,cell(a.z-frame.hero.z+r));z++)
 for(int x=max(0,cell(a.x-frame.hero.x-r));x<=min(15,cell(a.x-frame.hero.x+r));x++)
 frame.gridLights[z*16+x][k/32]|=1u<<(k%32);
 }}
 auto dir=XMVectorSet(frame.sun.x,frame.sun.y,frame.sun.z,0);
 auto origin=XMVectorSet(frame.hero.x,frame.hero.y,frame.hero.z,1);
 frame.nearShadow=g::mat(XMMatrixLookAtLH(origin+dir,origin,XMVectorSet(0,1,0,0))*XMMatrixOrthographicLH(28,28,1,2*XMVectorGetX(XMVector3Length(dir))));
 bool refresh=!roofValid||abs(frame.eye.x-anchorPos.x)>39||abs(frame.eye.z-anchorPos.z)>39;
 if(refresh)anchorPos={frame.eye.x,frame.hero.y,frame.eye.z};
 auto anchor=XMVectorSet(anchorPos.x,anchorPos.y,anchorPos.z,1);
 float dt=frame.weather[0].y-simTime;simTime=frame.weather[0].y;
 frame.fieldOrigin={anchorPos.x,anchorPos.y,anchorPos.z,refresh||restart||dt<0?-0.0001f:min(dt,2.f)};
 roofValid=frame.weather[0].x>0;
 frame.roofVP=g::mat(XMMatrixLookAtLH(anchor+XMVectorSet(0,96,0,0),anchor,XMVectorSet(0,0,1,0))*XMMatrixOrthographicLH(128,128,0,192));
 frame.inverseVP=g::mat(XMMatrixInverse(nullptr,XMLoadFloat4x4(&frame.vp)));
  int n = int(serial % 3);
  auto &slot = ring[n];
  auto retire = [&]() {
    if (!slot.done)
      return;
    wait(slot.done);
    UINT64 *stamp;
    D3D12_RANGE r{size_t(n * 72), size_t(n * 72 + 72)};
    OK(times->Map(0, &r, (void **)&stamp));
    auto ms=[&](int a,int b){return 1000.*(stamp[9*n+b]-stamp[9*n+a])/hz;};
    slot.sample.gpuMs=ms(0,4);slot.sample.shadowMs=ms(0,5);slot.sample.aoMs=ms(7,3);slot.sample.postMs=ms(3,8);
 slot.sample.lightMs=ms(1,6);slot.sample.weatherMs=ms(5,1)+ms(6,2);slot.sample.reflectMs=ms(2,7);slot.sample.temporalMs=ms(8,4);
    D3D12_RANGE empty{};
    times->Unmap(0, &empty);
    lastCompleted = slot.sample;
    slot.done = 0;
  };
  retire();
  auto start = chrono::steady_clock::now();
  slot.sample = {};
  slot.sample.frame = serial++;
  OK(slot.commands->Reset());
  OK(cmd->Reset(slot.commands.Get(), nullptr));
  g::V eye{frame.eye.x, frame.eye.y, frame.eye.z};
  for (int pass = 0; pass < 2; pass++)
    lists[pass].collect(scene->geometry, pass ? frame.light : frame.vp, eye,
                        scene->matrices,pass==0||(!frame.weather[0].x&&!frame.shadows.y),cut?nullptr:&oldPose,pass==0);
#include "Atlas.inl"
  // Root SRVs point into an upload arena owned exclusively by this fence slot.
  auto align = [](size_t s) { return (s + 255) & ~size_t(255); };
  size_t joints = align(sizeof(frame)),
         lights = joints + align(scene->matrices.size() * 96 + 16);
  size_t instances[] = {
      lights + align(scene->lights.size() * sizeof(g::Light) + 16), 0};
  instances[1] =
      instances[0] +
      align(lists[0].transforms.size() * sizeof(g::GPUInstance) + 16);
  size_t bytes =
      instances[1] +
      align(lists[1].transforms.size() * sizeof(g::GPUInstance) + 16);
  if (bytes > slot.capacity) {
    slot.upload = upload(bytes);
    slot.capacity = bytes;
  }
  char *ptr;
  OK(slot.upload->Map(0, nullptr, (void **)&ptr));
  memcpy(ptr, &frame, sizeof frame);
  for (size_t k = 0; k < scene->matrices.size(); k++) {
    auto t = g::mat(XMMatrixTranspose(XMLoadFloat4x4(&scene->matrices[k])));
    memcpy(ptr + joints + k * 48, &t, 48);
  }
  if(cut)oldPose=scene->matrices;
  for(size_t k=0;k<oldPose.size();k++){
   auto t=g::mat(XMMatrixTranspose(XMLoadFloat4x4(&oldPose[k])));
   memcpy(ptr+joints+(oldPose.size()+k)*48,&t,48);}
  oldPose=scene->matrices;
  if (!scene->lights.empty())
    memcpy(ptr + lights, scene->lights.data(),
           scene->lights.size() * sizeof(g::Light));
  for (int pass = 0; pass < 2; pass++) {
    auto &t = lists[pass].transforms;
    if (!t.empty())
      memcpy(ptr + instances[pass], t.data(),
             t.size() * sizeof(g::GPUInstance));
  }
  slot.upload->Unmap(0, nullptr);
  auto addr = slot.upload->GetGPUVirtualAddress();g::require(addr%256==0,"CBV alignment");
  cmd->EndQuery(timestamps.Get(), D3D12_QUERY_TYPE_TIMESTAMP, n * 9);
  int i = swap7 ? swap7->GetCurrentBackBufferIndex() : 0;
  auto target = color[i].Get();
  cmd->SetGraphicsRootSignature(root.Get());
  cmd->SetGraphicsRootConstantBufferView(0, addr);
  cmd->IASetPrimitiveTopology(D3D_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
  cmd->IASetVertexBuffers(0, 1, &view);
  ID3D12DescriptorHeap *heaps[] = {srv.Get()};
  cmd->SetDescriptorHeaps(1, heaps);
  cmd->SetGraphicsRootDescriptorTable(
      1, srv->GetGPUDescriptorHandleForHeapStart());
  cmd->SetGraphicsRootShaderResourceView(2, addr + joints);
  lightAddress=addr+lights;cmd->SetGraphicsRootShaderResourceView(4, lightAddress);
  cmd->IASetIndexBuffer(&indices);
  auto fieldTable=[&](int index){auto h=srv->GetGPUDescriptorHandleForHeapStart();h.ptr+=(8+index)*dev->GetDescriptorHandleIncrementSize(D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV);cmd->SetGraphicsRootDescriptorTable(6,h);};
 int front=int(serial%2);fieldTable(1-front);
 cmd->SetGraphicsRoot32BitConstant(5,0,0);
 if(!faces.empty()){
 change(localDepth.Get(),readTex,depth);
 auto dsv=cpu(ds.Get(),4);cmd->OMSetRenderTargets(0,nullptr,false,&dsv);
 cmd->SetPipelineState(localCast.Get());
 for(auto& [face,q]:faces){
 int x=face%6*tile,y=face/6*tile;
 D3D12_RECT rect{x,y,x+tile,y+tile};
 D3D12_VIEWPORT v{float(x),float(y),float(tile),float(tile),0,1};
 cmd->RSSetViewports(1,&v);cmd->RSSetScissorRects(1,&rect);
 cmd->ClearDepthStencilView(dsv,D3D12_CLEAR_FLAG_DEPTH,1,0,1,&rect);
 cmd->SetGraphicsRoot32BitConstant(5,face,0);
 for(auto& batch:q.draws)if(!batch.blend){
 cmd->SetGraphicsRootShaderResourceView(3,addr+instances[1]+sizeof(g::GPUInstance)*batch.start);
 cmd->DrawIndexedInstanced(batch.count,batch.instances,batch.first,0,0);
 slot.sample.draws++;slot.sample.instances+=batch.instances;}}
 change(localDepth.Get(),depth,readTex);}
  for(int mode=3;mode>=0;--mode){
    if(mode==3&&(!refresh||frame.weather[0].x==0))continue;
    if(!mode)cmd->EndQuery(timestamps.Get(),D3D12_QUERY_TYPE_TIMESTAMP,n*9+5);
    if(!mode&&frame.weather[0].x>0&&frame.extra.z>0){
     auto field=fields[front].Get();change(field,readTex,render);
     D3D12_VIEWPORT v{0,0,512,512,0,1};D3D12_RECT rect{0,0,512,512};
     cmd->RSSetViewports(1,&v);cmd->RSSetScissorRects(1,&rect);
     auto h=cpu(rt.Get(),20+front);cmd->OMSetRenderTargets(1,&h,false,nullptr);
     cmd->SetPipelineState(fieldPSO.Get());cmd->DrawInstanced(3,1,0,0);
     change(field,render,readTex);fieldTable(front);}
    
    if(mode==2&&frame.shadows.y<=0)continue;
    if(mode>0&&mode!=3&&frame.shadows.x<=0)continue;
    int pass=mode?1:0;
 if(!pass)cmd->EndQuery(timestamps.Get(), D3D12_QUERY_TYPE_TIMESTAMP,n*9+1);
    int w = pass ? S : W, h = pass ? S : H;
    D3D12_VIEWPORT v{0, 0, float(w), float(h), 0, 1};
    D3D12_RECT rect{0, 0, w, h};
    cmd->RSSetViewports(1, &v);
    cmd->RSSetScissorRects(1, &rect);
    auto a = cpu(rt.Get(), hdr?2:i), b = cpu(ds.Get(), mode);
    auto shadowTex=mode==3?roof.Get():mode==2?nearDepth.Get():shadow.Get();
    if(pass)change(shadowTex,readTex,depth);
    else {

      change(target, D3D12_RESOURCE_STATE_COMMON, render);
      if(hdr)change(targets[0].Get(),readTex,render);
      auto sky = &frame.sky.x;
      cmd->ClearRenderTargetView(a, sky, 0, nullptr);
    }
    cmd->ClearDepthStencilView(b, D3D12_CLEAR_FLAG_DEPTH, 1, 0, 0, nullptr);
    cmd->OMSetRenderTargets(pass ? 0 : 1, pass ? nullptr : &a, false, &b);
    bool alphaBound=false;
    if(!pass&&hdr){
      cmd->OMSetRenderTargets(0,nullptr,false,&b);
      cmd->SetPipelineState(preDepth.Get());
      for(auto &batch:lists[0].draws){
       if(batch.blend)continue;
       cmd->SetGraphicsRootShaderResourceView(3,addr+instances[0]+sizeof(g::GPUInstance)*batch.start);
       cmd->DrawIndexedInstanced(batch.count,batch.instances,batch.first,0,0);
       slot.sample.draws++;
      }
      D3D12_CPU_DESCRIPTOR_HANDLE mrt[]={a,cpu(rt.Get(),7),cpu(rt.Get(),8)};
      for(int j=5;j<7;j++){change(targets[j].Get(),readTex,render);cmd->ClearRenderTargetView(mrt[j-4],&frame.sky.x,0,nullptr);}
      cmd->OMSetRenderTargets(3,mrt,false,&b);}
    cmd->SetPipelineState(pass ? (mode==3?roofCast.Get():mode==2?nearCast.Get():cast7.Get()) : hdr?high.Get():lit.Get());
    for (auto &batch : lists[pass].draws) {
      if (batch.blend) {
        if (pass)
          continue;
        if(!alphaBound){cmd->OMSetRenderTargets(1,&a,false,&b);cmd->SetPipelineState(hdr?alphaHigh.Get():blend.Get());alphaBound=true;}
      }
      cmd->SetGraphicsRootShaderResourceView(
          3, addr + instances[pass] + sizeof(g::GPUInstance) * batch.start);
      cmd->DrawIndexedInstanced(batch.count, batch.instances, batch.first, 0,
                                0);
      slot.sample.draws++;if(!pass)slot.sample.triangles+=batch.count/3*batch.instances;
      slot.sample.instances += batch.instances;
    }
    if(!pass&&hdr){
     cmd->OMSetRenderTargets(1,&a,false,&b);
     for(int j=5;j<7;j++)change(targets[j].Get(),render,readTex);}
    if(!pass)cmd->EndQuery(timestamps.Get(),D3D12_QUERY_TYPE_TIMESTAMP,n*9+6);
    if(!pass&&hdr&&frame.fireInfo.y>0){
     cmd->SetPipelineState(flames.Get());cmd->DrawInstanced(6,UINT(frame.fireInfo.y),0,0);slot.sample.draws++;
     if(frame.fireInfo.z>0){cmd->SetPipelineState(cinders.Get());cmd->DrawInstanced(6,8*UINT(frame.fireInfo.y),0,0);slot.sample.draws++;}
    }
    if(!pass&&hdr&&frame.weather[0].w>0){
     cmd->SetPipelineState(drops.Get());cmd->DrawInstanced(6,UINT(frame.weather[0].w),0,0);slot.sample.draws++;
    }
    if(pass)change(shadowTex,depth,readTex);
  }
  slot.sample.culled=unsigned(scene->geometry.instances.size()-lists[0].transforms.size());
 cmd->EndQuery(timestamps.Get(), D3D12_QUERY_TYPE_TIMESTAMP,n*9+2);
 if(hdr)composite(addr,i);else for(int j:{7,3,8})cmd->EndQuery(timestamps.Get(), D3D12_QUERY_TYPE_TIMESTAMP,n*9+j);
  UINT pitch = (4 * W + 255) & ~255;
  if (shot) {
    change(target, render, copyOut);
    D3D12_TEXTURE_COPY_LOCATION a{}, b{};
    a.pResource = target;
    b.pResource = readback.Get();
    b.Type = D3D12_TEXTURE_COPY_TYPE_PLACED_FOOTPRINT;
    b.PlacedFootprint.Footprint = {rgba, UINT(W), UINT(H), 1, pitch};
    cmd->CopyTextureRegion(&b, 0, 0, 0, &a, nullptr);
    change(target, copyOut, D3D12_RESOURCE_STATE_COMMON);
  } else
    change(target, render, D3D12_RESOURCE_STATE_COMMON);
  cmd->EndQuery(timestamps.Get(), D3D12_QUERY_TYPE_TIMESTAMP, n * 9 + 4);
  cmd->ResolveQueryData(timestamps.Get(), D3D12_QUERY_TYPE_TIMESTAMP, n * 9, 9,
                        times.Get(), n * 72);
  slot.done = submit();
  slot.sample.cpuSubmitMs =
      chrono::duration<double, milli>(chrono::steady_clock::now() - start)
          .count();
  if (swap7)
    OK(swap7->Present(1, 0));
  if (deterministic || shot)
    retire();
  if (shot) {
    unsigned char *p;
    OK(readback->Map(0, nullptr, (void **)&p));
    vector<unsigned char> pixels(W * H * 4);
    for (int y = 0; y < H; y++)
      memcpy(pixels.data() + y * W * 4, p + y * pitch, W * 4);
    readback->Unmap(0, nullptr);
    for (size_t j = 0; j < pixels.size(); j += 4)
      std::swap(pixels[j], pixels[j + 2]);
    BITMAPFILEHEADER f{0x4d42, DWORD(54 + pixels.size()), 0, 0, 54};
    BITMAPINFOHEADER h{40, W, -H, 1, 32, BI_RGB};
    ofstream out(shot, ios::binary);
    out.write((char *)&f, 14);
    out.write((char *)&h, 40);
    out.write((char *)pixels.data(), pixels.size());
    if (!out)
      throw runtime_error("Capture failed");
  }
}
} // namespace native71
