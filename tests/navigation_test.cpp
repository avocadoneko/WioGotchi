#include "../Gopher/Ui.h"
#include <cassert>
#include <cstdio>
#include <initializer_list>
using namespace gopher;
static Model baby() {
  Model m; m.begin(clockTimestamp(2026,11,22,12),1234,1); m.settings.configured=1;
  m.pet.stage=Stage::Baby; m.pet.born=m.now; strcpy(m.settings.username,"avocadoneko");
  return m;
}
int main() {
  Model m=baby(); Social social; Activity activity;
  for(Page page:{Page::Menu,Page::Settings,Page::Name,Page::Sleep,Page::Memories,Page::MemoryFriends,
      Page::Friends,Page::Peers,Page::Target,Page::Visit,Page::Activity,
      Page::SleepPromise,Page::Credits,Page::Sprites,Page::Sensors,Page::Clock,
      Page::Admin,Page::Souvenirs,Page::SouvenirSlot,Page::Games}) {
    Ui ui; ui.page=page;
    Model before=m;
    assert(ui.canGoBack(m,social));
    ui.key(Key::Back,m,social,activity,0);
    assert(!ui.clockApply && !memcmp(&m,&before,sizeof(m)));
  }
  {
    Social invitation; invitation.enabled=true; invitation.phase=VisitPhase::Incoming;
    Ui dialog; dialog.cursor=5;
    dialog.openVisitDialog(Page::Incoming);
    assert(dialog.cursor==0 && !dialog.canGoBack(m,invitation));
    Model before=m;
    dialog.key(Key::Right,m,invitation,activity,0);
    assert(dialog.cursor==1);
    dialog.key(Key::Confirm,m,invitation,activity,1);
    assert(dialog.intent==Intent::Reject && dialog.page==Page::Home);
    assert(invitation.phase==VisitPhase::Incoming && !memcmp(&m,&before,sizeof(m)));

    dialog.intent=Intent::None; dialog.openVisitDialog(Page::Incoming);
    dialog.key(Key::Down,m,invitation,activity,2); assert(dialog.cursor==1);
    dialog.key(Key::Up,m,invitation,activity,3); assert(dialog.cursor==0);
    dialog.key(Key::Confirm,m,invitation,activity,4);
    assert(dialog.intent==Intent::Accept && dialog.page==Page::Visit);
    assert(invitation.phase==VisitPhase::Connecting && !memcmp(&m,&before,sizeof(m)));

    invitation.phase=VisitPhase::Incoming; dialog.intent=Intent::None;
    dialog.openVisitDialog(Page::Incoming);
    dialog.key(Key::Back,m,invitation,activity,5);
    assert(dialog.intent==Intent::Reject && dialog.page==Page::Home);
  }
  {
    Social visit; visit.enabled=true; visit.phase=VisitPhase::Visiting; visit.guest=false;
    Ui dialog; dialog.page=Page::Visit;
    assert(!dialog.keyEnabled(Key::Up,visit) && dialog.canGoBack(m,visit));
    dialog.key(Key::Back,m,visit,activity,1);
    assert(dialog.page==Page::VisitFarewell && dialog.cursor==1 && !dialog.canGoBack(m,visit));
    dialog.key(Key::Confirm,m,visit,activity,2);
    assert(dialog.page==Page::Visit && dialog.intent==Intent::None && visit.phase==VisitPhase::Visiting);

    dialog.openMenu(MenuTab::Other);
    dialog.key(Key::Confirm,m,visit,activity,3);
    assert(dialog.page==Page::VisitFarewell && dialog.cursor==1);
    dialog.key(Key::Left,m,visit,activity,4); assert(dialog.cursor==0);
    dialog.key(Key::Right,m,visit,activity,5); assert(dialog.cursor==1);
    dialog.key(Key::Up,m,visit,activity,6); assert(dialog.cursor==0);
    dialog.key(Key::Confirm,m,visit,activity,7);
    assert(dialog.intent==Intent::Leave && visit.phase==VisitPhase::Visiting);

    dialog.intent=Intent::None; dialog.openVisitDialog(Page::VisitFarewell);
    dialog.key(Key::Back,m,visit,activity,8);
    assert(dialog.page==Page::Visit && dialog.intent==Intent::None);
    dialog.openVisitDialog(Page::VisitFarewell); visit.phase=VisitPhase::Idle;
    dialog.syncVisit(visit); assert(dialog.page==Page::Home);
  }
  {
    Ui ui; ui.openMenu(MenuTab::Care); m.pet.poop=2;
    ui.key(Key::Up,m,social,activity,0); ui.key(Key::Back,m,social,activity,1);
    assert(ui.page==Page::Home && m.pet.poop==2 && activity.round==Round::None);
    ui.openMenu(MenuTab::Other); ui.cursor=2;
    ui.key(Key::Up,m,social,activity,2); ui.key(Key::Left,m,social,activity,3);
    assert(ui.cursor==1 && ui.menu==MenuTab::Other);
    ui.key(Key::Down,m,social,activity,4); assert(ui.cursor==4);
  }
  {
    Ui ui; Social nearby;
    ui.openMenu(MenuTab::Other); ui.peerCount=2; ui.scanFailed=true;
    ui.key(Key::Confirm,m,nearby,activity,0);
    assert(ui.page==Page::Peers && ui.scanning && !ui.scanFailed && !ui.peerCount && ui.cursor==0);
    assert(nearby.enabled && ui.intent==Intent::Radio);
    ui.intent=Intent::None;
    ui.key(Key::Confirm,m,nearby,activity,1);
    assert(ui.page==Page::Peers && ui.intent==Intent::None);
    ui.key(Key::Back,m,nearby,activity,3);
    assert(ui.page==Page::Menu && ui.menu==MenuTab::Other && !ui.scanning);

    ui.key(Key::Confirm,m,nearby,activity,4);
    assert(ui.page==Page::Peers && ui.scanning && ui.intent==Intent::Scan);
    ui.scanning=false; ui.intent=Intent::None; // no peers returned
    ui.key(Key::Confirm,m,nearby,activity,5);
    assert(ui.scanning && ui.intent==Intent::Scan);
    ui.intent=Intent::None;
    ui.key(Key::Confirm,m,nearby,activity,6);
    assert(ui.intent==Intent::None && ui.page==Page::Peers);
    ui.scanning=false; ui.scanFailed=true;
    ui.key(Key::Confirm,m,nearby,activity,7);
    assert(ui.scanning && !ui.scanFailed && ui.intent==Intent::Scan);
    ui.scanning=false; ui.peerCount=2;
    ui.key(Key::Down,m,nearby,activity,8);
    ui.key(Key::Confirm,m,nearby,activity,9);
    assert(ui.page==Page::Target && ui.chosenPeer==1);
    ui.key(Key::Back,m,nearby,activity,10);
    assert(ui.page==Page::Peers && ui.cursor==1 && ui.peerCount==2);
  }
  {
    Ui ui; ui.openName(m);
    ui.key(Key::Up,m,social,activity,0); assert(ui.name.selection==NameSelection::Tab);
    ui.key(Key::Up,m,social,activity,1); assert(ui.name.selection==NameSelection::Tab);
    ui.key(Key::Back,m,social,activity,3); assert(ui.page==Page::Settings && !ui.dirty);
    ui.clockRequired=true; ui.openClock(m); ui.clock.field=4;
    ui.key(Key::Right,m,social,activity,4);
    assert(!ui.canGoBack(m,social) && ui.clock.field==ClockEditor::ConfirmField);
    ui.key(Key::Right,m,social,activity,5); assert(ui.clock.field==ClockEditor::ConfirmField);
    ui.key(Key::Left,m,social,activity,6); assert(ui.clock.field==4);
  }
  {
    Ui ui; ui.key(Key::Up,m,social,activity,0); assert(ui.page==Page::Home);
    RoomPose before=ui.roomMotion.pose(m.pet.stage,0);
    ui.key(Key::Down,m,social,activity,1000);
    assert(ui.page==Page::Status && !ui.canGoBack(m,social) && ui.statusOffset(1000)==-92);
    int previous=-92;
    for(unsigned elapsed=0;elapsed<=260;++elapsed) {
      int offset=ui.statusOffset(1000+elapsed); assert(offset>=previous && offset<=0); previous=offset;
    }
    assert(ui.statusSliding(1259) && !ui.statusSliding(1260) && ui.statusOffset(1260)==0);
    RoomPose after=ui.roomMotion.pose(m.pet.stage,0); assert(before.x==after.x && before.y==after.y);
    ui.key(Key::Confirm,m,social,activity,1300); assert(ui.page==Page::Status);
    ui.key(Key::Up,m,social,activity,1400); assert(ui.page==Page::Status && ui.statusClosing);
    assert(ui.statusOffset(1400)==0 && ui.statusSliding(1659));
    assert(!ui.finishStatus(1659) && ui.statusOffset(1660)==-92);
    assert(ui.finishStatus(1660) && ui.page==Page::Home);
    ui.openStatus(2000); int partial=ui.statusOffset(2040);
    ui.key(Key::Up,m,social,activity,2040); assert(ui.statusOffset(2040)==partial);
    assert(ui.finishStatus(2300));
    ui.openStatus(0xfffffff0u); assert(ui.statusOffset(0xfffffff0u)==-92 && ui.statusOffset(244)==0);
  }
  {
    Ui ui; ui.openMenu(MenuTab::Care); ui.cursor=5;
    Model before=m;
    ui.key(Key::Right,m,social,activity,1000);
    assert(ui.menu==MenuTab::Other && ui.cursor==3 && ui.previousMenu==MenuTab::Care && ui.previousCursor==5);
    assert(ui.menuSliding(1000) && ui.menuOffset(1000)==320);
    int previous=320;
    for(unsigned dt=0;dt<=260;++dt) {
      int offset=ui.menuOffset(1000+dt); assert(offset<=previous && offset>=0); previous=offset;
    }
    assert(!ui.menuSliding(1260) && !memcmp(&m,&before,sizeof(m)));
    ui.key(Key::Left,m,social,activity,2000);
    assert(ui.menu==MenuTab::Care && ui.cursor==5 && ui.menuOffset(2000)==-320 && ui.menuOffset(2260)==0);
    social.phase=VisitPhase::Visiting; ui.openMenu(MenuTab::Other); ui.cursor=0;
    ui.key(Key::Left,m,social,activity,3000); assert(ui.menu==MenuTab::Other && !ui.menuSliding(3000));
    social.phase=VisitPhase::Idle;
  }
  {
    Ui ui; CenterButton center;
    auto input=[&](bool down,uint32_t ms) {
      auto action=center.update(down,ms,ui.canGoBack(m,social));
      if(action!=CenterAction::None) ui.key(action==CenterAction::Back ? Key::Back : Key::Confirm,m,social,activity,ms);
    };
    input(true,0); input(true,30); assert(ui.page==Page::Menu);
    input(true,900); assert(ui.page==Page::Menu); // The same press cannot go back.
    input(false,910); input(false,940);
    input(true,1000); input(true,1030); input(true,1679);
    assert(ui.page==Page::Menu);
    input(true,1680); assert(ui.page==Page::Home);
    input(true,2000); input(false,2010); input(false,2040);
    assert(ui.page==Page::Home);
    ui.openMenu(MenuTab::Other); ui.cursor=3;
    input(true,3000); input(true,3030); assert(ui.page==Page::Menu);
    input(false,3100); input(false,3130); assert(ui.page==Page::Settings);
  }
  {
    CenterButton center;
    uint32_t start=0xffffff00u;
    assert(center.update(true,start,true)==CenterAction::None);
    assert(center.update(true,start+30,true)==CenterAction::None);
    assert(center.update(false,start+679,true)==CenterAction::None);
    assert(center.update(false,start+709,true)==CenterAction::Confirm);
    assert(center.update(true,start+750,true)==CenterAction::None);
    assert(center.update(true,start+780,true)==CenterAction::None);
    assert(center.update(false,start+1430,true)==CenterAction::None);
    assert(center.update(false,start+1460,true)==CenterAction::Back);
    assert(center.update(true,start+1500,true)==CenterAction::None);
    assert(center.update(true,start+1530,true)==CenterAction::None);
    center.cancel();
    assert(center.update(true,start+2200,true)==CenterAction::None);
    assert(center.update(false,start+2210,true)==CenterAction::None);
    assert(center.update(false,start+2240,true)==CenterAction::None);
  }
  {
    Ui ui; CenterButton center; DisplayIdle idle; idle.begin(0); idle.update(60000,false);
    auto input=[&](bool down,uint32_t ms) {
      auto action=center.update(down,ms,ui.canGoBack(m,social));
      if(!idle.update(ms,center.down())) center.cancel();
      else if(action==CenterAction::Confirm) ui.key(Key::Confirm,m,social,activity,ms);
    };
    input(true,60010); input(true,60040); input(true,62000);
    input(false,62010); input(false,62040); assert(ui.page==Page::Home && !idle.asleep);
    input(true,63000); input(true,63030); assert(ui.page==Page::Menu);
  }
  std::puts("PASS: long press Back, short press confirm, status slide and wake input safety");
}
