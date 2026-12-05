#pragma once
namespace gopher {
constexpr unsigned CreditsPages=3;
constexpr const char* CreatorName="avocadoneko";
inline const char* creditTitle(unsigned page) {
  static const char* const titles[]={"せいさくしゃ","げんさくしゃ","Assets"};
  return titles[page%CreditsPages];
}
// Source: https://go.dev/brand and https://go.dev/blog/gopher
inline const char* creditLine(unsigned page,unsigned line) {
  static const char* const lines[CreditsPages][8]={
    {CreatorName,"","","","","","",""},
    {"The Go gopher was designed","by Renée French.","","CC BY 4.0",
     "go.dev/blog/gopher","creativecommons.org/licenses/","by/4.0/",""},
    {"DOT ILLUST / nko","dot-illust.net","","素材の再配布・販売は禁止です","","","",""}
  };
  return lines[page%CreditsPages][line%8];
}
}
