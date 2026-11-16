#include "canvas.h"
#include "../Gopher/Render.h"
#include <cassert>
using namespace gopher;
struct FloorCanvas:Canvas {
  void bounds(int x,int y,int w,int h) { assert(x>=0 && y>=0 && x+w<=320 && y+h<=240); }
  void drawPixel(int x,int y,uint16_t color) { bounds(x,y,1,1); Canvas::drawPixel(x,y,color); }
  void fillRect(int x,int y,int w,int h,uint16_t color) { bounds(x,y,w,h); Canvas::fillRect(x,y,w,h,color); }
  void fillRoundRect(int x,int y,int w,int h,int r,uint16_t color) {
    bounds(x,y,w,h); Canvas::fillRoundRect(x,y,w,h,r,color);
  }
};
int main(int argc,char** argv) {
  std::string root=argc>1 ? argv[1] : "build/gopher";
  Canvas canvas; Model m; m.begin(20000*Day+12*Hour,1234,1); m.settings.configured=1;
  assert(Canvas::displayColor(Paper)!=White && Canvas::displayColor(Panel)!=White);
  assert(Canvas::displayColor(Panel)!=Canvas::displayColor(Paper));
  assert(Canvas::displayColor(Selected)!=Canvas::displayColor(Panel));
  m.pet.stage=Stage::Baby; m.pet.born=m.now-2*Day;
  m.pet.food=m.pet.joy=8000;
  Ui ui; ui.frame=50; Social social; Activity activity;
  for(unsigned row=0;row<PreviewForms;++row) for(unsigned pose=0;pose<4;++pose) {
    canvas.fillRect(0,0,320,240,Paper);
    gopherArt(canvas,85,20,3,previewStage(row),previewForm(row),0,0,false,false,false,false,int(pose));
    const char* name=previewName(row);
    text(canvas,name,(320-textWidth(name))/2,195);
    canvas.save((root+"-sprite-"+std::to_string(row)+"-"+std::to_string(pose)+".ppm").c_str());
  }
  for(const auto& sprite:gopherSprites) for(unsigned i=0;i<sprite.count;++i) {
    unsigned at=sprite.runs[i*2],packed=sprite.runs[i*2+1];
    assert(at<2500 && (packed&31)<=16 && (packed>>5)>0 && at%50+(packed>>5)<=50);
  }
  render(canvas,m,ui,social,activity,1000); canvas.save((root+"-room.ppm").c_str());
  for(unsigned i=0;i<8;++i) {
    m.pet.stage=Stage::Adult; m.pet.form=Form(i);
    render(canvas,m,ui,social,activity,1000); canvas.save((root+"-form-"+std::to_string(i)+".ppm").c_str());
  }
  m.pet.form=Form::Dere; ui.page=Page::Status;
  render(canvas,m,ui,social,activity,1000); canvas.save((root+"-status.ppm").c_str());
  Canvas roomCanvas; Ui roomUi=ui; roomUi.home();
  render(roomCanvas,m,roomUi,social,activity,1000);
  // Opening status must preserve every pixel below its upper-half overlay.
  for(int y=120;y<240;++y) for(int x=0;x<320;++x) assert(canvas.pixels[y][x]==roomCanvas.pixels[y][x]);
  ui.openMenu(MenuTab::Care); ui.cursor=3;
  render(canvas,m,ui,social,activity,1000); canvas.save((root+"-menu.ppm").c_str());
  ui.key(Key::Middle,m,social,activity,1000); ui.cursor=3;
  render(canvas,m,ui,social,activity,1000); canvas.save((root+"-menu-more.ppm").c_str());
  ui.cursor=int(menuCount(m,ui.menu))-1;
  render(canvas,m,ui,social,activity,1000); canvas.save((root+"-menu-credits.ppm").c_str());
  ui.page=Page::Credits;
  for(unsigned i=0;i<CreditsPages;++i) {
    ui.cursor=int(i); render(canvas,m,ui,social,activity,1000);
    canvas.save((root+"-credits-"+std::to_string(i)+".ppm").c_str());
  }
  ui.openName(m);
  render(canvas,m,ui,social,activity,1000); canvas.save((root+"-name.ppm").c_str());
  m.settings.configured=0;
  render(canvas,m,ui,social,activity,1000); canvas.save((root+"-name-setup.ppm").c_str());
  m.settings.configured=1; ui.page=Page::Settings;
  render(canvas,m,ui,social,activity,1000); canvas.save((root+"-settings.ppm").c_str());
  ui.page=Page::Prologue;
  for(unsigned i=0;i<3;++i) {
    ui.prologue=i; render(canvas,m,ui,social,activity,1000); canvas.save((root+"-prologue-"+std::to_string(i)+".ppm").c_str());
  }
  ui.page=Page::SleepPromise;
  render(canvas,m,ui,social,activity,1000); canvas.save((root+"-promise.ppm").c_str());
  m.pet.stage=Stage::Baby; ui.page=Page::Activity;
  activity.start(Round::Snack,0);
  render(canvas,m,ui,social,activity,1000); canvas.save((root+"-snack.ppm").c_str());
  activity.start(Round::Pet,0);
  render(canvas,m,ui,social,activity,1000); canvas.save((root+"-petting.ppm").c_str());
  activity.start(Round::Feed,0);
  render(canvas,m,ui,social,activity,1000); canvas.save((root+"-meal.ppm").c_str());
  activity=Activity();
  ui.page=Page::Home; m.now=20000*Day+23*Hour;
  render(canvas,m,ui,social,activity,1000); canvas.save((root+"-night.ppm").c_str());
  m.now=20000*Day+12*Hour; m.pet.bugs=3; ui.page=Page::Activity;
  activity.start(Round::Debug,0);
  render(canvas,m,ui,social,activity,1000); canvas.save((root+"-debug.ppm").c_str());
  activity.start(Round::Balance,0); activity.balance.seconds=8; activity.balance.angle=0.2;
  render(canvas,m,ui,social,activity,1000); canvas.save((root+"-balance.ppm").c_str());
  activity=Activity(); m.pet.bugs=0; ui.page=Page::Visit;
  social.phase=VisitPhase::Visiting; social.peer.id=2; strcpy(social.peer.name,"friend");
  social.peer.form=Form::Maru; social.peer.stage=Stage::Adult; social.peer.color=2;
  render(canvas,m,ui,social,activity,1000); canvas.save((root+"-visit.ppm").c_str());
  social.phase=VisitPhase::Idle; m.die(Cause::Age); ui.page=Page::Memories;
  render(canvas,m,ui,social,activity,1000); canvas.save((root+"-memory.ppm").c_str());
  ui.home(); render(canvas,m,ui,social,activity,1000); canvas.save((root+"-angel.ppm").c_str());
  ui.openMenu(MenuTab::Other); ui.cursor=4;
  render(canvas,m,ui,social,activity,1000); canvas.save((root+"-menu-farewell.ppm").c_str());
  ui.openSleep(m); render(canvas,m,ui,social,activity,1000); canvas.save((root+"-sleep-setting.ppm").c_str());
  ui.openSleep(m,true); ui.key(Key::Confirm,m,social,activity,1000);
  assert(ui.page==Page::Home && m.pet.stage==Stage::Egg && m.pet.eggFound);
  render(canvas,m,ui,social,activity,1000); canvas.save((root+"-next-egg.ppm").c_str());
  for(unsigned i=0;i<6;++i) {
    m.pet.stage=Stage::Baby; m.pet.color=i; ui.home();
    render(canvas,m,ui,social,activity,1000); canvas.save((root+"-color-"+std::to_string(i)+".ppm").c_str());
  }
  m.pet.color=0;
  for(unsigned count:{1u,6u,26u,48u,432u,65535u}) {
    m.pet.poop=uint16_t(count);
    for(unsigned cycle=0;cycle<16;++cycle) {
      Model sample=m; sample.pet.lastCare[unsigned(Care::Clean)]=cycle*Minute;
      FloorCanvas floor; SceneCanvas<FloorCanvas> scene(floor); floorPoop(scene,sample);
      assert(sample.randomState==m.randomState);
    }
    render(canvas,m,ui,social,activity,1000);
    canvas.save((root+"-poop-"+std::to_string(count)+".ppm").c_str());
  }
  m.pet.poop=6; m.pet.lastCare[unsigned(Care::Clean)]=m.now;
  render(canvas,m,ui,social,activity,1000); canvas.save((root+"-poop-next.ppm").c_str());
  m.pet.poop=0; ui.page=Page::Activity; activity.start(Round::Clean,0);
  render(canvas,m,ui,social,activity,1000); canvas.save((root+"-clean.ppm").c_str());
  activity=Activity(); ui.home();
  m.pet.stage=Stage::Adult; m.pet.form=Form::Osha; m.pet.poop=48;
  render(canvas,m,ui,social,activity,1000); canvas.save((root+"-poop-adult.ppm").c_str());
  m.now=m.now/Day*Day+23*Hour;
  render(canvas,m,ui,social,activity,1000); canvas.save((root+"-poop-night.ppm").c_str());
  m=Model(); m.begin(20000*Day+12*Hour,1234,1); m.settings.configured=1;
  m.pet.stage=Stage::Baby; m.pet.born=m.now; ui.page=Page::Status;
  render(canvas,m,ui,social,activity,1000); canvas.save((root+"-newborn.ppm").c_str());
}
