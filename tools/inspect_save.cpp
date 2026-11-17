// Inspect a CRC-checked payload, or prepare a living save at a corrected time.
#include "../Gopher/Model.h"
#include <fstream>
#include <cstdio>
#include <cstdlib>
using namespace gopher;
int main(int argc,char** argv) {
  if(argc!=2 && argc!=4) { fprintf(stderr,"usage: inspect-save payload [timestamp output]\n"); return 2; }
  std::ifstream input(argv[1],std::ios::binary|std::ios::ate);
  if(!input) return 3;
  auto size=input.tellg(); if(size!=std::streampos(sizeof(Model)) && size!=std::streampos(LegacyModelSize)) return 4;
  Model model; input.seekg(0); input.read(reinterpret_cast<char*>(&model),size);
  if(!input || (size==std::streampos(LegacyModelSize) && model.schema>=6) || !model.restoreSave()) return 5;
  if(argc==4) {
    uint32_t target=uint32_t(strtoul(argv[2],nullptr,10));
    if(!model.alive() || !validClock(target) || target<model.now || target-model.now>7200) return 6;
    model.advance(target);
    if(!model.alive() || !model.valid()) return 7;
    std::ofstream output(argv[3],std::ios::binary); output.write(reinterpret_cast<const char*>(&model),sizeof(model));
    if(!output) return 8;
  }
  ClockEditor date; date.begin(model.now);
  printf("{\"schema\":%u,\"clock\":%u,\"date\":\"%04u-%02u-%02u %02u:%02u\",\"generation\":%u,\"stage\":%u,\"alive\":%s,\"form\":%u,\"health\":%d,\"food\":%d,\"joy\":%d,\"memoryCount\":%u,\"friendCount\":%u,\"souvenirCounts\":[",
    model.schema,model.now,date.year,date.month,date.day,date.hour,date.minute,model.generation,unsigned(model.pet.stage),model.alive()?"true":"false",unsigned(model.pet.form),model.pet.health,model.pet.food,model.pet.joy,model.memoryCount,model.friendCount);
  for(unsigned i=0;i<SouvenirCount;++i) printf("%s%u",i?",":"",model.souvenirs.counts[i]);
  printf("],\"souvenirDisplay\":[%u,%u,%u]}\n",model.souvenirs.displayed[0],model.souvenirs.displayed[1],model.souvenirs.displayed[2]);
}
