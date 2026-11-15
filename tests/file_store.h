#pragma once
#include <map>
#include <set>
#include <string>
#include <vector>
#include <cstring>
#include <algorithm>
struct MemoryFiles {
  std::map<std::string,std::vector<uint8_t>> files;
  std::set<std::string> folders={"/"};
  bool present=true, mounted=false;
  int writesLeft=-1;
  std::string hidden;
  struct File {
    MemoryFiles* store=nullptr;
    std::string name;
    size_t at=0;
    bool writable=false, opened=false;
    File()=default;
    File(MemoryFiles& fs,const std::string& path,bool write):store(&fs),name(path),writable(write),opened(true) {}
    explicit operator bool() const { return opened && store && store->present && store->mounted; }
    bool isDirectory() const { return false; }
    uint32_t size() const { return uint32_t(store->files[name].size()); }
    bool seek(uint32_t offset) { if(*this && (writable || offset<=size())) at=offset; return false; }
    uint32_t position() const { return uint32_t(at); }
    size_t read(void* bytes,size_t count) {
      if(!*this || at>size()) return 0;
      count=std::min(count,size_t(size())-at);
      memcpy(bytes,store->files[name].data()+at,count); at+=count; return count;
    }
    size_t write(const uint8_t* bytes,size_t count) {
      if(!*this || !writable || store->writesLeft==0) return 0;
      if(store->writesLeft>0) --store->writesLeft;
      auto& data=store->files[name];
      if(at+count>data.size()) data.resize(at+count);
      memcpy(data.data()+at,bytes,count); at+=count; return count;
    }
    void flush() {}
    void close() { opened=false; }
  };
  bool mount() { return mounted=present; }
  void unmount() { mounted=false; }
  bool exists(const char* path) const { return present && mounted && hidden!=path && (files.count(path) || folders.count(path)); }
  bool mkdir(const char* path) {
    std::string name(path),parent=name.substr(0,name.find_last_of('/'));
    if(parent.empty()) parent="/";
    if(!present || !mounted || files.count(name) || !folders.count(parent)) return false;
    folders.insert(name); return true;
  }
  File open(const char* path,const char* mode) {
    if(!present || !mounted || folders.count(path)) return File();
    bool write=mode[0]=='w';
    if(write) {
      std::string name(path),parent=name.substr(0,name.find_last_of('/'));
      if(!folders.count(parent) || (strchr(mode,'x') && files.count(path))) return File();
      files[path].clear();
    } else if(!files.count(path)) return File();
    return File(*this,path,write);
  }
};
