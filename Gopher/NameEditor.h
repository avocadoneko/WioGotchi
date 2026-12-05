#pragma once
#include "Model.h"
namespace gopher {
enum class NameSelection : uint8_t { Letter, Tab, Erase, Confirm };
struct NameEditor {
  static constexpr unsigned TabCount=4,Columns=8;
  char value[17]="gopher";
  NameSelection selection=NameSelection::Letter;
  unsigned group=0,cell=0;
  static const char* letters(unsigned group) {
    static const char* groups[]={"abcdefghijklmnopqrstuvwxyz","ABCDEFGHIJKLMNOPQRSTUVWXYZ","0123456789","!\"#$%&'()*+,-./:;<=>?@[\\]^_`{|}~"};
    return group<TabCount ? groups[group] : "";
  }
  static const char* tab(unsigned group) {
    static const char* labels[]={"abc","ABC","123","!?"};
    return labels[group<TabCount ? group : 0];
  }
  void begin(const char* current) {
    *this=NameEditor(); strncpy(value,current,16); value[16]=0;
  }
  void move(int dx,int dy) {
    switch(selection) {
      case NameSelection::Tab:
        if(dx) { group=unsigned(clamp(int(group)+dx,0,int(TabCount)-1)); cell=group*Columns/TabCount; }
        if(dy>0) selection=NameSelection::Letter;
        break;
      case NameSelection::Letter: {
        int count=strlen(letters(group));
        if(dx && count) cell=unsigned((int(cell)+dx+count)%count);
        if(dy<0) {
          if(cell<Columns) selection=NameSelection::Tab;
          else cell-=Columns;
        } else if(dy>0) {
          if(cell+Columns<unsigned(count)) cell+=Columns;
          else selection=cell%Columns<Columns/2 ? NameSelection::Erase : NameSelection::Confirm;
        }
        break;
      }
      case NameSelection::Erase:
      case NameSelection::Confirm:
        if(dx) selection=dx<0 ? NameSelection::Erase : NameSelection::Confirm;
        if(dy<0) selection=NameSelection::Letter;
        break;
    }
  }
  bool insert() {
    unsigned length=strlen(value);
    const char* groupLetters=letters(group);
    if(length>=16 || cell>=strlen(groupLetters)) return false;
    value[length]=groupLetters[cell]; value[length+1]=0; return true;
  }
  void erase() {
    unsigned length=strlen(value);
    if(length) value[length-1]=0;
  }
};
}
