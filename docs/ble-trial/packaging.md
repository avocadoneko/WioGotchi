# WioGotchiの配布ZIP

Wio Terminalにゲームを入れるためのUF2、遊び方、ライセンスをまとめたZIPです。おでかけを遊ぶには、2台の本体にeRPC/rpcBLE対応の無線ファームウェアを入れ、ゲーム内の通信設定をONにします。

## 作成

```sh
python3 tools/dev.py test
python3 tools/package_ble_trial.py
```

生成物は `dist/WioGotchi-v1.0.0.zip` とZIP全体のSHA-256ファイルです。リポジトリのREADMEから配布する場合は、検証済みのZIPを `downloads/` に置いてリンクを更新します。GitHub Releaseを使う場合は、同じZIPを添付します。受け取った人は同梱の `README.txt` に従って書き込みます。

`firmware.json` に記録したバイナリを使用します。このビルドでは、DOT ILLUSTの注意書きをクレジット画面に追加し、PCでの画面表示とWio Terminal向けのビルドを確認しました。このバイナリの実機起動と2台での通信は未確認です。前のビルドの実機確認は [検証記録](../validation.md) に記載しています。

必要なローカル入力は以下です。

- `firmware/Gopher.ino.bin` は `python3 tools/dev.py build` が生成するGit管理外のバイナリです。`firmware.json` のサイズとSHA-256に一致するものを使用します。
- `build/gopher/`: そのバイナリを生成したビルド成果物。バイナリ本体・再リンク用オブジェクト・ビルド設定を読みます。
- ビルド時のSeeed SAMD Boards 1.8.6、CMSIS 5.7.0、CMSIS-Atmel 1.2.1、GCC 7-2017q4と、`.arduino/libraries/` の固定版ライブラリ。

入力のバイナリが記録と異なる場合は停止します。次のファームウェアを配る際は、[開発手順](../development.md) に従ってビルドし、実機確認を行ってから、`firmware.json` のバージョン・リビジョン・サイズ・SHA-256・確認日と、同梱する案内を更新してください。元のビルド成果物が失われた場合は、再ビルドと実機確認をやり直します。

## 同梱内容と検証

- `GOPHER.UF2`: SAMD51 family `0x55114460`、アプリ先頭 `0x4000`。ベクター・最大サイズ・全ブロックのアドレスとペイロードを照合します。
- `README.txt`: 書き込み、初回設定、10分の孵化待ち、通信準備、相手を探す手順、無線更新の公式案内。
- `TEST-REPORT.txt`: 往来、30秒の成立、履歴、役割の反転、拒否、招待期限、自動帰宅、切断・再接続の確認。
- `firmware.json` / `SHA256SUMS.txt`: 対象バイナリ・UF2の識別情報と全同梱ファイルのハッシュ。
- `THIRD-PARTY-NOTICES.txt` / `FONT-LICENSE.txt` / `licenses/`: 作者・変更の表記とライセンス原文。
- `developer-materials.zip`: 依存ライブラリ・coreのソース、再リンク可能なオブジェクト、再リンクスクリプト。LGPLのライブラリを変更して再リンクできるように同梱し、オブジェクトのデバッグ情報は除きます。

ZIPは同じ入力から同じ内容を生成します。セーブ、本体IDのログ、バックアップ用の古いファームウェア、素材単体のPNG・生成ヘッダーは同梱しません。ゲームのオブジェクトには、構成データとして組み込まれた画像が含まれます。

## 規約と公式手順

- [DOT ILLUSTの利用規約](https://dot-illust.net/terms/): ゲームの構成データとしての同梱、素材単独の再配布・販売禁止の明示。
- [Goの原作表記](https://go.dev/brand)と[CC BY 4.0](https://creativecommons.org/licenses/by/4.0/): 作者・出典・ライセンス・変更の表記。
- [Seeedのブートローダー起動手順](https://wiki.seeedstudio.com/Wio-Terminal-Getting-Started/#enter-bootloader)。
- [SeeedのBluetooth案内](https://wiki.seeedstudio.com/Wio-Terminal-Bluetooth-Overview/)と[無線コアの更新手順](https://wiki.seeedstudio.com/Wio-Terminal-Network-Overview/)。無線更新後にゲームを書き戻す場合があります。
- [LGPL 2.1の原文](https://www.gnu.org/licenses/old-licenses/lgpl-2.1.txt)を `LGPL-2.1.txt` に保存しています。
