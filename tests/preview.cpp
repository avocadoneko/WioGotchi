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
  for(const char* label:{"メニュー","ようす","けってい","もどる","けす","はい","いいえ","↓ ようす","↑ とじる","↑↓ きりかえ  ←→ すがた",
                        "あるひ　いえに　かえると","たまごが　ひとつ　ありました","いまなんじ？",
                        "ねるじかんは？","ねるじかん　を　まもって","けんこうな　まいにちを　おくろう"}) {
    const uint8_t* p=reinterpret_cast<const uint8_t*>(label);
    while(*p) {
      uint32_t cp=nextCodepoint(p); bool found=false;
      for(unsigned i=0;i<glyphCount;++i) found|=glyphs[i].code==cp;
      assert(found);
    }
  }
  Canvas canvas; Model m; m.begin(20000*Day+12*Hour,1234,1); m.settings.configured=1;
  {
    Social social; Activity activity;
    for(unsigned page=0;page<=unsigned(Page::Games);++page) {
      Ui view; view.page=Page(page); view.prologue=1;
      render(canvas,m,view,social,activity,1000);
      bool leftBack=view.hasBack(m,social) && view.backOnLeft();
      if(leftBack) {
        assert(canvas.pixels[14][12]==Canvas::displayColor(Panel));
        assert(canvas.pixels[14][244]==Canvas::displayColor(Paper));
      }
      for(int y=0;y<28;++y) for(int x=leftBack ? 78 : 0;x<240;++x)
        assert(canvas.pixels[y][x]==Canvas::displayColor(Paper));
    }
    Ui view; view.openMenu(MenuTab::Care);
    render(canvas,m,view,social,activity,1000);
    assert(canvas.pixels[14][244]==Canvas::displayColor(Panel));
    view.key(Key::Up,m,social,activity,1000);
    render(canvas,m,view,social,activity,1000);
    assert(canvas.pixels[14][244]==Canvas::displayColor(Blue));
    canvas.save((root+"-menu-back.ppm").c_str());
    view.home(); Canvas room;
    render(room,m,view,social,activity,1000);
    view.key(Key::Down,m,social,activity,1000);
    render(canvas,m,view,social,activity,1000);
    for(int y=28;y<240;++y) for(int x=0;x<320;++x) assert(canvas.pixels[y][x]==room.pixels[y][x]);
    for(unsigned frame=0;frame<=10;++frame) {
      render(canvas,m,view,social,activity,1000+frame*33);
      canvas.save((root+"-status-slide-"+std::to_string(frame)+".ppm").c_str());
      for(int y=120;y<240;++y) for(int x=0;x<320;++x) assert(canvas.pixels[y][x]==room.pixels[y][x]);
    }
    view.key(Key::Up,m,social,activity,1500);
    for(unsigned frame=0;frame<=10;++frame) {
      view.finishStatus(1500+frame*33);
      render(canvas,m,view,social,activity,1500+frame*33);
      canvas.save((root+"-status-close-"+std::to_string(frame)+".ppm").c_str());
    }
    for(bool left:{false,true}) {
      view.openMenu(left ? MenuTab::Other : MenuTab::Care); view.cursor=left ? 0 : 2;
      view.key(left ? Key::Left : Key::Right,m,social,activity,2000);
      for(unsigned frame=0;frame<=10;++frame) {
        render(canvas,m,view,social,activity,2000+frame*33);
        canvas.save((root+"-menu-slide-"+(left ? "left-" : "right-")+std::to_string(frame)+".ppm").c_str());
      }
    }
    FloorCanvas bounded; StatusCanvas<FloorCanvas> sliding(bounded,-46);
    sliding.fillRect(0,0,320,90,Panel); sliding.fillRect(0,89,320,3,Blue);
    statusIcon(sliding,Illustration::Meal,12,19,2);
    for(MenuTab tab:{MenuTab::Care,MenuTab::Other}) for(int offset=-320;offset<=320;offset+=20) {
      MenuCanvas<FloorCanvas> moving(bounded,offset);
      menuGrid(moving,m,social,tab,0,true);
    }
  }
  {
    Model player; player.begin(clockTimestamp(2026,11,18,12),1234,1); player.settings.configured=1;
    player.pet.stage=Stage::Adult; player.pet.form=Form::Happy; player.catchBest=9;
    Ui games; games.page=Page::Games; Social social; Activity round;
    for(unsigned selected=0;selected<2;++selected) {
      games.cursor=int(selected); render(canvas,player,games,social,round,0);
      canvas.save((root+"-catch-menu-"+std::to_string(selected)+".ppm").c_str());
    }
    games.page=Page::Activity; round.startCatch(player,0);
    render(canvas,player,games,social,round,0); canvas.save((root+"-catch-start.ppm").c_str());
    round.round=Round::CatchCountdown; round.started=3000;
    render(canvas,player,games,social,round,3000); canvas.save((root+"-catch-countdown.ppm").c_str());
    round.round=Round::Catch; round.letters.score=8; round.letters.mask=5;
    for(unsigned i=0;i<CatchDropCount;++i) {
      auto& drop=round.letters.drops[i]; drop.active=true; drop.x=32+float(i)*36;
      drop.y=95+float(i%3)*15; drop.letter="GOPHERXQ"[i];
    }
    for(unsigned row=0;row<9;++row) {
      player.pet.stage=row ? Stage::Adult : Stage::Baby; player.pet.form=row ? Form(row-1) : Form::Maru;
      for(unsigned side=0;side<3;++side) {
        round.letters.player=side==0 ? 50 : side==1 ? 160 : 270;
        FloorCanvas checked; SceneCanvas<FloorCanvas> scene(checked);
        catch_art::game(scene,player,round,20,4000);
      }
      render(canvas,player,games,social,round,4000);
      canvas.save((root+"-catch-playing-"+std::to_string(row)+".ppm").c_str());
    }
    round.letters.score=16; round.finishCatch(player,5000);
    for(unsigned frame=0;frame<105;++frame) {
      FloorCanvas checked; SceneCanvas<FloorCanvas> scene(checked);
      catch_art::game(scene,player,round,frame,5000+frame*50);
    }
    render(canvas,player,games,social,round,6400); canvas.save((root+"-catch-record.ppm").c_str());
    Canvas ordinary; catch_art::result(ordinary,4,.8f,false);
    for(int y=119;y<134;++y) for(int x=100;x<220;++x)
      assert(ordinary.pixels[y][x]==Canvas::displayColor(White));
  }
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
  for(unsigned row=0;row<9;++row) {
    canvas.fillRect(0,0,320,240,Paper);
    gopherArt(canvas,85,20,3,previewStage(row),previewForm(row),0,0,false,false,false,false,-1,false,false,true);
    text(canvas,previewName(row),(320-textWidth(previewName(row)))/2,195);
    canvas.save((root+"-raised-"+std::to_string(row)+".ppm").c_str());
  }
  for(const auto& sprite:gopherSprites) for(unsigned i=0;i<sprite.count;++i) {
    unsigned at=sprite.runs[i*2],packed=sprite.runs[i*2+1];
    assert(at<2500 && (packed&31)<=16 && (packed>>5)>0 && at%50+(packed>>5)<=50);
  }
  // Both sprite runs and code-drawn pupils must mirror/rotate together.
  for(unsigned row=0;row<9;++row) for(unsigned pose=0;pose<4;++pose) {
    Canvas normal,mirrored,lying;
    gopherArt(normal,0,0,3,previewStage(row),previewForm(row),0,0,false,false,false,false,int(pose));
    gopherArt(mirrored,0,0,3,previewStage(row),previewForm(row),0,0,false,false,false,false,int(pose),true);
    gopherArt(lying,0,0,3,previewStage(row),previewForm(row),0,0,false,false,false,true,int(pose));
    for(int y=0;y<150;++y) for(int x=0;x<150;++x) {
      assert(normal.pixels[y][x]==mirrored.pixels[y][149-x]);
      assert(normal.pixels[y][x]==lying.pixels[149-x][y]);
    }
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
  {
    const Illustration items[]={Illustration::Meal,Illustration::Status,Illustration::Heart,Illustration::Play};
    for(Illustration item:items) {
      Canvas empty,half,full;
      statusIcon(empty,item,20,20,0); statusIcon(half,item,20,20,1); statusIcon(full,item,20,20,2);
      for(int y=20;y<42;++y) for(int x=20;x<42;++x) assert(half.pixels[y][x]==(x<31 ? full.pixels[y][x] : empty.pixels[y][x]));
    }
    Model sample=m;
    for(unsigned units=0;units<=8;++units) {
      sample.pet.food=sample.pet.health=sample.pet.bond=sample.pet.joy=int(units)*1250;
      render(canvas,sample,ui,social,activity,1000);
      canvas.save((root+"-status-eighths-"+std::to_string(units)+".ppm").c_str());
    }
  }
  ui.openMenu(MenuTab::Care); ui.cursor=3;
  render(canvas,m,ui,social,activity,1000); canvas.save((root+"-menu.ppm").c_str());
  ui.key(Key::Left,m,social,activity,1000); ui.cursor=3;
  assert(ui.page==Page::Menu && ui.menu==MenuTab::Other && activity.round==Round::None);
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
  {
    uint32_t stamp=clockTimestamp(2026,12,6,12);
    Model firstGame; firstGame.begin(stamp,1234,1);
    Ui setup; setup.frame=50; setup.boot(firstGame,true,stamp);
    auto press=[&](Key key) { setup.key(key,firstGame,social,activity,1000); };
    auto capture=[&](const std::string& name,Page page) {
      assert(setup.page==page);
      render(canvas,firstGame,setup,social,activity,1000);
      canvas.save((root+"-"+name+".ppm").c_str());
    };
    for(unsigned i=0;i<ProloguePages;++i) {
      capture("prologue-"+std::to_string(i),Page::Prologue);
      press(Key::Confirm);
    }
    capture("name-setup",Page::Name);
    for(int i=0;i<4;++i) press(Key::Down);
    press(Key::Right);
    press(Key::Confirm);
    capture("clock-setup",Page::Clock);
    press(Key::Right); press(Key::Right); press(Key::Confirm);
    assert(setup.clockApply);
    firstGame.setClock(setup.clock.timestamp());
    setup.clockApply=setup.clockRequired=false;
    capture("promise",Page::SleepPromise);
    press(Key::Confirm);
    capture("sleep-setup",Page::Sleep);
    press(Key::Confirm);
    capture("first-room",Page::Home);
  }
  ui.page=Page::Settings;
  render(canvas,m,ui,social,activity,1000); canvas.save((root+"-settings.ppm").c_str());
  ui.openClock(m,clockTimestamp(2026,11,16,14,30));
  render(canvas,m,ui,social,activity,1000); canvas.save((root+"-clock-setting.ppm").c_str());
  ui.clockRequired=true; render(canvas,m,ui,social,activity,1000); canvas.save((root+"-clock-required.ppm").c_str());
  ui.clockRequired=false;
  ui.page=Page::Sensors; ui.sensors.sampleMotion(0,0,1); ui.sensors.sampleMotion(.32f,0,1);
  ui.sensors.sampleAmbient(2375,246);
  render(canvas,m,ui,social,activity,1000); canvas.save((root+"-sensors.ppm").c_str());
  Model activityRecord=m; activityRecord.pet.traits.movement[0]=18; activityRecord.pet.traits.movement[1]=42;
  ui.field=1; render(canvas,activityRecord,ui,social,activity,1000); canvas.save((root+"-motion-record.ppm").c_str());
  ui.field=0; ui.sensorOk=false;
  render(canvas,m,ui,social,activity,1000); canvas.save((root+"-sensors-unavailable.ppm").c_str());
  ui.sensorOk=true;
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
  for(unsigned frame=0;frame<100;++frame) {
    Ui fly=ui; fly.frame=frame;
    render(canvas,m,fly,social,activity,frame*80);
    canvas.save((root+"-fly-game-"+std::to_string(frame)+".ppm").c_str());
  }
  for(unsigned pose=0;pose<2;++pose) {
    canvas.fillRect(0,0,320,240,Paper); bug(canvas,80,40,10,pose*3);
    canvas.save((root+"-fly-art-"+std::to_string(pose)+".ppm").c_str());
  }
  for(unsigned outcome=0;outcome<4;++outcome) {
    Model sample=m; sample.pet.bugs=3; sample.randomState=12345;
    Activity result; result.start(Round::Debug,0);
    result.finishDebug(sample,outcome==3 ? 1 : outcome==2 ? .6f : 0,1000,outcome==1);
    render(canvas,sample,ui,social,result,1160);
    canvas.save((root+"-fly-result-"+std::to_string(outcome)+".ppm").c_str());
  }
  for(unsigned row=0;row<9;++row) {
    Model sample=m; sample.pet.stage=previewStage(row); sample.pet.form=previewForm(row);
    sample.pet.bugs=3; sample.pet.health=sample.pet.joy=10000; sample.pet.poop=0;
    Ui resting; resting.roomMotion.update(sample,0); resting.frame=18;
    Activity none;
    render(canvas,sample,resting,social,none,1440);
    canvas.save((root+"-sick-"+std::to_string(row)+".ppm").c_str());
    Canvas original=canvas; resting.page=Page::Status;
    render(canvas,sample,resting,social,none,1440);
    for(int y=120;y<240;++y) for(int x=0;x<320;++x) assert(canvas.pixels[y][x]==original.pixels[y][x]);
    if(row<2) {
      resting.home();
      for(unsigned frame=0;frame<60;++frame) {
        resting.frame=frame; render(canvas,sample,resting,social,none,frame*80);
        canvas.save((root+"-sick-motion-"+std::to_string(row)+"-"+std::to_string(frame)+".ppm").c_str());
      }
    }
  }
  for(unsigned bugs=1;bugs<=3;++bugs) {
    Model sample=m; sample.pet.stage=Stage::Baby; sample.pet.bugs=uint8_t(bugs); sample.pet.poop=0;
    Ui resting; resting.roomMotion.update(sample,0); resting.frame=18; Activity none;
    render(canvas,sample,resting,social,none,1440);
    canvas.save((root+"-bug-growth-"+std::to_string(bugs)+".ppm").c_str());
  }
  for(unsigned hour:{8u,12u,16u,17u,18u,19u}) {
    Model sample=m; sample.now=sample.now/Day*Day+hour*Hour;
    sample.pet.bugs=0; sample.pet.poop=0; Ui roomUi; Activity none;
    render(canvas,sample,roomUi,social,none,0);
    canvas.save((root+"-room-light-"+std::to_string(hour)+".ppm").c_str());
  }
  {
    Canvas morning,noon,day,evening,late,night;
    room(morning,8); room(noon,12);
    room(day,16); room(evening,17); room(late,18); room(night,19);
    for(int y=27;y<111;++y) for(int x=18;x<90;++x) assert(morning.pixels[y][x]==noon.pixels[y][x]);
    assert(morning.pixels[20][200]==Canvas::displayColor(Paper));
    assert(day.pixels[40][200]!=evening.pixels[40][200] && evening.pixels[40][200]!=night.pixels[40][200]);
    assert(day.pixels[202][270]!=evening.pixels[202][270]);
    assert(evening.pixels[40][50]!=evening.pixels[100][50]);
    for(int y=27;y<111;++y) for(int x=18;x<90;++x) assert(evening.pixels[y][x]==late.pixels[y][x]);
    Canvas bed; room_art::Palette palette(12); room_art::bed(bed,palette);
    for(int y=0;y<240;++y) for(int x=0;x<320;++x) if(bed.pixels[y][x])
      assert(x>=RoomBedX && x<RoomBedX+RoomBedWidth && y>=RoomBedY && y<RoomBedY+RoomBedHeight);
    assert(!dotIcons[unsigned(Illustration::Pc)].count);
    for(int size:{32,56,68}) { FloorCanvas pc; picture(pc,Illustration::Pc,20,20,size); }
  }
  {
    Model owner=m; Social visit;
    owner.settings.bed=60; owner.settings.wake=9*60;
    owner.now=owner.now/Day*Day+23*Hour;
    assert(roomPcMode(owner,visit)==room_art::PcMode::Coding); // Night does not imply sleep.
    owner.now+=2*Hour;
    assert(roomPcMode(owner,visit)==room_art::PcMode::Sleeping);
    owner.now=owner.now/Day*Day+12*Hour;
    visit.phase=VisitPhase::Visiting; visit.guest=true;
    assert(roomPcMode(owner,visit)==room_art::PcMode::Away);
    visit.guest=false;
    assert(roomPcMode(owner,visit)==room_art::PcMode::Coding);
    for(room_art::PcMode mode:{room_art::PcMode::Coding,room_art::PcMode::Sleeping,room_art::PcMode::Away}) {
      Canvas first,later; room_art::Palette palette(12);
      room_art::desktop(first,palette,mode,0); room_art::desktop(later,palette,mode,60);
      bool changed=false;
      for(int y=0;y<240;++y) for(int x=0;x<320;++x) {
        bool screen=x>=250 && x<293 && y>=76 && y<100;
        if(screen) {
          changed|=first.pixels[y][x]!=later.pixels[y][x];
          if(mode==room_art::PcMode::Sleeping) assert(!first.pixels[y][x] && !later.pixels[y][x]);
        } else assert(first.pixels[y][x]==later.pixels[y][x]);
      }
      assert(changed==(mode!=room_art::PcMode::Sleeping));
    }
  }
  activity.start(Round::Balance,0); activity.balance.seconds=8; activity.balance.angle=0.2;
  render(canvas,m,ui,social,activity,1000); canvas.save((root+"-balance.ppm").c_str());
  {
    Model player=m; player.pet.bugs=0; player.pet.stage=Stage::Baby;
    Ui game; game.page=Page::Activity;
    for(int side:{-1,0,1}) {
      Activity round; round.start(Round::Balance,0); round.balance.update(side*.4f,.2f);
      BalanceSurface surface(round.balance.angle,round.balance.filteredTilt);
      assert(side==0 ? surface.player==0 : surface.player*side>10);
      assert(fabsf(round.balance.angle)<.01f); // Lateral feedback precedes a visible platform tilt.
      render(canvas,player,game,social,round,200);
      canvas.save((root+"-balance-input-"+std::to_string(side+1)+".ppm").c_str());
    }
  }
  for(unsigned row=0;row<9;++row) {
    Model player=m; player.pet.stage=previewStage(row); player.pet.form=previewForm(row); player.pet.bugs=0;
    unsigned bottom=gopherSprites[row*4].runs[(gopherSprites[row*4].count-1)*2]/50+1;
    for(unsigned step=0;step<3;++step) {
      float tilt=(int(step)-1)*.9f; FloorCanvas target; SceneCanvas<FloorCanvas> scene(target);
      balanceArt(scene,player,tilt,0);
      BalanceSurface surface(tilt);
      const GopherSprite& sprite=gopherSprites[row*4];
      for(unsigned i=0;i<sprite.count;++i) {
        unsigned at=sprite.runs[i*2],length=sprite.runs[i*2+1]>>5;
        if(at/50!=bottom-1) continue;
        float x=surface.player-50+float(at%50)*2+length;
        BalancePoint foot=surface.point(x,-1),board=surface.point(x,1);
        uint16_t ink=target.pixels[foot.y+28][foot.x],support=target.pixels[board.y+28][board.x];
        if(!ink || ink==Canvas::displayColor(Ink) || ink==Canvas::displayColor(Gold)) {
          fprintf(stderr,"Foot row=%u step=%u source=%u len=%u point=(%d,%d) ink=%u support=%u\n",row,step,at,length,foot.x,foot.y,ink,support);
          target.save((root+"-balance-contact-failure.ppm").c_str());
        }
        assert(ink && ink!=Canvas::displayColor(Ink) && ink!=Canvas::displayColor(Gold));
        assert(support==Canvas::displayColor(Ink) || support==Canvas::displayColor(Gold));
      }
      if(step==1) {
        Canvas upright; gopherArt(upright,110,174-int(bottom)*2+28,2,player.pet.stage,player.pet.form,0,0,false,false,false,false,0);
        for(int y=28;y<174+28;++y) for(int x=0;x<320;++x) assert(upright.pixels[y][x]==target.pixels[y][x]);
      }
      Ui game; game.page=Page::Activity; Activity round; round.start(Round::Balance,3000); round.balance.angle=tilt;
      render(canvas,player,game,social,round,4000);
      canvas.save((root+"-balance-row-"+std::to_string(row)+"-"+std::to_string(step)+".ppm").c_str());
    }
    if(row<2) {
      Ui game; game.page=Page::Activity; Activity round; round.start(Round::BalanceCountdown,0);
      std::string label=row ? "adult" : "baby";
      for(unsigned second=0;second<3;++second) {
        render(canvas,player,game,social,round,second*1000+100);
        canvas.save((root+"-balance-count-"+label+"-"+std::to_string(3-second)+".ppm").c_str());
      }
      Canvas countdown=canvas; round.start(Round::Balance,3000);
      render(canvas,player,game,social,round,3000);
      // Only the timer changes when countdown ends; the feet stay put.
      for(int y=80;y<240;++y) for(int x=0;x<320;++x) assert(canvas.pixels[y][x]==countdown.pixels[y][x]);
    }
  }
  {
    Model player=m; player.pet.stage=Stage::Baby; player.pet.bugs=0;
    Ui game; game.page=Page::Activity; Activity round; round.start(Round::Balance,0);
    for(unsigned seconds:{0u,7u,14u}) {
      round.balance.seconds=float(seconds);
      render(canvas,player,game,social,round,seconds*1000);
      canvas.save((root+"-balance-remaining-"+std::to_string(BalanceGoalSeconds-seconds)+".ppm").c_str());
    }
    round.balance.seconds=BalanceGoalSeconds; round.finishBalance(player,BalanceGoalMillis);
    for(unsigned frame=0;frame<=50;++frame) {
      game.frame=frame; render(canvas,player,game,social,round,BalanceGoalMillis+frame*80);
      canvas.save((root+"-balance-clear-"+std::to_string(frame)+".ppm").c_str());
    }
    player.pet.stage=Stage::Adult; player.pet.form=Form::Maru;
    render(canvas,player,game,social,round,BalanceGoalMillis+720); canvas.save((root+"-balance-clear-adult.ppm").c_str());
    round.start(Round::Balance,0); round.balance.seconds=8.5f; round.balance.fallen=true;
    round.balance.angle=1.01f; round.balance.filteredTilt=.8f;
    round.finishBalance(player,9000); render(canvas,player,game,social,round,9100);
    canvas.save((root+"-balance-failed.ppm").c_str());
    for(unsigned frame=0;frame<28;++frame) {
      game.frame=frame; render(canvas,player,game,social,round,9000+frame*80);
      canvas.save((root+"-balance-fall-"+std::to_string(frame)+".ppm").c_str());
    }
    for(float side:{-1.f,1.f}) {
      Activity failed; failed.start(Round::Balance,0); failed.balance.seconds=8.5f;
      failed.balance.angle=side*1.01f; failed.balance.filteredTilt=side*.8f; failed.balance.fallen=true;
      Canvas playing,initial,fallen;
      render(playing,player,game,social,failed,9000);
      failed.finishBalance(player,9000); render(initial,player,game,social,failed,9000);
      for(int y=100;y<240;++y) for(int x=0;x<320;++x) assert(initial.pixels[y][x]==playing.pixels[y][x]);
      render(fallen,player,game,social,failed,9800);
      unsigned before=0,after=0;
      uint16_t outline=Canvas::displayColor(rgb(8,37,85));
      for(int y=100;y<240;++y) for(int x=0;x<320;++x) {
        before+=initial.pixels[y][x]==outline; after+=fallen.pixels[y][x]==outline;
      }
      assert(before>50 && !after);
      BalanceSurface surface(side);
      BalancePoint high=surface.point(-90*side,4);
      assert(fallen.pixels[high.y+28][high.x]==Canvas::displayColor(Gold));
    }
  }
  {
    const unsigned hours[]={0,5,6,12,16,17,18,19,21,23};
    const SkyPeriod expected[]={SkyPeriod::Night,SkyPeriod::Night,SkyPeriod::Day,SkyPeriod::Day,SkyPeriod::Day,
      SkyPeriod::Sunset,SkyPeriod::Sunset,SkyPeriod::Night,SkyPeriod::Night,SkyPeriod::Night};
    for(unsigned index=0;index<10;++index) {
      Model player=m; player.now=20000*Day+hours[index]*Hour; player.pet.stage=Stage::Baby; player.pet.bugs=0;
      uint32_t random=player.randomState; Ui game; game.page=Page::Activity; game.frame=15;
      assert(skyPeriod(hours[index])==expected[index]);
      for(unsigned state=0;state<4;++state) {
        Activity round; round.start(state==0 ? Round::BalanceCountdown : state==1 ? Round::Balance : Round::Result,20000);
        round.balance.seconds=8; round.balance.angle=.2f;
        round.balanceResult=state>=2; round.balanceCleared=state==2; round.result=12;
        render(canvas,player,game,social,round,21200);
        uint16_t top=Canvas::displayColor(expected[index]==SkyPeriod::Night ? rgb(16,32,68) :
          expected[index]==SkyPeriod::Sunset ? rgb(238,118,55) : rgb(186,218,230));
        // Countdown, play and both outcomes retain the correct time of day.
        assert(canvas.pixels[30][0]==top);
        canvas.save((root+"-balance-sky-"+std::to_string(hours[index])+"-"+std::to_string(state)+".ppm").c_str());
      }
      assert(player.randomState==random);
    }
    Canvas usual,celebrating; balanceSky(usual,SkyPeriod::Night,15);
    balanceSky(celebrating,SkyPeriod::Night,15,true,1200);
    unsigned normalStars=0,clearStars=0;
    for(int y=48;y<160;++y) for(int x=0;x<250;++x) {
      auto bright=[](uint16_t color) { return ((color>>11)&31)>15; };
      normalStars+=bright(usual.pixels[y][x]); clearStars+=bright(celebrating.pixels[y][x]);
      // No pink/red rainbow bands appear in the night celebration.
      assert(celebrating.pixels[y][x]!=Canvas::displayColor(rgb(255,151,183)));
      assert(celebrating.pixels[y][x]!=Canvas::displayColor(rgb(255,185,136)));
    }
    assert(clearStars>normalStars*3);
    Model player=m; player.now=20000*Day+21*Hour; player.pet.stage=Stage::Baby; player.pet.bugs=0;
    Ui game; game.page=Page::Activity; Activity round; round.start(Round::Result,20000);
    round.balanceResult=round.balanceCleared=true;
    Canvas previous; bool twinkles=false;
    for(unsigned frame=0;frame<=50;++frame) {
      FloorCanvas target; SceneCanvas<FloorCanvas> scene(target);
      balanceSky(scene,SkyPeriod::Night,frame,true,frame*80);
      if(frame>10) for(int y=76;y<188;++y) for(int x=0;x<90;++x) twinkles|=target.pixels[y][x]!=previous.pixels[y][x];
      previous=target;
      game.frame=frame; render(canvas,player,game,social,round,20000+frame*80);
      canvas.save((root+"-balance-night-clear-"+std::to_string(frame)+".ppm").c_str());
    }
    assert(twinkles);
  }
  activity=Activity(); m.pet.bugs=0; ui.page=Page::Visit;
  social.phase=VisitPhase::Visiting; social.peer.id=2; strcpy(social.peer.name,"friend");
  social.peer.form=Form::Maru; social.peer.stage=Stage::Adult; social.peer.color=2;
  render(canvas,m,ui,social,activity,1000); canvas.save((root+"-visit.ppm").c_str());
  {
    Model guest=m,host=m; strcpy(guest.settings.username,"avocadoneko"); strcpy(host.settings.username,"friend");
    guest.pet.stage=Stage::Baby; host.pet.stage=Stage::Adult; host.pet.form=Form::Osha; host.pet.color=2;
    Social visit; visit.phase=VisitPhase::Visiting; visit.guest=true; visit.peer=Social::profile(host);
    render(canvas,guest,ui,visit,activity,1000); canvas.save((root+"-visit-guest.ppm").c_str());
    for(int y=0;y<28;++y) for(int x=0;x<320;++x)
      assert(canvas.pixels[y][x]==Canvas::displayColor(Paper));
    Canvas empty; SceneCanvas<Canvas> emptyScene(empty);
    room(emptyScene,guest,roomPcMode(guest,visit),ui.frame);
    for(int y=28;y<240;++y) for(int x=0;x<320;++x)
      if(x<109 || x>=211 || y<87+28 || y>=122+28) assert(canvas.pixels[y][x]==empty.pixels[y][x]);
    visit.guest=false; visit.peer=Social::profile(guest);
    render(canvas,host,ui,visit,activity,1000); canvas.save((root+"-visit-host.ppm").c_str());
    ui.openVisitDialog(Page::VisitFarewell); render(canvas,host,ui,visit,activity,1000);
    canvas.save((root+"-visit-farewell.ppm").c_str());
    for(int selected=0;selected<2;++selected) {
      ui.cursor=selected; render(canvas,host,ui,visit,activity,1000);
      assert(canvas.pixels[158][44]==Canvas::displayColor(selected==0 ? Blue : Panel));
      assert(canvas.pixels[158][176]==Canvas::displayColor(selected==1 ? Blue : Panel));
      canvas.save((root+"-visit-farewell-"+std::to_string(selected)+".ppm").c_str());
    }
    ui.openVisitDialog(Page::Incoming); visit.phase=VisitPhase::Incoming;
    for(int selected=0;selected<2;++selected) {
      ui.cursor=selected; render(canvas,host,ui,visit,activity,1000);
      assert(canvas.pixels[158][44]==Canvas::displayColor(selected==0 ? Blue : Panel));
      assert(canvas.pixels[158][176]==Canvas::displayColor(selected==1 ? Blue : Panel));
      canvas.save((root+"-visit-incoming-"+std::to_string(selected)+".ppm").c_str());
    }
    visit.phase=VisitPhase::Visiting;
    ui.openMenu(MenuTab::Other); render(canvas,host,ui,visit,activity,1000);
    canvas.save((root+"-visit-host-menu.ppm").c_str());
    visit.guest=true; visit.peer=Social::profile(host);
    render(canvas,guest,ui,visit,activity,1000); canvas.save((root+"-visit-guest-menu.ppm").c_str());
  }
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
  Canvas beforeCleaning; floorPoop(beforeCleaning,m);
  ui.openMenu(MenuTab::Care); ui.cursor=0; ui.key(Key::Confirm,m,social,activity,0);
  assert(activity.round==Round::Clean && activity.cleanedPoop==6 && !m.pet.poop);
  for(unsigned frame=0;frame<=60;++frame) {
    unsigned ms=frame*80; FloorCanvas floor; SceneCanvas<FloorCanvas> scene(floor);
    int sweep=cleaningMopX(ms)+42;
    floorPoop(scene,m,activity.cleanedPoop,activity.cleanedAfter,sweep);
    if(frame==0) {
      Canvas initial; floorPoop(initial,m,activity.cleanedPoop,activity.cleanedAfter,sweep);
      for(int y=0;y<212;++y) for(int x=0;x<320;++x) assert(initial.pixels[y][x]==beforeCleaning.pixels[y][x]);
    }
    // Piles stay ahead of the mop, including when it crosses the screen edge.
    for(int y=28;y<240;++y) for(int x=0;x<320 && x<sweep;++x) assert(!floor.pixels[y][x]);
    render(canvas,m,ui,social,activity,ms);
    canvas.save((root+"-sweep-"+std::to_string(frame)+".ppm").c_str());
  }
  render(canvas,m,ui,social,activity,1000); canvas.save((root+"-clean.ppm").c_str());
  activity=Activity(); ui.home();
  m.pet.stage=Stage::Adult; m.pet.form=Form::Osha; m.pet.poop=48;
  render(canvas,m,ui,social,activity,1000); canvas.save((root+"-poop-adult.ppm").c_str());
  m.now=m.now/Day*Day+23*Hour;
  render(canvas,m,ui,social,activity,1000); canvas.save((root+"-poop-night.ppm").c_str());
  m=Model(); m.begin(20000*Day+12*Hour,1234,1); m.settings.configured=1;
  m.pet.stage=Stage::Baby; m.pet.born=m.now; ui.page=Page::Status;
  render(canvas,m,ui,social,activity,1000); canvas.save((root+"-newborn.ppm").c_str());
  for(unsigned adult=0;adult<2;++adult) {
    Model walker; walker.begin(20000*Day+12*Hour,1234,1); walker.settings.configured=1;
    walker.pet.stage=adult ? Stage::Adult : Stage::Baby; walker.pet.form=Form::Osha;
    walker.pet.born=walker.now-(adult ? 3*Day : 0); walker.pet.food=walker.pet.joy=8000;
    Ui moving;
    std::string label=adult ? "adult" : "baby";
    for(unsigned frame=0;frame<240;++frame) {
      moving.frame=frame; moving.roomMotion.update(walker,frame*80);
      render(canvas,walker,moving,social,activity,frame*80);
      if(frame%2==0) canvas.save((root+"-wander-"+label+"-"+std::to_string(frame/2)+".ppm").c_str());
      if(frame==0) canvas.save((root+"-awake-"+label+".ppm").c_str());
    }
    moving.page=Page::Status; moving.frame=80;
    render(canvas,walker,moving,social,activity,19200); canvas.save((root+"-wandering-status-"+label+".ppm").c_str());
    walker.now=walker.now/Day*Day+23*Hour; moving.home();
    render(canvas,walker,moving,social,activity,19200); canvas.save((root+"-sleeping-"+label+".ppm").c_str());
    for(unsigned frame=0;frame<80;++frame) {
      moving.frame=frame; render(canvas,walker,moving,social,activity,frame*80);
      canvas.save((root+"-sleep-motion-"+label+"-"+std::to_string(frame)+".ppm").c_str());
    }
    walker.now=walker.now/Day*Day+12*Hour;
    activity.start(Round::Feed,19200); moving.page=Page::Activity;
    render(canvas,walker,moving,social,activity,19200); canvas.save((root+"-wandering-meal-"+label+".ppm").c_str());
    activity=Activity();
    walker.pet.poop=1; moving.openMenu(MenuTab::Care); moving.cursor=0;
    moving.key(Key::Confirm,walker,social,activity,20000);
    render(canvas,walker,moving,social,activity,20000+CleanDuration);
    canvas.save((root+"-clean-cheer-ground-"+label+".ppm").c_str());
    render(canvas,walker,moving,social,activity,20000+CleanDuration+CleanHopDuration/2);
    canvas.save((root+"-clean-cheer-jump-"+label+".ppm").c_str());
    activity=Activity();
  }
  {
    for(unsigned row=0;row<9;++row) {
      // Use a month without seasonal animation to isolate breathing and Zs.
      Model sleeper; sleeper.begin(clockTimestamp(2026,2,20,23),1234,1); sleeper.settings.configured=1;
      sleeper.pet.stage=previewStage(row); sleeper.pet.form=previewForm(row); sleeper.pet.born=sleeper.now;
      uint32_t random=sleeper.randomState;
      Ui resting; Activity none; Canvas first;
      for(unsigned frame=0;frame<60;++frame) {
        resting.frame=frame; render(canvas,sleeper,resting,social,none,frame*80);
        if(!frame) first=canvas;
        // Breathing and Zs stay beside the bed, leaving the rest of the room still.
        for(int y=0;y<240;++y) for(int x=180;x<320;++x) assert(canvas.pixels[y][x]==first.pixels[y][x]);
        RoomPose pose=sleepingPose(sleeper.pet.stage);
        FloorCanvas target; SceneCanvas<FloorCanvas> scene(target);
        sleepingZs(scene,pose.x+roomExtent(sleeper.pet.stage)-17,pose.y-sleepBreath(frame)-4,frame,true);
        if(frame%12==0) canvas.save((root+"-sleep-pose-"+std::to_string(row)+"-"+std::to_string(frame)+".ppm").c_str());
      }
      assert(sleeper.randomState==random);
      resting.page=Page::Status; render(canvas,sleeper,resting,social,none,59*80);
      resting.home(); Canvas asleep; render(asleep,sleeper,resting,social,none,59*80);
      for(int y=120;y<240;++y) for(int x=0;x<320;++x) assert(canvas.pixels[y][x]==asleep.pixels[y][x]);
    }
  }
  {
    Model dated; dated.begin(clockTimestamp(2026,1,20,12,30),1234,1);
    Model original=dated;
    for(unsigned month=1;month<=12;++month) for(unsigned hour:{12u,21u}) {
      dated.now=clockTimestamp(2026,month,20,hour,30);
      Canvas actual,expected;
      room(actual,dated,room_art::PcMode::Coding,24);
      seasonal_room::drawRoom(expected,month,20,hour,30,room_art::PcMode::Coding,24);
      for(int y=0;y<240;++y) for(int x=0;x<320;++x) assert(actual.pixels[y][x]==expected.pixels[y][x]);
    }
    for(unsigned month:{2u,7u,12u}) {
      dated.now=clockTimestamp(2026,month,month==12 ? 26 : 20,21,30);
      Canvas actual,plain;
      room(actual,dated,room_art::PcMode::Sleeping,24);
      room_art::drawRoom(plain,21,30,room_art::PcMode::Sleeping,24);
      for(int y=0;y<240;++y) for(int x=0;x<320;++x) assert(actual.pixels[y][x]==plain.pixels[y][x]);
    }
    for(unsigned month:{8u,9u,10u}) for(unsigned hour:{5u,6u,18u,19u}) {
      dated.now=clockTimestamp(2026,month,20,hour,30);
      Canvas actual,plain;
      room(actual,dated,room_art::PcMode::Coding,24);
      room_art::drawRoom(plain,hour,30,room_art::PcMode::Coding,24);
      unsigned changed=0;
      for(int y=32;y<106;++y) for(int x=23;x<85;++x) changed+=actual.pixels[y][x]!=plain.pixels[y][x];
      assert((changed>0)==(month==9 && (hour==5 || hour==19)));
    }
    dated.now=original.now; assert(!memcmp(&dated,&original,sizeof(Model)));
  }
  {
    Model owner; owner.begin(20000*Day+12*Hour,1234,1); owner.settings.configured=1;
    strcpy(owner.settings.username,"avocadoneko"); owner.pet.stage=Stage::Baby; owner.pet.born=owner.now-2*Day;
    owner.pet.food=4700; owner.pet.joy=6200; owner.pet.health=8900; owner.pet.bond=4500;
    auto& t=owner.pet.traits; t.awake=1800; t.healthy=1400; t.cheerful=600; t.rested=600;
    t.pets=12; t.plays=8; t.excessSnacks=3; t.movement[0]=40; t.movement[1]=30;
    t.socialDays=4; t.outings=3; owner.friendCount=2; owner.pet.visits[0]=owner.pet.visits[1]=1;
    Ui manager; Social none; Activity idle; manager.page=Page::Settings; manager.cursor=SettingsCount;
    render(canvas,owner,manager,none,idle,0); canvas.save((root+"-admin-menu.ppm").c_str());
    manager.page=Page::Admin; manager.admin.form=unsigned(Form::Dere);
    Pet original=owner.pet; uint32_t random=owner.randomState;
    render(canvas,owner,manager,none,idle,0); canvas.save((root+"-admin-scores.ppm").c_str());
    for(unsigned page=0;page<AdminRecordPages;++page) {
      manager.admin.view=AdminView::Records; manager.admin.recordPage=page;
      render(canvas,owner,manager,none,idle,0); canvas.save((root+"-admin-records-"+std::to_string(page)+".ppm").c_str());
    }
    manager.admin.view=AdminView::Forecast;
    for(unsigned action=0;action<ForecastActions;++action) {
      manager.admin.action=action;
      render(canvas,owner,manager,none,idle,0); canvas.save((root+"-admin-forecast-"+std::to_string(action)+".ppm").c_str());
    }
    assert(!manager.dirty && !memcmp(&owner.pet,&original,sizeof(Pet)) && owner.randomState==random);
    strcpy(owner.settings.username,"other");
    render(canvas,owner,manager,none,idle,0);
    Ui ordinary; Canvas normal; render(normal,owner,ordinary,none,idle,0);
    for(int y=0;y<240;++y) for(int x=0;x<320;++x) assert(canvas.pixels[y][x]==normal.pixels[y][x]);
  }
  {
    Model owner; owner.begin(clockTimestamp(2026,11,17,12,30),1234,1); owner.settings.configured=1;
    owner.pet.stage=Stage::Baby; owner.pet.born=owner.now; owner.pet.food=owner.pet.joy=8000;
    Ui view; Social none; Activity idle; view.frame=16;
    view.openMenu(MenuTab::Other); view.cursor=4;
    render(canvas,owner,view,none,idle,1000); canvas.save((root+"-souvenir-menu.ppm").c_str());
    view.key(Key::Confirm,owner,none,idle,1000); assert(view.page==Page::Souvenirs);
    render(canvas,owner,view,none,idle,1000); canvas.save((root+"-souvenir-empty.ppm").c_str());
    const uint16_t counts[]={3,1,2,1,0,1,1,0,2,1,0,0}; memcpy(owner.souvenirs.counts,counts,sizeof(counts));
    owner.souvenirs.place(0,0); owner.souvenirs.place(1,1); view.souvenirItem=8;
    Souvenirs original=owner.souvenirs; uint32_t random=owner.randomState;
    render(canvas,owner,view,none,idle,1000); canvas.save((root+"-souvenir-inventory.ppm").c_str());
    view.page=Page::SouvenirSlot; view.souvenirSlot=2;
    render(canvas,owner,view,none,idle,1000); canvas.save((root+"-souvenir-placement.ppm").c_str());
    assert(!memcmp(&original,&owner.souvenirs,sizeof(original)) && owner.randomState==random);
    view.key(Key::Confirm,owner,none,idle,1000); assert(owner.souvenirs.displayed[2]==8);
    view.home(); render(canvas,owner,view,none,idle,1000); canvas.save((root+"-souvenir-room.ppm").c_str());
    view.foundItem=8; view.foundCount=1; view.foundAt=1000;
    render(canvas,owner,view,none,idle,1000); canvas.save((root+"-souvenir-found.ppm").c_str());
    view.foundItem=2;
    render(canvas,owner,view,none,idle,1000); canvas.save((root+"-souvenir-crab.ppm").c_str());
    canvas.fillRect(0,0,320,240,Paper);
    souvenir_art::item(canvas,2,80,20,160); text(canvas,"かにのて",132,204);
    canvas.save((root+"-souvenir-crab-item.ppm").c_str());
    owner.now=clockTimestamp(2026,11,17,19,30);
    render(canvas,owner,view,none,idle,1000); canvas.save((root+"-souvenir-crab-night.ppm").c_str());
    view.page=Page::Souvenirs; owner.souvenirs.counts[8]=65535;
    render(canvas,owner,view,none,idle,1000); canvas.save((root+"-souvenir-many.ppm").c_str());
    for(unsigned position=0;position<SouvenirCount;++position) {
      unsigned kind=SouvenirOrder[position];
      canvas.fillRect(0,0,320,240,Paper); souvenir_art::item(canvas,kind,96,16,128);
      text(canvas,souvenirName(kind),(320-textWidth(souvenirName(kind)))/2,176);
      canvas.save((root+"-souvenir-item-"+std::to_string(position)+".ppm").c_str());
    }
  }
}
