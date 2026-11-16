#pragma once
#include <Arduino.h>
#include "Input.h"

namespace gopher {
enum class Sound { Feed, Pet, Sleep, Wake, Catch, Finish, Grow, Start, Click, Clear, Miss };
struct Note { uint16_t hz, ms; };
class Audio {
  const Note* notes=nullptr;
  uint8_t count=0, index=0;
  uint32_t at=0;
  bool initialized=false;
public:
  bool enabled=true;
  void begin() { pinMode(WIO_BUZZER,OUTPUT); digitalWrite(WIO_BUZZER,LOW); }
  void stop() {
    notes=nullptr;
    if(initialized) noTone(WIO_BUZZER);
  }
  void toggle() { enabled=!enabled; if(!enabled) stop(); }
  void play(Sound sound,uint32_t now) {
    if(!enabled) return;
    static const Note feed[]={{784,65},{988,85}}, pet[]={{659,60},{784,90}},
      sleep[]={{659,80},{523,110}}, wake[]={{523,70},{784,90}},
      caught[]={{1047,45}}, finish[]={{784,70},{988,70},{1175,120}},
      grow[]={{523,90},{659,90},{784,90},{1047,170}}, start[]={{659,60},{880,80}}, click[]={{1568,18}},
      clear[]={{784,70},{988,70},{1175,70},{1568,120},{2093,240}}, miss[]={{392,90},{262,160}};
    switch(sound) {
      case Sound::Feed: notes=feed; count=2; break;
      case Sound::Pet: notes=pet; count=2; break;
      case Sound::Sleep: notes=sleep; count=2; break;
      case Sound::Wake: notes=wake; count=2; break;
      case Sound::Catch: notes=caught; count=1; break;
      case Sound::Finish: notes=finish; count=3; break;
      case Sound::Grow: notes=grow; count=4; break;
      case Sound::Start: notes=start; count=2; break;
      case Sound::Click: notes=click; count=1; break;
      case Sound::Clear: notes=clear; count=5; break;
      case Sound::Miss: notes=miss; count=2; break;
    }
    index=0; at=now; initialized=true;
    tone(WIO_BUZZER,notes[0].hz,notes[0].ms);
  }
  void update(uint32_t now) {
    if(!notes || !elapsed(now,at,notes[index].ms+25)) return;
    if(++index==count) { notes=nullptr; return; }
    at=now; tone(WIO_BUZZER,notes[index].hz,notes[index].ms);
  }
};
}
