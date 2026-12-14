#pragma once
#include "Asset.hpp"
#include <unordered_map>
#include <string_view>

namespace g {
// Deduplicate the decoded bytes, including every mip. Keep existing indices
// stable for legacy surface recipes. Store indices rather than vector pointers.
class LayerPool {
  Bytes& bytes;
  size_t stride;
  std::unordered_multimap<size_t,int> slots;
  static size_t key(const uint8_t* src,size_t n) {
    return std::hash<std::string_view>{}({reinterpret_cast<const char*>(src),n});
  }
public:
  LayerPool(Bytes& data,int count):bytes(data),stride(count>0?data.size()/count:0){
    require(stride&&stride*count==data.size(),"Invalid texture array");
    for(int i=0;i<count;i++)slots.emplace(key(data.data()+i*stride,stride),i);
  }
  std::vector<int> merge(const Bytes& incoming,int count){
    require(&incoming!=&bytes&&count>0&&stride*count==incoming.size(),"Invalid layer layout");
    std::vector<int> result;
    for(int i=0;i<count;++i){
      auto p=incoming.data()+i*stride;
      size_t h=key(p,stride);
      auto [it,end]=slots.equal_range(h);
      int target=-1;
      for(;it!=end;++it){
        if(!memcmp(bytes.data()+stride*it->second,p,stride)){target=it->second;break;}
      }
      if(target<0){
        target=int(bytes.size()/stride);
        require(target<2048&&bytes.size()+stride<=1073741824,"Combined texture budget");
        bytes.insert(bytes.end(),p,p+stride);
        slots.emplace(h,target);
      }
      result.push_back(target);
    }
    return result;
  }
  int size() const{return int(bytes.size()/stride);}
};
}
