# 旧ねこ版の開発・実機記録

Gopher版へ移行する前の記録です。以下のファイル名・画像・仕様・確認結果は旧版のもので、旧ソースはコミット e200668 以前から参照できます。実機画像は `legacy-device-screen.png` に保存しています。

# WioGotchi — Wio Terminalの育成ゲーム

Wio Terminal本体だけで遊べる、日本語の小さな育成ゲームです。ごはん、なでなで、睡眠、おさかなキャッチでねこを育てます。内蔵ブザーの効果音と、内蔵加速度センサーによる傾き操作に対応しています。

## 操作

画面を正面から見たときの、上面の3ボタンです。

| 操作 | 遊び方 |
| --- | --- |
| 左ボタン（C） | ごはんをあげる |
| 中央ボタン（B） | 12秒のおさかなキャッチ。もう一度押すと終了 |
| 右ボタン（A） | ねる／おきる |
| 本体を左右に傾ける | ミニゲーム中にねこを移動する |
| 5方向スイッチの左右 | 傾き操作が無効のときにねこを移動する |
| 5方向スイッチの中央押し込み | なでる。ミニゲーム中は傾きの持ち方を設定し直す |
| 5方向スイッチの下 | 手動保存 |
| 5方向スイッチの上 | 効果音のオン／オフ。画面上部の `ON`／`--` でも確認できる |
| 5方向スイッチの上を1秒長押し | 画面の明るさを100% → 60% → 30% → 10% → 100%の順に切り替える |

最初の魚キャッチでは「まっすぐ持ってね」の間に本体を普段遊ぶ角度で静かに持ち、次に「右に傾けてね」に合わせて右へ少し傾けます。その後は右に傾けると右、左に傾けると左、元の持ち方へ戻すと中央へ動きます。持ち方を設定している間は制限時間が進みません。2回目以降は同じ設定で始まります。持ち方を変えたらミニゲーム中に中央を押し直してください。センサーが認識されない、読み値が異常、または持ち方の設定が12秒で終わらない場合は、左右スイッチで遊べます。

効果音は、ごはん・なでる・ねる／おきる・ミニゲーム開始／終了・魚キャッチ成功・成長で鳴ります。短い電子音で、ねこの録音音声ではありません。音のオン／オフはその起動中だけ有効で、再起動するとオンに戻ります。

画面の明るさは上方向の長押し1回につき1段階下がり、最も暗い10%の次は100%に戻ります。ホーム画面では変更時の設定を `LCD 60%` のように表示します。短押しの音切替は指を離したときに動き、長押しでは音は切り替わりません。明るさはミニゲーム中や睡眠中でも変更できます。明るさの設定は再起動すると100%に戻ります。

バックライトはPWMで調整します。効果音が使うTC0と競合しないよう、明るさにはTC1を使います。

ボタン・5方向スイッチを1分間操作しないと、自動で画面が消えます。どれかのボタンや5方向スイッチを押すと、消灯前に選んだ明るさで復帰します。復帰のための操作は、長押しも含めて画面を戻すだけに使い、すべてのボタンを離すまでお世話・音切替・明るさ変更は行いません。画面が消えている間も育成と自動保存は続きます。本体の傾きやUSB診断は消灯タイマーをリセットしません。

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
2. 公式の[Seeed_Arduino_FS](https://github.com/Seeed-Studio/Seeed_Arduino_FS)、[Seeed_Arduino_SFUD](https://github.com/Seeed-Studio/Seeed_Arduino_SFUD)、[Seeed_Arduino_LIS3DHTR](https://github.com/Seeed-Studio/Seeed_Arduino_LIS3DHTR)をZIPライブラリとしてインストールします。LCDライブラリはボードパッケージ付属のものを使います。
3. `NekoPocket/NekoPocket.ino` を開き、ビルドします。フォントと絵はコードに含まれるのでSDに素材を入れる作業は不要です。
4. シリアルポートを選び書き込みます。現在本体にあるスケッチは置き換わります。

Arduino CLIのFQBNは `Seeeduino:samd:seeed_wio_terminal` です。

このフォルダのルートから再ビルド:

```sh
arduino-cli compile \
  --fqbn Seeeduino:samd:seeed_wio_terminal \
  --build-path build \
  --output-dir firmware \
  NekoPocket
```

このPCで以前の会話中に用意した環境は `/Users/natsuho.ide/Documents/Codex/2026-11-14/w/work/` にあります。その環境を使う場合は、このフォルダのルートから次を実行します。

```sh
/Users/natsuho.ide/Documents/Codex/2026-11-14/w/work/tools/arduino-cli compile \
  --config-file /Users/natsuho.ide/Documents/Codex/2026-11-14/w/work/arduino-cli.yaml \
  --fqbn Seeeduino:samd:seeed_wio_terminal \
  --build-path build/arduino \
  --output-dir build/firmware \
  NekoPocket
```

コードとGit履歴は「Wio Terminalで育成ゲームを作る」の会話で作成した `outputs/neko-pocket/` から取り込んでいます。Arduinoのスケッチ名とフォルダ名は `NekoPocket` のままです。

## 開発用の確認

```sh
clang++ -std=c++11 -Wall -Wextra -Werror -fsanitize=address,undefined \
  tests/game_test.cpp -o /tmp/neko-game-test
/tmp/neko-game-test
clang++ -std=c++11 -Wall -Wextra -Werror -fsanitize=address,undefined \
  tests/display_idle_test.cpp -o /tmp/neko-display-idle-test
/tmp/neko-display-idle-test
clang++ -std=c++11 tests/render_preview.cpp -o /tmp/neko-render
/tmp/neko-render /tmp/neko-preview
```

`tests/render_preview.cpp` は実機と同じ描画関数を使い、ホーム・成長後・睡眠・ミニゲームのPPM画像を生成します。`preview.png` はその4画面の確認画像です。

フォントを追加する場合はPillowとNoto Sans CJK JP Regularを用意し、`tools/make_font.py` を実行します。生成済みフォントのライセンスは `FONT-LICENSE.txt` を参照してください。

シリアル115200bpsで `S` を送ると状態JSON、`P` を送ると画面バッファのPPM画像を出力します。診断コマンドで育成データは変更されません。

状態JSONの `displayAsleep` は画面の自動消灯、`idleMs` は最後のボタン操作からの時間、`brightness` は実際のバックライト設定（消灯中は0）です。`care` と `sound` では、復帰操作でお世話や音切替が起きていないことを確認できます。

## 参考

- [Seeed公式：Wio Terminalの導入・ボード・画面・スイッチ](https://wiki.seeedstudio.com/Wio-Terminal-Getting-Started/)
- [Seeed公式：microSDの対応容量と形式](https://wiki.seeedstudio.com/Wio-Terminal-FS-Overview/)
- [Seeed公式：内蔵ブザー](https://wiki.seeedstudio.com/Wio-Terminal-Buzzer/)
- [Seeed公式：内蔵加速度センサー](https://wiki.seeedstudio.com/Wio-Terminal-IMU-Basic/)
- [Seeed公式：画面とバックライトの明るさ制御](https://wiki.seeedstudio.com/Wio-Terminal-LCD-Basic/#controlling-brightness-of-the-lcd-backlight)
- Amazon候補：[SanDisk Ultra microSDHC 16GB SDSQUNS-016G](https://www.amazon.co.jp/dp/B074B4P7KD)。2026年11月14日確認時は2,187円・在庫あり。実機でこの型番の動作確認はしていません。

## 確認範囲

成長・睡眠・値の上限下限・全ビットの保存破損検出・ボタンのチャタリング・タイマー周回はホスト上でテスト済み。日本語と4画面の描画は画像で確認済み。Seeed SAMD 1.8.6でビルド済み。

2026年11月14日、接続されたWio Terminal（ATSAMD51x19）のアプリ領域 `0x4000` へ97,872バイトを書き込み、BOSSAの `Verify successful` を確認して再起動しました。元のアプリ領域507,904バイトは `firmware/before-neko-application.bin` にバックアップしています（Git管理対象外）。ブートローダーは変更していません。バックアップからの復元は未検証です。

初版の再起動後、ユーザーが実機でねこの表示を確認しました。初版書き込み直後は診断用シリアルポートに接続できませんでしたが、後のUSB抜き差しで再接続できました。

効果音・傾き操作の更新版はSeeed SAMD 1.8.6でビルド済みです。傾きの持ち方設定・センサー軸や符号が変わった場合の左右操作・中立位置の手ぶれ・不正なセンサー値はホスト上のテストを通過しています。

2026年11月14日、更新版102,832バイトを同じWio Terminalへ書き込み、`Verify successful` を確認して再起動しました。USB診断でゲーム名・SD未挿入・保存エラーなしを取得し、時間とフレーム数が進むことを確認しました。実機の画面バッファを `device-screen.png` に保存して、日本語・ねこ・音オン表示を確認しています。実際の効果音・傾き操作・SD読み書きは未確認です。

その後、ゲーム名と画面タイトルを `WioGotchi` に変更しました。名称変更版はビルドとプレビュー画像の確認まで完了しています。本体がUSB接続されていないため未書き込みです。`device-screen.png` は名称変更前の実機記録で、`preview.png` が現在のタイトルです。既存の保存データを引き継ぐため、保存ファイル名と保存形式は維持しています。

明るさ調整を追加した版は、短押しと長押しの分離・長押しの1回だけの発火・チャタリング・時刻の周回をホスト上でテストし、Seeed SAMD 1.8.6でビルド済みです。

2026年11月14日、明るさ調整版103,456バイトを同じWio Terminalのアプリ領域 `0x4000` へ書き込み、`Verify successful` を確認して再起動しました。USB診断で `wiogotchi-v1`、明るさの設定値が60%から30%へ変化すること、ゲームの時間とフレーム数が進むこと、保存エラーがないことを確認しています。SDは未挿入でした。実際の明るさの見え方と、調光中の効果音は未確認です。

2026年11月14日、自動消灯版を書き込み、無操作59,882msでは画面オン、60,391msでは `displayAsleep: true`・明るさ0となることをUSB診断で確認しました。消灯中もゲームの時間とフレーム数が進むことを確認し、ユーザーがボタン操作で画面が戻ることを確認しています。消灯境界・タイマー更新・復帰操作の抑止・長押し・時刻の周回はホスト上でもテスト済みです。SD未挿入のため、消灯中のSD保存は実機未確認です。

続けて左上の `WioGotchi` の `W` と `i` が重なる字間を修正しました。最終版103,888バイトを本体へ書き込み、`Verify successful` と再起動後のゲーム動作、画面バッファ上でタイトルが重ならず読めることを確認しています。`preview.png` も現在の字間に更新しています。
