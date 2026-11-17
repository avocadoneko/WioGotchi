# GOPHER キャッチの確認用動画

2026-11-17。実装前の画面案。Gopherとボタン案内は本体と同じ描画を使い、操作は動画用の自動入力で再現している。本体用ソース・ファームウェア・セーブは変更しない。

- [確認用動画](preview.mp4)：24.55秒、960×816px、20fps、H.264。ゲーム画面は320×240pxを縦横とも3倍で表示し、上の説明と下の傾き表示は動画専用。
- [途中の画像](poster.png)、[動きの流れ](overview.png)。初期のBEST 9も確認用の値。
- GOPHERの6種類を順不同で集める。新しい種類で1点、同じ組の重複はセーフで追加点なし。6種類そろうと次の組へ進む。
- GOPHER以外の文字を拾ったら即終了。取り逃しはセーフ。クリア・制限時間はなく、時間とともに落下速度と出現頻度が上がる。
- 動画はO→G→Oの重複、XとQの見送り、2組の完成、最後のXでの終了を再現し、16点で自己ベストを更新する。文字の消える位置はベビーの絵の上端に合わせる。

再生成にはmacOS、C++11、Pillow、`build/MPLUSRounded1c-Medium.ttf` が必要。

```sh
mkdir -p build/catch-concept
clang++ -std=c++11 -Wall -Wextra -Werror -fsanitize=address,undefined tools/preview_catch.cpp -o build/preview-catch
build/preview-catch
/path/to/python-with-pillow tools/preview_catch.py
```

描画と衝突・得点を1フレームずつ進め、2組以上の完成・重複・不正解の見送り・不正解を拾った終了を確認してからMP4を作る。実際の加速度センサーによる操作感と難易度は、画面案の確認後に実機で調整する。
