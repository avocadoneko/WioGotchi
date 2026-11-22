#pragma once
#include "Model.h"
namespace gopher {
enum class NameFocus : uint8_t { Text, Tabs, Keys };
struct NameEditor {
  static constexpr unsigned ConfirmTab=4,EraseTab=5,TabCount=6;
  char value[17]="gopher";
  NameFocus focus=NameFocus::Keys;
  unsigned group=0, cell=0, position=0;
  bool replace=true;
  static const char* letters(unsigned group) {
    static const char* groups[]={"abcdefghijklmnopqrstuvwxyz","ABCDEFGHIJKLMNOPQRSTUVWXYZ","0123456789","!\"#$%&'()*+,-./:;<=>?@[\\]^_`{|}~"};
    return group<4 ? groups[group] : "";
  }
  static const char* tab(unsigned group) {
    static const char* labels[]={"abc","ABC","123","!?","きめる","けす"};
    return labels[group<TabCount ? group : 0];
  }
  void begin(const char* current) {
    *this=NameEditor(); strncpy(value,current,16); value[16]=0; position=strlen(value);
  }
  void move(int dx,int dy) {
    if(focus==NameFocus::Text) {
      if(dx) { replace=false; position=unsigned(clamp(int(position)+dx,0,int(strlen(value)))); }
      if(dy>0) focus=NameFocus::Tabs;
      return;
    }
    if(focus==NameFocus::Tabs) {
      unsigned count=TabCount;
      if(dx) { group=unsigned((int(group)+dx+int(count))%int(count)); cell=0; }
      if(dy<0) focus=NameFocus::Text;
      if(dy>0 && group<4) focus=NameFocus::Keys;
      return;
    }
    unsigned count=strlen(letters(group));
    if(!count) return;
    if(dx) cell=unsigned((int(cell)+dx+int(count))%int(count));
    if(dy<0) { if(cell<8) focus=NameFocus::Tabs; else cell-=8; }
    if(dy>0) { if(cell+8<count) cell+=8; else cell=cell%8<count ? cell%8 : 0; }
  }
  bool insert() {
    if(group>=4 || cell>=strlen(letters(group))) return false;
    if(replace) { value[0]=0; position=0; replace=false; }
    unsigned length=strlen(value);
    if(length>=16) return false;
    memmove(value+position+1,value+position,length-position+1);
    value[position++]=letters(group)[cell]; return true;
  }
  void erase() {
    if(replace) { value[0]=0; position=0; replace=false; return; }
    if(position) { memmove(value+position-1,value+position,strlen(value+position)+1); --position; }
  }
};
}
