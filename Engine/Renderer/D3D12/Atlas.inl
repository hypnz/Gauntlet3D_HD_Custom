// Inside Device::draw. Keep cached texels paired with their exact projection.
int localCount=clamp(int(frame.quality.x),0,min(5,int(scene->lights.size())));
frame.quality.x=float(localCount);
int updates=clamp(int(frame.quality.y),0,localCount);
frame.extra.x=float(tile);
vector<pair<int,g::Queue>> faces;
if(localCount){
 for(int i=0;i<localCount;i++){
 const auto& l=scene->lights[i];
 auto a=l.positionRange;
 bool spot=l.cone.w>0;
 if(localCount==cachedCount&&((i+localCount-int(serial%localCount))%localCount)>=updates)continue;
 for(int face=0;face<(spot?1:6);face++){
 int id=i*6+face;
 static const g::V dirs[]={{1,0,0},{-1,0,0},{0,1,0},{0,-1,0},{0,0,1},{0,0,-1}};
 auto d=spot?g::V{l.cone.x,l.cone.y,l.cone.z}:dirs[face];
 auto direction=XMLoadFloat3(&d);
 auto up=abs(d.y)>.95?XMVectorSet(0,0,1,0):XMVectorSet(0,1,0,0);
 auto originLight=XMVectorSet(a.x,a.y,a.z,1);
 auto fov=spot?2*acosf(clamp(l.cone.w,.01f,.99f)):XM_PIDIV2;
 auto projection=XMMatrixPerspectiveFovLH(fov,1,.84f,max(1.f,sqrtf(a.w)));
 atlasVP[id]=g::mat(XMMatrixLookToLH(originLight,direction,up)*projection);
 faces.emplace_back(id,g::Queue{});
 auto& q=faces.back().second;
 q.collect(scene->geometry,atlasVP[id],{a.x,a.y,a.z},scene->matrices);
 for(auto& batch:q.draws)batch.start+=unsigned(lists[1].transforms.size());
 lists[1].transforms.insert(lists[1].transforms.end(),q.transforms.begin(),q.transforms.end());
 }}
 for(int i=0;i<30;i++)frame.atlasVP[i]=atlasVP[i];
}
cachedCount=localCount;
