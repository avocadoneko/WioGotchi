#include "../tests/canvas.h"
#include "souvenir_concept.h"
#include <cassert>
using namespace gopher;
int main() {
  Model model; model.begin(clockTimestamp(2026,11,17,12,30),1234,1);
  model.settings.configured=1; model.pet.stage=Stage::Baby;
  model.pet.born=model.now-Day; model.pet.food=model.pet.joy=8000;
  Ui ui; ui.frame=16; Social social; Activity activity;
  souvenir_concept::Collection collection;
  model.souvenirs=collection;
  Pet pet=model.pet; uint32_t random=model.randomState;
  for(unsigned kind=0;kind<souvenir_concept::Count;++kind) for(unsigned y=0;y<16;++y) {
    const char* row=souvenir_concept::row(kind,y); assert(strlen(row)<=16);
    for(unsigned x=0;row[x];++x) assert(row[x]==' ' || souvenir_concept::color(row[x]));
  }
  for(unsigned page=0;page<4;++page) {
    Canvas canvas; Ui view=ui; view.souvenirItem=8; view.souvenirSlot=2;
    if(page==0) { view.foundItem=8; view.foundCount=1; view.foundAt=1280; }
    if(page==1) view.page=Page::Souvenirs;
    if(page==2) view.page=Page::SouvenirSlot;
    render(canvas,model,view,social,activity,1280);
    canvas.save(("build/souvenirs/"+std::to_string(page)+".ppm").c_str());
  }
  assert(model.randomState==random && !memcmp(&model.pet,&pet,sizeof(pet)));
}
