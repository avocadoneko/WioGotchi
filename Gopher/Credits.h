#pragma once
namespace gopher {
constexpr unsigned CreditsPages=3;
// Source: https://go.dev/brand and https://go.dev/blog/gopher
// Original character attribution is separate from this game's creator.
inline const char* creditLine(unsigned page,unsigned line) {
  static const char* const lines[CreditsPages][8]={
    {"せいさく avocadoneko","げんさく Go Gopher","Renee French / CC BY 4.0",
     "go.dev/blog/gopher","creativecommons.org/licenses/","by/4.0/",
     "ドットえ・すがたを","アレンジしています"},
    {"ドットえそざい","DOT ILLUST / nko","dot-illust.net","dot-illust.net/terms/",
     "メニュー・へやなどに しよう","ゲームに あわせて","サイズを へんこう",""},
    {"フォント","M PLUS Rounded 1c Medium","The Rounded M+ Project Authors",
     "SIL Open Font License 1.1","openfontlicense.org","ひつような もじを",
     "ビットマップに へんこう",""}
  };
  return lines[page%CreditsPages][line%8];
}
}
