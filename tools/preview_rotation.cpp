#include "../tests/canvas.h"
#include "../Gopher/Render.h"
#include "../Gopher/RotationAnimation.h"
#include <vector>
using namespace gopher;
int main(int argc,char** argv) {
  std::string root=argc>1 ? argv[1] : "build/rotation/frame";
  Canvas canvas;
  Model model; model.begin(clockTimestamp(2026,11,22,12),1234,1);
  model.settings.configured=1; model.pet.stage=Stage::Adult; model.pet.form=Form::Happy;
  Ui ui; Social social; Activity activity;
  ui.roomMotion.update(model,0); render(canvas,model,ui,social,activity,0);
  std::vector<uint8_t> source(320*240);
  for(int y=0;y<240;++y) for(int x=0;x<320;++x) {
    uint16_t color=canvas.pixels[y][x];
    source[y*320+x]=uint8_t(((color&0xe000)>>8)|((color&0x0700)>>6)|((color&0x0018)>>3));
  }
  uint8_t row[320];
  for(unsigned step=0;step<=20;++step) {
    RotationFrame frame(float(step)/20);
    for(int y=0;y<240;++y) {
      frame.row(source.data(),y,row);
      for(int x=0;x<320;++x) {
        uint8_t c=row[x]; const uint8_t blue[]={0,11,21,31};
        canvas.pixels[y][x]=uint16_t(((c&0xe0)<<8)|((c&0xc0)<<5)|((c&0x1c)<<6)|((c&0x1c)<<3)|blue[c&3]);
      }
    }
    canvas.save((root+"-"+std::to_string(step)+".ppm").c_str());
  }
}
