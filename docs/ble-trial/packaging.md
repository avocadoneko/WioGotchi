# BLE試遊版のパッケージ

別の人のWio Terminalにもゲームを入れ、2台を近くに置いておでかけを確認するためのパッケージです。ゲームは通常の育成時間で動きます。起動後の通信はOFFで、両方の本体でONにして試します。通信相手の無線コアにはeRPC/rpcBLE対応ファームウェアが必要です。

## 作成

```sh
python3 tools/dev.py test
python3 tools/package_ble_trial.py
```

生成物は `dist/WioGotchi-ble-trial-03.zip` とZIP全体のSHA-256ファイルです。ZIPを試す人へ渡し、中の `README.txt` に従って書き込みます。公開や本体への書き込みはスクリプトでは行いません。

`firmware.json` に固定した、2026-12-03に実機の起動とセーブ復元を確認したバイナリを使用します。試遊版03では「おでかけ」の探索中も「もどる」を選べます。2台で招待・承諾・30秒以上の交流・帰宅と、再起動を挟まない役割の入れ替えを確認済みです。

必要なローカル入力は以下です。

- `firmware/Gopher.ino.bin`: サイズ363,424バイト、SHA-256 `01efc4c49e91849b2afd21d016a4aa4a3a7dcc52692435773977c16ffd0e5724`。
- `build/gopher/`: そのバイナリを生成したビルド成果物。バイナリ本体・再リンク用オブジェクト・ビルド設定を読みます。
- ビルド時のSeeed SAMD Boards 1.8.6、CMSIS 5.7.0、CMSIS-Atmel 1.2.1、GCC 7-2017q4と、`.arduino/libraries/` の固定版ライブラリ。

入力のバイナリが記録と異なる場合は停止します。将来のファームウェアを配る際は、通常版のビルドと実機確認を行い、`firmware.json` のリビジョン・サイズ・SHA-256・確認日と、試遊版名・手順を更新してください。元のビルド成果物が失われた場合は、そのまま別のバイナリへ差し替えず、再ビルド・実機確認をやり直します。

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
