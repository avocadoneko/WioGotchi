#pragma once
namespace gopher {
constexpr unsigned CreditsPages=3;
constexpr const char* CreatorName="avocadoneko";
inline const char* creditTitle(unsigned page) {
  static const char* const titles[]={"せいさくしゃ","Go Gopher","Assets & Font"};
  return titles[page%CreditsPages];
}
// Source: https://go.dev/brand and https://go.dev/blog/gopher
inline const char* creditLine(unsigned page,unsigned line) {
  static const char* const lines[CreditsPages][8]={
    {CreatorName,"","","","","","",""},
    {"The Go gopher was designed","by Renée French.","","CC BY 4.0",
     "go.dev/blog/gopher","creativecommons.org/licenses/","by/4.0/",""},
    {"DOT ILLUST / nko","dot-illust.net","","M PLUS Rounded 1c Medium",
     "The Rounded M+ Project Authors","SIL Open Font License 1.1","openfontlicense.org",""}
  };
  return lines[page%CreditsPages][line%8];
}
}
