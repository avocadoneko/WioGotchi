# 季節の飾り・動画確認用

2026-11-17。各月8秒・12fpsのMP4。飾りを確認しやすいようGopherは表示していない。部屋とPCは本体と同じ描画を使うが、季節の飾りは `tools/seasonal_room.h` の確認専用で、本体のファームウェアには含めていない。

- `monthly-tour.mp4`：1〜12月を順番に見る96秒の動画
- `all-months.mp4`：12か月を同時に見る8秒の動画
- `month-01.mp4`〜`month-12.mp4`：月ごとの動画
- 同じ名前のPNG：各動画の途中の静止画

| 月 | 飾り・演出 |
| --- | --- |
| 1 | 鏡餅と橙 |
| 2 | チョコレートとハート |
| 3 | お雛様と屏風 |
| 4 | 桜を生けた花瓶、窓の外の桜吹雪 |
| 5 | 兜 |
| 6 | 窓の外の雨、跳ねるカエル |
| 7 | 短冊が揺れる七夕の笹 |
| 8 | すいか・麦わら帽子・揺れる風鈴 |
| 9 | お月見団子とすすき |
| 10 | ハロウィンのかぼちゃ |
| 11 | 紅葉・本・湯気のあるマグカップ |
| 12 | 灯りがきらめくクリスマスツリー。12月1〜25日だけ表示し、26日以降は置かない |

再生成はmacOSとPillow、`build/MPLUSRounded1c-Medium.ttf` が必要。

```sh
mkdir -p build/seasons
clang++ -std=c++11 -Wall -Wextra -Werror -fsanitize=address,undefined tools/preview_seasons.cpp -o build/preview-seasons
build/preview-seasons
/path/to/python-with-pillow tools/preview_seasons.py
```

PNGを最近傍で拡大し、macOSのAVFoundationでH.264へ変換する。月ごとの動画は960×768px、一覧は1920×2080px。
