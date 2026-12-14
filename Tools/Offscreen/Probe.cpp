#define NOMINMAX
#include "../../Engine/Renderer/D3D12/Device.hpp"
#include <d3d12sdklayers.h>
using namespace native71;
struct Shot{const char* name;g::V eye,target;};
static Shot poses[]={
 {"Overview",{0,47.3176f,-30.9859f},{0,-1,-3.09f}},
 {"Gameplay",{0,30.376f,-21.51f},{0,-1,-1.9f}},
 {"Character",{-9.35f,7.475f,.41f},{0,.65f,-6}},
 {"Cart",{-15,9,-9},{-9.9f,-.3f,0}},
 {"Ground",{1,4,-3},{1,-2.5f,.5f}},
 {"Lantern",{-9,10,-4},{-15.58f,8.75f,.59f}},
 {"Gate",{0,20,-49},{0,1,-32}},
 {"Stairs",{4,15,0},{4,0,13}},
 {"Wick",{-13.18f,9.52f,-.79f},{-15.61f,9.31f,.53f}},
 {"Row",{2,13,-7},{-15.6f,9,-7}},
 {"Pool",{6,10,-7},{12,-2,-1}},
 {"Bridge",{0,12,-55},{0,-2,-43}},
 {"Canal",{62,33,27},{62,0,49}},
 {"Water",{49,3,44},{47,-1.7f,49}},
 {"Oak",{75,5,45},{77,1.4f,49}},
 {"Island",{47,8,43},{53,0,49}}
};
void camera(g::Scene& s,int i,float aspect){
 auto& f=s.frame;auto a=poses[i];f.eye={a.eye.x,a.eye.y,a.eye.z,1};
 f.vp=g::mat(XMMatrixLookAtLH(XMLoadFloat3(&a.eye),XMLoadFloat3(&a.target),XMVectorSet(0,1,0,0))*XMMatrixPerspectiveFovLH(.645f,aspect,.2f,155));}
#include "Measure.hpp"
#include "Performance73.hpp"
#include "Visual73.hpp"
#include "Weather.hpp"
#include "Fire.hpp"
void audit(g::Scene& s,filesystem::path dir){
 if(s.docs.empty())return;
 ofstream out(dir/"Clips.csv");out<<"asset,clip,samples,invalid,minScale,maxScale,maxStep,maxDegrees,maxRadius,minY,maxY,staticAttachmentError\n";
 for(auto& [key,doc]:s.docs){
 auto& l=doc.lib;
 for(auto& [name,c]:l.clips){
 int fail=0;float low=FLT_MAX,high=0,motion=0,angle=0,radius=0,bottom=FLT_MAX,top=-FLT_MAX,error=0;
 int count=max(32,int(ceil(c.duration*60)));g::Pose prev;vector<g::M> last;
 vector<bool> translated(l.rig.rest.size());for(auto& t:c.tracks)if(t.path=="translation")translated[t.node]=true;
 for(int k=0;k<=count;k++){
 g::Pose p;c.sample(l.rig.rest,c.duration*k/count,p);auto w=l.rig.world(p);
 for(int j:l.rig.order){auto& a=p[j];float sq=XMVectorGetX(XMVector4LengthSq(XMLoadFloat4(&a.q)));
 if(!g::finite(a.t)||!g::finite(a.s)||!isfinite(sq)||abs(sq-1)>.0001f)fail++;
 for(float scale:{a.s.x,a.s.y,a.s.z}){low=min(low,abs(scale));high=max(high,abs(scale));}
 if(!translated[j])error=max(error,g::len(g::operator-(a.t,l.rig.rest[j].t)));
 for(auto& row:w[j].m)for(float x:row)if(!isfinite(x))fail++;
 if(k){auto v=XMVectorSubtract(XMLoadFloat4x4(&last[j]).r[3],XMLoadFloat4x4(&w[j]).r[3]);motion=max(motion,XMVectorGetX(XMVector3Length(v)));
 float d=abs(XMVectorGetX(XMQuaternionDot(XMLoadFloat4(&prev[j].q),XMLoadFloat4(&a.q))));angle=max(angle,XMConvertToDegrees(2*acosf(min(d,1.f))));}}
 for(auto& part:doc.parts){auto b=s.geometry.meshes[part.mesh].bounds;g::V points[8];b.GetCorners(points);for(auto pt:points){
 auto v=g::vec(XMVector3TransformCoord(XMLoadFloat3(&pt),XMLoadFloat4x4(&w.at(part.node))));if(!g::finite(v))fail++;bottom=min(bottom,v.y);top=max(top,v.y);radius=max(radius,g::len(v));}}
 last=move(w);prev=move(p);
 }
 out<<key<<","<<name<<","<<count+1<<","<<fail<<","<<low<<","<<high<<","<<motion<<","<<angle<<","<<radius<<","<<bottom<<","<<top<<","<<error<<endl;
 g::require(!fail&&error<.0001f,"Invalid pose");}}
}
int readMessages(ID3D12InfoQueue* info,ofstream& log){
 if(!info)return 0;int errors=0;
 for(UINT64 i=0;i<info->GetNumStoredMessagesAllowedByRetrievalFilter();i++){
 SIZE_T n=0;info->GetMessage(i,nullptr,&n);vector<char> data(n);auto m=(D3D12_MESSAGE*)data.data();
 if(SUCCEEDED(info->GetMessage(i,m,&n))){if(m->Severity<=D3D12_MESSAGE_SEVERITY_ERROR)errors++;
 if(i<80)log<<m->Severity<<" "<<m->ID<<" "<<m->pDescription<<endl;}}
 info->ClearStoredMessages();return errors;}
extern "C" __declspec(dllexport) int probe(int width,int height,int debug,const char* folder,const char* sceneFile,int count){
 filesystem::path dir(folder);filesystem::create_directories(dir);ofstream log(dir/"device.log");
 ComPtr<ID3D12InfoQueue> info;ComPtr<ID3D12DebugDevice> dd;
 try{
 ComPtr<ID3D12Debug1> layer;
 if(debug&&SUCCEEDED(D3D12GetDebugInterface(IID_PPV_ARGS(&layer)))){
 layer->EnableDebugLayer();layer->SetEnableGPUBasedValidation(TRUE);log<<"D3D12 debug and GPU validation enabled"<<endl;
 }else log<<"Debug unavailable or disabled"<<endl;
 int errors=0;
 {
 g::Scene scene;scene.load(sceneFile);audit(scene,dir);
 Device gpu;gpu.init(nullptr,width,height,scene,"Shaders/World.hlsl");
 auto d=gpu.native();if(debug)d->QueryInterface(IID_PPV_ARGS(&dd));d->QueryInterface(IID_PPV_ARGS(&info));auto luid=d->GetAdapterLuid();
 ComPtr<IDXGIFactory4> factory;CreateDXGIFactory2(0,IID_PPV_ARGS(&factory));ComPtr<IDXGIAdapter3> adapter;factory->EnumAdapterByLuid(luid,IID_PPV_ARGS(&adapter));DXGI_ADAPTER_DESC1 desc{};adapter->GetDesc1(&desc);
 log<<filesystem::path(desc.Description).string()<<" "<<width<<"x"<<height<<endl;
 for(int k=0;k<8;k++){scene.update(1./60,0,1,k>3,float(width)/height);gpu.draw();}
 gpu.drain();
 scene.motor.p={0,-2.46f,-6};scene.heading=0;scene.animator={};scene.animator.tick(scene.geometry.library,"idle",0);scene.update(0,0,0,false,float(width)/height);
 if(count==-18){
  scene.motor.p={-49,20.1f,-8};
  scene.update(0,0,0,false,16.f/9);
  for(auto a: {Shot{"Lashings",{-60,34,-23},{-60,20,-12}},Shot{"Fibre",{-54,23,-18},{-55,20.45f,-14.5f}}}){
   scene.frame.eye={a.eye.x,a.eye.y,a.eye.z,1};
   scene.frame.vp=g::mat(XMMatrixLookAtLH(XMLoadFloat3(&a.eye),XMLoadFloat3(&a.target),XMVectorSet(0,1,0,0))*XMMatrixPerspectiveFovLH(.645f,16.f/9,.2f,155));
   for(int k=0;k<16;k++)gpu.draw();
   gpu.draw(true,(dir/(string(a.name)+".bmp")).string().c_str());
  }
 }
 if(count==-17){
  Meter m(dir,adapter.Get());
  scene.motor.p={62,0,41};
  for(int run=1;run<=3;++run){
   auto name="Canal"+to_string(run);
   for(int k=-64;k<1000;k++){
    auto start=chrono::steady_clock::now();
    int index=12+max(0,k)/250;
    scene.weather.t=(k+64)/60.f;
    scene.update(0,0,0,false,16.f/9);
    camera(scene,index,16.f/9);
    if(k<0)gpu.draw(true);else m.sample(scene,gpu,name,k,index,start);
   }
   m.out.flush();
  }
 }
 if(count==-15||count==-16){
  scene.motor.p={62,0,41};
  for(int index=12;index<16;index++){
   auto a=poses[index];
   if(count==-16&&string(a.name)!="Water")continue;
   for(int k=-16;k<(count==-16?96:1);k++){
    scene.weather.t=(k+16)/24.f;scene.update(0,0,0,false,16.f/9);
    scene.frame.eye={a.eye.x,a.eye.y,a.eye.z,1};
    scene.frame.vp=g::mat(XMMatrixLookAtLH(XMLoadFloat3(&a.eye),XMLoadFloat3(&a.target),XMVectorSet(0,1,0,0))*XMMatrixPerspectiveFovLH(.645f,16.f/9,.2f,155));
    auto stem=string(a.name)+(count==-16?"_"+to_string(k+1000):"");
    if(k<0)gpu.draw();else gpu.draw(true,(dir/(stem+".bmp")).string().c_str());
   }
  }
 }
 if(count==-13||count==-14)visuals(scene,gpu,dir,count==-14);
 if(count==-11||count==-12){Meter m(dir,adapter.Get());perf73(scene,gpu,m,count);}
 if(count==-10){
 scene.weather.t=0;scene.weather.select(L"05_Thunderstorm",true);scene.update(0,0,0,false,16.f/9);
 scene.weather.bolt.flash=1.5f;scene.weather.tick(scene,0);scene.frame.eye={0,15,0,1};
 scene.frame.vp=g::mat(XMMatrixLookToLH(XMVectorSet(0,15,0,1),XMVectorSet(0,.35,1,0),XMVectorSet(0,1,0,0))*XMMatrixPerspectiveFovLH(.97f,16.f/9,.2f,155));
 gpu.draw(true,(dir/"Sky.bmp").string().c_str());}
 if(count==-9){
 scene.weather.t=0;scene.weather.select(L"12_Snowpack",true);scene.weather.wet.value=.76f;scene.update(0,0,0,false,16.f/9);camera(scene,1,16.f/9);
 for(int j=1;j<=4;j++){scene.frame.extra.w=float(j);for(int k=0;k<10;k++)gpu.draw();gpu.draw(true,(dir/("Field"+to_string(j)+".bmp")).string().c_str());}}
 if(count==-8){
 scene.weather.t=0;scene.weather.select(L"06_AfterRain",true);scene.update(0,0,0,false,16.f/9);auto opts=scene.frame.renderOpts;
 for(int k=0;k<2;k++){camera(scene,10,16.f/9);scene.frame.renderOpts.x=k?opts.x:0;for(int j=0;j<12;j++)gpu.draw();
 gpu.draw(true,(dir/(k?"Reflected.bmp":"Fallback.bmp")).string().c_str());}}
 if(count==-7){
 for(int mode=0;mode<3;mode++){
 scene.frame.aa.x=float(mode);
 for(int k=0;k<18;k++){camera(scene,1,float(width)/height);if(k==17)gpu.draw(true,(dir/("Mode"+to_string(mode)+".bmp")).string().c_str());else gpu.draw();}
 }}
 if(count<=-3&&count>=-6){Meter m(dir,adapter.Get());fireSuite(scene,gpu,m,dir,count);}
 if(count==-2){Meter m(dir,adapter.Get());weatherSuite(scene,gpu,m,dir);}
 if(count==-1){Meter m(dir,adapter.Get());benchmark(scene,gpu,m);}
 if(count>11)throw runtime_error("invalid camera");
 for(int i=0;i<count;i++){
 camera(scene,i,float(width)/height);
 auto file=(dir/(string(poses[i].name)+".bmp")).string();gpu.draw(true,file.c_str());
 auto p=gpu.lastCompleted;log<<poses[i].name<<" frame="<<p.frame<<" cpu="<<p.cpuSubmitMs<<" gpu="<<p.gpuMs<<" draws="<<p.draws<<" instances="<<p.instances<<endl;
 }
 gpu.drain();errors+=readMessages(info.Get(),log);
 }
 if(dd)dd->ReportLiveDeviceObjects(D3D12_RLDO_FLAGS(D3D12_RLDO_DETAIL|D3D12_RLDO_IGNORE_INTERNAL));
 errors+=readMessages(info.Get(),log);log<<"errors="<<errors<<endl;return errors;
 }catch(winrt::hresult_error& e){log<<winrt::to_string(e.message())<<endl;}catch(exception&e){log<<e.what()<<endl;}readMessages(info.Get(),log);return -1;}
