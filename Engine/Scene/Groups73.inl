// Coalesce identity-space immutable scenery, retaining the supplied mesh data.
static void groupScenery(Geometry& geo){
 std::map<std::array<int,3>,std::vector<unsigned>> groups;
 std::vector<Instance> keep;
 for(auto& i:geo.instances){
  auto& m=geo.meshes.at(i.mesh);auto center=m.bounds.Center;auto mat=i.transform.matrix();
  if(!i.visible||m.moving||i.material>=11||i.lod>=0||i.distance!=FLT_MAX||i.node>=0||
      !XMMatrixIsIdentity(XMLoadFloat4x4(&mat))){keep.push_back(i);continue;}
  auto& indices=groups[{i.material,int(floor(center.x/24)),int(floor(center.z/24))}];
  indices.insert(indices.end(),geo.indices.begin()+m.first,geo.indices.begin()+m.first+m.count);
 }
 for(auto& [key,v]:groups){
  unsigned first=unsigned(geo.indices.size());geo.indices.insert(geo.indices.end(),v.begin(),v.end());
  keep.push_back({geo.mesh(first,unsigned(v.size())),key[0]});
 }
 geo.instances.swap(keep);
}
