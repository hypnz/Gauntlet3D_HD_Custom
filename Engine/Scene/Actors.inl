// Included by Scene.cpp inside namespace g. Mesh and image data are appended once per document.
void Scene::addActors(const fs::path& path,Obj o){
 if(!o.HasKey(L"objects"))return;
 auto& dst=geometry;
 if(dst.textures.empty()){Asset legacy(surfaces,4);auto b=legacy.payload();dst.textures.assign(b.begin(),b.end());}
 LayerPool pool(dst.textures,layers);
 int offset=int(dst.library.rig.rest.size());for(auto& sk:skins)offset+=int(sk.second.joints.size());
 std::map<std::string,int> ids;
 for(auto entry:arr(o,L"documents")){
 auto def=entry.GetObject();auto id=str(def,L"id");require(!id.empty()&&!docs.contains(id),"Invalid asset identifier");
 Scene source;source.load(path.parent_path()/fs::u8path(str(def,L"scene")),false);
 require(source.size==size&&source.mips==mips&&source.surfaces.empty(),"Use matching glTF array formats");
 auto& geo=source.geometry;auto& doc=docs[id];doc.lib=std::move(geo.library);
 for(auto& [key,clip]:doc.lib.clips)if(clip.duration>0)doc.lib.states[key]=State{{key}};
 doc.skins=std::move(source.skins);
 unsigned vo=unsigned(dst.vertices.size()),io=unsigned(dst.indices.size()),mo=unsigned(dst.meshes.size()),so=unsigned(dst.materials.size());
 dst.vertices.insert(dst.vertices.end(),geo.vertices.begin(),geo.vertices.end());
 for(auto i:geo.indices)dst.indices.push_back(i+vo);
 for(auto m:geo.meshes){m.first+=io;dst.meshes.push_back(m);}
 auto remap=pool.merge(geo.textures,source.layers);
 layers=pool.size();
 for(auto m:geo.materials){
  for(auto x:{&m.maps.x,&m.maps.y,&m.maps.z,&m.maps.w,&m.emission.w})
   if(*x>=0)*x=float(remap.at(size_t(*x)));
  dst.materials.push_back(m);
 }
 for(auto i:geo.instances){i.mesh+=mo;i.material+=so;doc.parts.push_back(i);}
 }
 for(auto entry:arr(o,L"objects")){
 auto def=entry.GetObject();Actor actor;actor.id=str(def,L"id");actor.doc=str(def,L"asset");actor.key=str(def,L"clip");actor.local=transform(def);actor.visible=def.GetNamedBoolean(L"visible",true);actor.speed=real(def,L"speed",1);
 auto parent=str(def,L"parent");if(!parent.empty())actor.parent=ids.at(parent);
 require(!actor.id.empty()&&ids.emplace(actor.id,int(actors.size())).second,"Duplicate actor");
 auto& doc=docs.at(actor.doc);actor.begin=dst.instances.size();
 if(!actor.key.empty())actor.player.tick(doc.lib,actor.key,real(def,L"phase"));
 for(auto part:doc.parts){
 part.node+=offset;if(part.palette>=0)part.palette+=offset;
 if(def.HasKey(L"tint")||def.HasKey(L"alpha")){
 auto m=dst.materials.at(part.material-19);auto t=def.HasKey(L"tint")?xyz(arr(def,L"tint")):V{1,1,1};
 m.base.x*=t.x;m.base.y*=t.y;m.base.z*=t.z;
 if(def.HasKey(L"alpha")){m.factors.w=2;m.base.w=real(def,L"alpha");}
 part.material=19+int(dst.materials.size());dst.materials.push_back(m);}
 dst.instances.push_back(part);}
 offset+=int(doc.lib.rig.rest.size());for(auto& sk:doc.skins)offset+=int(sk.second.joints.size());
 actors.push_back(std::move(actor));}
}
void Scene::tickActors(float dt){
 for(auto& actor:actors){
 auto& doc=docs.at(actor.doc);auto m=actor.local.matrix();actor.active=actor.visible;
 if(actor.parent>=0){auto& parent=actors.at(actor.parent);m=mat(XMLoadFloat4x4(&m)*XMLoadFloat4x4(&parent.world));actor.active&=parent.active;}
 actor.world=m;
 for(size_t i=0;i<doc.parts.size();i++)geometry.instances[actor.begin+i].visible=actor.active&&doc.parts[i].visible;
 if(!actor.key.empty())actor.player.tick(doc.lib,actor.key,dt*actor.speed);
 auto w=doc.lib.rig.world(actor.key.empty()?doc.lib.rig.rest:actor.player.pose);
 for(auto& n:w)matrices.push_back(mat(XMLoadFloat4x4(&n)*XMLoadFloat4x4(&m)));
 for(auto& [node,skin]:doc.skins){auto palette=skin.palette(w,node);matrices.insert(matrices.end(),palette.begin(),palette.end());}
 }
}
