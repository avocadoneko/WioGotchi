# メニュー素材

メニュー12項目には [DOT ILLUST](https://dot-illust.net/) のnkoさんのドット絵を使用。出典・元ファイル名・SHA-256は [icons.json](../tools/icons.json) に記録している。2026-11-14に配布ページと [利用規約](https://dot-illust.net/terms/) を確認した。

規約ではゲームへの利用と加工が認められており、商用では1制作物30点まで。素材そのものや加工した素材の再配布は認められていない。このためPNG原本と、素材単体を取り出せる生成ヘッダーはGitに含めず、各自が配布元から取得する。ゲーム本体に組み込み、ゲーム画面として表示する。

## 使用する12点

| メニュー | 使用素材 |
| --- | --- |
| ごはん | [おにぎり（海苔）](https://dot-illust.net/onigiri_nori/) |
| おやつ | [クッキー（バター・丸型）](https://dot-illust.net/cookie_round_butter/) |
| そうじ | [バケツ（水あり）](https://dot-illust.net/baketsu_water/) |
| なでる | [ハートマーク（ピンク01）](https://dot-illust.net/mark_heart_pink_01/) |
| あそぶ | [ビーチボール](https://dot-illust.net/beachball/) |
| デバッグ | [ノートパソコン](https://dot-illust.net/pc_note/) |
| おでかけ | [ビジネスバッグ（ブラウン）](https://dot-illust.net/businessbag_brown/) |
| じょうたい | [ゲージ（ハート・満タン）](https://dot-illust.net/gauge_heart_max/) |
| おもいで | [本（開き・ブラウン）](https://dot-illust.net/book_open_brown/) |
| ともだち | [フキダシ（ハート・ホワイト）](https://dot-illust.net/fukidashi_heart_red_white/) |
| せってい | [押しボタン（ON・グリーン）](https://dot-illust.net/button_green_on/) |
| みおくる | [羽（ホワイト）](https://dot-illust.net/hane_white/) |

Gopher本体・部屋・操作案内のボタンはこのプロジェクトの描画コード。メニューの絵と区別している。

## 初回の準備

1. 上記ページの「主線あり」のPNGをダウンロードする。ファイル名は `tools/icons.json` の `file` と一致させる。
2. Pillowを使えるPythonで変換する。

```sh
python3 tools/make_icons.py --source-dir /path/to/downloads
```

PNGはGit管理外の `assets/dot-illust/` にコピーされ、ファームウェア用の `Gopher/DotIcons.generated.h` が生成される。現在の作業環境には準備済み。準備後の通常ビルドは画像ツールやインターネット接続を使わない。

変換は透明な背景を維持し、32×32の領域へ最近傍で収め、横方向の連続する同色画素として符号化する。元ファイルのハッシュが違う場合は停止する。配布元で素材が更新された場合は、見た目と規約を再確認してからマニフェストを更新する。

素材単体のPNG・SVG・生成ヘッダーをソース配布に含めない。ファームウェアはゲーム全体としてビルドする。
