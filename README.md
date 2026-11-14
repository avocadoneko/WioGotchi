# Gopherを育てるゲーム

Wio TerminalでGopherと暮らす育成ゲームの開発版です。ゲーム名は未定です。約6日の成長、お世話、バグ退治、傾きのミニゲーム、夜の睡眠、世代の記録を実装しています。Bluetoothのおでかけも組み込みましたが、2台での実機確認はこれからです。

![画面プレビュー](preview.png)

ファームウェアと同じ描画関数から生成した画面です。Gopher版の起動は本体で確認済みです。水色のUI、名前のキーボード、最初のぷろろーぐと睡眠のやくそくを追加しています。実機の確認状況は [検証記録](docs/validation.md) に記載しています。

## 操作

最初は、家でたまごを見つける短いぷろろーぐから始まります。「おなまえは？」でユーザー名を入力し、「いっしょに やくそく」で目的を伝えてから、ねる・おきる時刻を決めます。Gopherと約束の時間に寝起きして、プレイヤー自身も健康な毎日を過ごすための設定です。ユーザー名は英数字・記号の1〜16文字です。Wi-Fi接続、時刻の手入力、microSDカードは不要です。

| 操作 | 動作 |
| --- | --- |
| 上面左ボタン | 部屋ではじょうたい、それ以外では戻る／終了する |
| 上面中央ボタン／5方向スイッチ押し込み | 決定 |
| 上面右ボタン | メニューを開く／部屋に戻る |
| 5方向スイッチ | 項目を選ぶ |
| 本体を左右に傾ける | バランスゲーム |
| 内蔵マイクへ1回息を吹く | なおす（虫を飛ばす） |

画面上の左側約200pxに並ぶ3つのボタン案内は、本体と同じ左・中央・右の順です。アルファベットを使わず、その画面の役割を表示します。操作しないボタンは薄く表示します。

名前は画面下半分の文字一覧から5方向スイッチで選び、上面中央ボタンで1文字入力します。左ボタンで削除、右ボタンで名前を確定します。一覧の上にあるタブで小文字・大文字・数字・記号を切り替え、さらに上へ進むと入力済みの文字間へカーソルを動かせます。設定から開いた場合は「やめる」で取り消せます。睡眠時刻は5方向スイッチの左右で項目、上下で15分ずつ変更します。

普段は部屋とGopherを大きく表示。部屋で左ボタンを押すと、右半分のパネルでおなか・けんこう・なつきど・ごきげんを4段階のアイコンで確認できます。お世話は2〜3時間ごとが目安です。寝ている間はお世話不要で、睡眠時刻の変更は世代交代時だけです。

バランスゲームは3秒待ってから左右に傾け、最長20秒支えます。「なおす」は3秒のあと、虫が高く跳ねたところへ10秒以内に1回息を吹きます。0〜2匹飛ばせて、結果にかかわらず次は30分後です。

ボタンを押すたびに短い操作音が鳴ります。「せってい」から音、自動消灯、明るさ、通信、ユーザー名を変更できます。音をOFFにすると操作音も止まります。自動消灯ありなら1分で画面が消え、どれかのボタンで部屋に戻ります。復帰に使った押し込みはお世話として扱いません。消灯中も育成と保存は続きます。

![お世話の開発プレビュー](docs/gopher-play.png)

![はじめかたの開発プレビュー](docs/gopher-onboarding.png)

## おとなの姿

![8種類のGopher](docs/gopher-forms.png)

育て方で候補を絞り、そこに少し運が加わります。ドラゴーファーは平均10世代に1回程度を目指す特別な姿です。現在の確率は仮調整で、実際の育て方の分布で変わります。

決めたことは [仕様書](docs/requirements.md)、実装範囲と確認状況は [検証記録](docs/validation.md) にまとめています。

## 保存と時刻

本体内の4MB SPIフラッシュの末尾256KBへ、CRC付きの8スロットを順番に保存します。完了印を最後に書き、保存中断や破損時は前の正常な記録へ戻ります。既知のゲームデータか空白の領域だけを使い、別のデータがある領域は消去しません。保存失敗時は画面右上に `!` が出ます。

お世話・設定変更後と5分ごとに保存します。突然の電源断で直近の最大約5分が戻ることがあります。直近128世代、累計64人分の交流相手を保持します。世代が上限に達したら古い世代から入れ替わります。相手が上限に達しても既存の記録は保持しますが、新しい相手は記録できません。

RTCを使い、初回の時刻は日本時間でのビルド日時から開始します。**書き込む直前にビルドしてください。** Wi-Fi同期や手入力を使わないため、完全な電源断でRTCが失われた場合は保存時刻から再開します。電源OFF中の経過時間は保証しません。実時間の睡眠・育成を続ける場合は給電を続け、自動消灯を使います。

旧ねこ版のSD保存は移行せず、新しいゲームとして始まります。旧版の実機確認記録は [以前の記録](docs/legacy-neko.md) に残しています。

## ビルドと確認

Arduino CLI、Python 3.9以上、C++11コンパイラを使用します。ドット絵素材の初回変換とプレビューのPNG生成にPillowが必要です。素材は [準備手順と出典](docs/assets.md) に従って取得・変換します。準備後のビルドに画像ツールは不要です。

```sh
arduino-cli core update-index --additional-urls https://files.seeedstudio.com/arduino/package_seeeduino_boards_index.json
arduino-cli core install Seeeduino:samd@1.8.6 --additional-urls https://files.seeedstudio.com/arduino/package_seeeduino_boards_index.json
python3 tools/dev.py deps
python3 tools/make_icons.py --source-dir /path/to/downloads
python3 tools/dev.py test
python3 tools/dev.py build
```

`deps` はSeeed公式ライブラリの固定バージョンをArduino配布元から取得し、SHA-256を検証します。展開先はGit管理外の `.arduino/libraries/` です。ビルド対象は `Gopher/Gopher.ino`、生成物は `firmware/Gopher.ino.bin` です。スクリプトは本体へ書き込みません。

既存のArduino CLI環境を使う場合:

```sh
python3 tools/dev.py build --cli /path/to/arduino-cli --config /path/to/arduino-cli.yaml
python3 tools/dev.py preview --font /path/to/MPLUSRounded1c-Medium.ttf
```

`--font` を省略すると画像シートの見出しだけ英語になります。日本語のゲーム画面は同じです。フォントを追加した場合は `python3 tools/make_font.py /path/to/MPLUSRounded1c-Medium.ttf` で再生成します。ライセンスは [FONT-LICENSE.txt](FONT-LICENSE.txt) を参照してください。

BluetoothにはrpcBLE対応のRTL8720DNファームウェアが必要です。無線側の更新や2台の組み合わせ確認は今回行っていません。Wi-Fiによる接続・同期処理はありません。[Seeed公式Bluetooth案内](https://wiki.seeedstudio.com/Wio-Terminal-Bluetooth-Overview/)

USBシリアル115200bpsで `S` を送ると状態JSON、`P` を送ると320×240の画面PPMを返します。診断で育成状態は変更しません。

## コードの構成

| ファイル | 役割 |
| --- | --- |
| `Gopher/Model.h` | 育成、時間、病気、進化、履歴 |
| `Gopher/Ui.h` / `NameEditor.h` | メニュー、名前キーボード、画面遷移 |
| `Gopher/Render.h` / `Art.h` | 日本語UI、部屋、ドット絵としぐさ |
| `Gopher/Activities.h` | バランス、息の検出、活動量 |
| `Gopher/Social.h` / `Bluetooth.h` | 交流のルール、BLE通信 |
| `Gopher/Journal.h` / `Hardware.h` | 中断に備えた保存、RTC、実機入出力 |
| `Gopher/Gopher.ino` | 各機能を接続する本体側ループ |

細かな回復量・閾値は仮調整です。息の感度、傾きの軸・難しさ、BLEの安定性、実際に6日間遊んだ感触は実機で調整します。
