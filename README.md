# NEKO POCKET — Wio Terminalで育てるねこ

Wio Terminal本体だけで遊べる、日本語の小さな育成ゲームです。ごはん、なでなで、睡眠、おさかなキャッチでねこを育てます。

## 操作

画面を正面から見たときの、上面の3ボタンです。

| 操作 | 遊び方 |
| --- | --- |
| 左ボタン（C） | ごはんをあげる |
| 中央ボタン（B） | 12秒のおさかなキャッチ。もう一度押すと終了 |
| 右ボタン（A） | ねる／おきる |
| 5方向スイッチの左右 | ミニゲーム中にねこを移動する |
| 5方向スイッチの中央押し込み | なでる |
| 5方向スイッチの下 | 手動保存 |

まんぷく・ごきげん・げんきが一定以上の時間を積み重ねると、2分で「わかねこ」、合計10分で「おとなねこ」に育ちます。ねると元気が回復します。お世話不足でも死にません。電源OFFの間は時間が進みません。

## microSDと保存

- SDなしでも起動できます。この場合、電源を切ると最初からになります。
- 公式仕様ではmicroSDは最大16GB。まずFAT32の16GB以下のカードを使ってください。ゲーム自体に必要なデータ容量はごくわずかです。
- 電源を切ってから本体のmicroSDスロットへ直接挿し、再起動します。PC用カードリーダーは本体で遊ぶだけなら不要です。
- このプログラムはカードをフォーマットしません。既存の写真なども削除しません。
- 起動時にSDを認識すると「SD OK」と表示します。15秒ごと、睡眠切替時、ミニゲーム終了時、手動保存時に保存します。
- 画面の「保存中」が消えた後に電源を切ってください。手動保存後の「保存できたにゃ！」も目安です。自動保存だけの場合、最後の約15秒は戻ることがあります。
- カードのルートに `/neko-pocket-0.sav` と `/neko-pocket-1.sav` を交互に書きます。CRC付きの最新の正常データから再開します。
- 片方の保存中に電源が落ちても、もう片方からの復元を試します。ただしカード自体の破損やFATの破損まで保証するものではありません。
- 保存データが両方とも壊れている／非対応形式の場合は「保存エラー」と表示し、自動上書きを止めます。復旧用にカードのファイルをPCへコピーして確認してください。
- カードを抜き差しするときは電源を切ります。途中で挿しても、その起動中には読み込み直しません。

## ビルド

Arduino IDEの追加ボードマネージャーURL:

```text
https://files.seeedstudio.com/arduino/package_seeeduino_boards_index.json
```

1. `Seeed SAMD Boards` 1.8.6をインストールし、ボードは `Seeeduino Wio Terminal` を選択します。
2. 公式の[Seeed_Arduino_FS](https://github.com/Seeed-Studio/Seeed_Arduino_FS)と[Seeed_Arduino_SFUD](https://github.com/Seeed-Studio/Seeed_Arduino_SFUD)をZIPライブラリとしてインストールします。LCDライブラリはボードパッケージ付属のものを使います。
3. `NekoPocket/NekoPocket.ino` を開き、ビルドします。フォントと絵はコードに含まれるのでSDに素材を入れる作業は不要です。
4. シリアルポートを選び書き込みます。現在本体にあるスケッチは置き換わります。

Arduino CLIのFQBNは `Seeeduino:samd:seeed_wio_terminal` です。この作業用に取得したCLI・ボード・ライブラリは、プロジェクトの2階層上の `work/` 内に分離されています。

このPCの作業フォルダでの再ビルド:

```sh
work/tools/arduino-cli compile --config-file work/arduino-cli.yaml \
  --fqbn Seeeduino:samd:seeed_wio_terminal \
  --build-path work/build-neko \
  --output-dir outputs/neko-pocket/firmware \
  outputs/neko-pocket/NekoPocket
```

## 開発用の確認

```sh
clang++ -std=c++11 -Wall -Wextra -Werror -fsanitize=address,undefined \
  tests/game_test.cpp -o /tmp/neko-game-test
/tmp/neko-game-test
clang++ -std=c++11 tests/render_preview.cpp -o /tmp/neko-render
/tmp/neko-render /tmp/neko-preview
```

`tests/render_preview.cpp` は実機と同じ描画関数を使い、ホーム・成長後・睡眠・ミニゲームのPPM画像を生成します。`preview.png` はその4画面の確認画像です。

フォントを追加する場合はPillowとNoto Sans CJK JP Regularを用意し、`tools/make_font.py` を実行します。生成済みフォントのライセンスは `FONT-LICENSE.txt` を参照してください。

シリアル115200bpsで `S` を送ると状態JSON、`P` を送ると画面バッファのPPM画像を出力します。診断コマンドで育成データは変更されません。

## 参考

- [Seeed公式：Wio Terminalの導入・ボード・画面・スイッチ](https://wiki.seeedstudio.com/Wio-Terminal-Getting-Started/)
- [Seeed公式：microSDの対応容量と形式](https://wiki.seeedstudio.com/Wio-Terminal-FS-Overview/)
- Amazon候補：[SanDisk Ultra microSDHC 16GB SDSQUNS-016G](https://www.amazon.co.jp/dp/B074B4P7KD)。2026年11月14日確認時は2,187円・在庫あり。実機でこの型番の動作確認はしていません。

## 確認範囲

成長・睡眠・値の上限下限・全ビットの保存破損検出・ボタンのチャタリング・タイマー周回はホスト上でテスト済み。日本語と4画面の描画は画像で確認済み。Seeed SAMD 1.8.6でビルド済み。

2026年11月14日、接続されたWio Terminal（ATSAMD51x19）のアプリ領域 `0x4000` へ97,872バイトを書き込み、BOSSAの `Verify successful` を確認して再起動しました。元のアプリ領域507,904バイトは `firmware/before-neko-application.bin` にバックアップしています（Git管理対象外）。ブートローダーは変更していません。バックアップからの復元は未検証です。

再起動後、ユーザーが実機でねこの表示を確認しました。USBの製品名 `Seeed Wio Terminal` も検出しています。診断用シリアルポートは未接続のため、USBからの状態取得・画面キャプチャは未確認です。物理ボタンの動作とSD読み書きも未確認です。
