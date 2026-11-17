# 季節の飾り・動画確認用

2026-11-17。各月8秒・12fpsのMP4。飾りを確認しやすいようGopherは表示していない。部屋とPCは本体と同じ描画を使うが、季節の飾りは `tools/seasonal_room.h` の確認専用で、本体のファームウェアには含めていない。

追加の棚や台は置かず、既存の壁の本棚の右側を差し替える。同じ昼の部屋で比較できるようにし、2月・7月はデフォルト、8月は窓の横の風鈴、11月は鉢の色だけを変更する。

- `monthly-tour.mp4`：1〜12月を順番に見る96秒の動画
- `all-months.mp4`：12か月を同時に見る8秒の動画
- `month-01.mp4`〜`month-12.mp4`：月ごとの動画
- 同じ名前のPNG：各動画の途中の静止画

| 月 | 飾り・演出 |
| --- | --- |
| 1 | 棚の上の小さい鏡餅と橙 |
| 2 | デフォルトのまま |
| 3 | 積んだ本と鉢の場所に小さいお雛様 |
| 4 | 鉢を桜に差し替え、窓の外に少量の花びらが不揃いに流れる |
| 5 | 積んだ本と鉢の代わりに兜 |
| 6 | 細かな雨粒、棚の上の横向きのカエルが小さく跳ねる |
| 7 | デフォルトのまま |
| 8 | 棚はそのままで、窓の右横に揺れる風鈴 |
| 9 | 棚の上に小さいお月見餅 |
| 10 | 棚の上に丸みのあるカボチャ |
| 11 | 元の植木鉢の色だけを赤く変更 |
| 12 | 棚の上に小さいクリスマスツリー。12月1〜25日だけ表示し、26日以降は元の鉢に戻す |

再生成はmacOSとPillow、`build/MPLUSRounded1c-Medium.ttf` が必要。

```sh
mkdir -p build/seasons
clang++ -std=c++11 -Wall -Wextra -Werror -fsanitize=address,undefined tools/preview_seasons.cpp -o build/preview-seasons
build/preview-seasons
/path/to/python-with-pillow tools/preview_seasons.py
```

PNGを最近傍で拡大し、macOSのAVFoundationでH.264へ変換する。月ごとの動画は960×768px、一覧は1920×2080px。
