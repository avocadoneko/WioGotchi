# WioGotchiの開発

## ビルドと確認

Arduino CLI、Python 3.9以上、C++11コンパイラを使用します。ドット絵素材の初回変換とプレビューのPNG生成にPillowが必要です。素材は [準備手順と出典](assets.md) に従って取得・変換します。準備後のビルドに画像ツールは不要です。

```sh
arduino-cli core update-index --additional-urls https://files.seeedstudio.com/arduino/package_seeeduino_boards_index.json
arduino-cli core install Seeeduino:samd@1.8.6 --additional-urls https://files.seeedstudio.com/arduino/package_seeeduino_boards_index.json
python3 tools/dev.py deps
python3 tools/make_icons.py --source-dir /path/to/downloads
python3 tools/dev.py test
python3 tools/dev.py build
```

`deps` はSeeed公式ライブラリの固定バージョンをArduino配布元から取得し、SHA-256を検証します。展開先はGit管理外の `.arduino/libraries/` です。ビルド対象は `Gopher/Gopher.ino`、生成物は `firmware/Gopher.ino.bin` です。スクリプトは本体へ書き込みません。

既存のArduino CLI環境も使用できます。

```sh
python3 tools/dev.py build --cli /path/to/arduino-cli --config /path/to/arduino-cli.yaml
python3 tools/dev.py preview --font /path/to/MPLUSRounded1c-Medium.ttf
```

`--font` を省略すると画像シートの見出しだけ英語になります。日本語のゲーム画面は同じです。フォントを追加した場合は `python3 tools/make_font.py /path/to/MPLUSRounded1c-Medium.ttf` で再生成します。ライセンスは [FONT-LICENSE.txt](../FONT-LICENSE.txt) を参照してください。

BluetoothにはrpcBLE対応のRTL8720DNファームウェアが必要です。無線側の更新や2台の組み合わせ確認は今回行っていません。Wi-Fiによる接続・同期処理はありません。[Seeed公式Bluetooth案内](https://wiki.seeedstudio.com/Wio-Terminal-Bluetooth-Overview/)

## 実機の確認

USBシリアル115200bpsで `S` を送ると状態JSON、`P` を送ると320×240の画面PPMを返します。`S`・`P` は育成状態を変更しません。所有者用の保守コマンド `M` は、ユーザー名が `avocadoneko` で時計合わせ中・演出中でない場合だけ、現在の世代の進化用活動時間4日分を消去し、本体とSDへ保存します。ほかの育成記録は保持します。管理画面からは実行できません。`G` は所有者で持ち物が空の場合だけ、このは・こいしを1個ずつ追加して窓際に飾る試遊用コマンドです。通常の新規ゲームや世代交代・起動時には実行せず、持ち物があると追加できません。

状態JSONには `sdMounted`、`sdBackupOk`、`sdRevision`、`sdError`、`sdDirectory`、`restoredFromSD` も含みます。`sdBackupOk` はカードの初期化だけでなく、バックアップの書き込み・CRC照合の成功を表します。

`roomX`・`roomY` は部屋での描画位置、`roomMoving` は歩行中かを表し、育成やセーブの内容を変更せず確認できます。

`clockNeedsInput` が `true` の間は、時計合わせの確定待ちで育成計算・保存を保留しています。

加速度の実測は `accelX/Y/Z`（g）、`motionDelta`、現在の1分の動きの検出回数 `motionSamples`、直前の1分の `lastMotionSamples`・`lastMinuteMoving` で確認できます。これらの回数は睡眠の動きにも使う生の検出で、進化用の連続判定とは別です。`continuousMotionMillis` は現在の連続時間、`movementMinutes` は保存済みの進化用活動時間です。`lightRaw`・`soundRaw` が光の12bit値と音の振幅差、`lightLevel`・`soundLevel` が画面と同じ0〜100の目安です。

内蔵加速度センサーは専用の2本のピンで読み、応答待ちを2msで打ち切ります。初期化前に通信を復旧し、失敗中もゲームを続けながら5秒ごとに再接続します。25Hz・±2gと従来の加速度換算を保ち、失敗した読み取りを活動として数えません。[LIS3DHのデータシート](https://www.st.com/resource/en/datasheet/lis3dh.pdf)

`food`・`joy`・`poop`・`schema` でパラメータと保存形式も確認できます。現在の形式7は20,856バイトで、形式6と同じ長さ、形式2〜5の20,808バイトの保存も読み込めます。形式2では古いうんちの個数・たまごの発見済みフラグを変換し、形式3では退治の待ち時間を前回の挑戦から30分→10分へ変換します。形式4以前からは虫の数を保って増加の時間を数え直し、形式5では途中の時間も復元します。形式6では末尾に世代共通のおたからを追加し、形式7は末尾の空き4バイトを自己ベストに使います。旧形式からの更新時だけ自己ベストを0にし、おたからは維持します。`catchBest`・`catchScore`・`catchPlayer`・`page`・`round` で新ゲームも読み取り専用で確認できます。`illnessRiskMinutes`・`bugGrowthMinutes` で病気のリスクと増加までの経過分を確認できます。本体・SDともに個体、設定、世代、履歴を引き継ぎます。

確認用ビルドでは `0`〜`9` で姿の確認画面、`J` でポーズ切り替え、`C` でクレジット、`N` で次のクレジットページ、`X` で元の画面へ戻せます。これらも個体や設定を書き換えず、表示だけを切り替えます。保存の検証用に `W` は現在の状態を保存します。

確認用の育成記録を通常版へ引き継ぐ場合は、確認用ビルドのまま `W` で保存してから `R` を送ります。`normalCopyOk: true` を確認したあと、`QuickLifecycle=false` でビルドし直して書き込みます。現在の段階は通常の期間を最初から数え、世代・個体の状態・設定・履歴は保持します。天使は天使のまま引き継ぎます。通常版では `R` や確認用の操作は受け付けません。

## コードの構成

| ファイル | 役割 |
| --- | --- |
| `Gopher/Model.h` | 育成、時間、病気、進化、履歴 |
| `Gopher/Ui.h` / `NameEditor.h` | メニュー、名前キーボード、画面遷移 |
| `Gopher/Render.h` / `Art.h` | 日本語UI、ドット絵としぐさ |
| `Gopher/Drawing.h` / `RoomArt.h` | 共通の描画、家具とPCの状態別アニメーション |
| `Gopher/Souvenirs.h` / `SouvenirArt.h` / `SouvenirSprites.h` | 世代共通の収集、個数と配置、窓際と一覧の描画 |
| `Gopher/SeasonalRoom.h` | 日付と時間に応じた季節の飾り・桜吹雪・雨・満月 |
| `Gopher/RoomMotion.h` | 部屋での歩行・停止と、睡眠時も共通の描画サイズ |
| `Gopher/BalanceArt.h` | バランスゲームの台・足元と姿の回転 |
| `Gopher/Sky.h` | 部屋とゲーム共通の時間帯判定・夕焼けの色 |
| `Gopher/Activities.h` | バランス、息の検出、お世話の演出 |
| `Gopher/Sensors.h` | 3軸の動き判定、周囲の光・音のメーター |
| `Gopher/Accelerometer.h` / `MotionBus.h` | 加速度の取得と、期限付きの内蔵センサー通信 |
| `Gopher/SdBackup.h` / `FileSlots.h` | SDの自動バックアップ、カードの再認識、保存ファイルの保護 |
| `Gopher/Social.h` / `Bluetooth.h` | 交流のルール、BLE通信 |
| `Gopher/Journal.h` / `Hardware.h` | 中断に備えた保存、RTC、実機入出力 |
| `Gopher/Gopher.ino` | 各機能を接続する本体側ループ |

細かな回復量・閾値は仮調整です。息の感度、バランスの遊びやすさ、BLEの安定性、実際に6日間遊んだ感触は実機で調整します。

## 関連資料

- [保存データの手動復旧](../tools/SaveRecovery/README.md)
- [ゲームの仕様](requirements.md)と[検証記録](validation.md)（ゲーム内容の詳細を含みます）
