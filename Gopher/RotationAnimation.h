#pragma once
#include <stdint.h>
#include <math.h>
namespace gopher {
// Inverse-map the existing RGB332 screen, one scanline at a time. No second
// framebuffer or per-pixel floating point is needed on the 192 KB SAMD51.
struct RotationFrame {
  static constexpr int Width=320, Height=240, Unit=65536;
  int32_t cosine=Unit, sine=0;
  RotationFrame(float progress,bool returning=false) {
    float t=fmaxf(0,fminf(1,progress));
    float eased=t*t*(3-2*t);
    float angle=eased*3.14159265358979323846f*(returning ? -1 : 1);
    float c=cosf(angle),s=sinf(angle);
    // Fit the turning rectangle inside the LCD, returning to full size at each end.
    float scale=fminf(1,fminf(Width/(Width*fabsf(c)+Height*fabsf(s)),
                             Height/(Width*fabsf(s)+Height*fabsf(c))));
    cosine=int32_t(lroundf(c/scale*Unit)); sine=int32_t(lroundf(s/scale*Unit));
  }
  void row(const uint8_t* source,int y,uint8_t* output) const {
    int32_t sx=((Width-1)*Unit-cosine*(Width-1)+sine*(2*y-(Height-1)))/2+Unit/2;
    int32_t sy=((Height-1)*Unit+sine*(Width-1)+cosine*(2*y-(Height-1)))/2+Unit/2;
    for(int x=0;x<Width;++x,sx+=cosine,sy-=sine) {
      output[x]=sx>=0 && sx<Width*Unit && sy>=0 && sy<Height*Unit
        ? source[(sy/Unit)*Width+sx/Unit] : 0;
    }
  }
};
}
