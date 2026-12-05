#pragma once
#include <stdint.h>
namespace gopher {
constexpr unsigned ClockMinYear=2024,ClockMaxYear=2063;
inline bool leapYear(unsigned year) { return year%4==0 && (year%100!=0 || year%400==0); }
inline unsigned monthDays(unsigned year,unsigned month) {
  static const uint8_t days[]={31,28,31,30,31,30,31,31,30,31,30,31};
  return days[month-1]+unsigned(month==2 && leapYear(year));
}
inline uint32_t clockTimestamp(unsigned year,unsigned month,unsigned day,unsigned hour=0,unsigned minute=0) {
  uint32_t days=0;
  for(unsigned y=2000;y<year;++y) days+=365+unsigned(leapYear(y));
  for(unsigned m=1;m<month;++m) days+=monthDays(year,m);
  return 946684800u+(days+day-1)*86400u+hour*3600u+minute*60u;
}
inline bool validClock(uint32_t stamp) {
  return stamp>=clockTimestamp(ClockMinYear,1,1) && stamp<clockTimestamp(ClockMaxYear+1,1,1);
}
struct ClockEditor {
  static constexpr unsigned ConfirmField=5;
  unsigned year=ClockMinYear,month=1,day=1,hour=0,minute=0,field=3;
  void begin(uint32_t stamp) {
    if(!validClock(stamp)) stamp=clockTimestamp(ClockMinYear,1,1);
    unsigned days=(stamp-946684800u)/86400u;
    year=2000; while(days>=365+unsigned(leapYear(year))) { days-=365+unsigned(leapYear(year)); ++year; }
    month=1; while(days>=monthDays(year,month)) { days-=monthDays(year,month); ++month; }
    day=days+1; hour=stamp/3600%24; minute=stamp/60%60; field=3;
  }
  void move(int direction) {
    if(direction<0 && field>0) --field;
    if(direction>0 && field<ConfirmField) ++field;
  }
  void adjust(int direction) {
    if(field==0) year=ClockMinYear+unsigned((int(year-ClockMinYear)+direction+int(ClockMaxYear-ClockMinYear+1))%int(ClockMaxYear-ClockMinYear+1));
    if(field==1) month=1+unsigned((int(month)-1+direction+12)%12);
    if(field==2) day=1+unsigned((int(day)-1+direction+int(monthDays(year,month)))%int(monthDays(year,month)));
    if(field==3) hour=unsigned((int(hour)+direction+24)%24);
    if(field==4) minute=unsigned((int(minute)+direction+60)%60);
    unsigned limit=monthDays(year,month); if(day>limit) day=limit;
  }
  uint32_t timestamp() const { return clockTimestamp(year,month,day,hour,minute); }
};
}
