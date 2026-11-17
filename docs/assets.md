# ドット絵素材

メニュー・お世話の演出・部屋の小物などに [DOT ILLUST](https://dot-illust.net/) のnkoさんのドット絵14点を使用。出典・元ファイル名・SHA-256は [icons.json](../tools/icons.json) に記録している。配布ページと [利用規約](https://dot-illust.net/terms/) を確認した。

規約ではゲームへの利用と加工が認められており、商用では1制作物30点まで。素材そのものや加工した素材の再配布は認められていない。このためPNG原本と、素材単体を取り出せる生成ヘッダーはGitに含めず、各自が配布元から取得する。ゲーム本体に組み込み、ゲーム画面として表示する。

## 使用する素材

| 用途 | 使用素材 |
| --- | --- |
| ごはん・食べる演出 | [おにぎり（海苔）](https://dot-illust.net/onigiri_nori/) |
| おやつ・食べる演出 | [ショートケーキ](https://dot-illust.net/cake_shortcake_cut/) |
| そうじ・掃除の演出 | モップ（このプロジェクトの描画コード） |
| なでる・手の演出 | [手（右手）](https://dot-illust.net/te_right/) |
| あそぶ・ごきげん | [ビーチボール](https://dot-illust.net/beachball/) |
| たいじ | ハエ叩き（このプロジェクトの描画コード） |
| おでかけ | [ビジネスバッグ【ブラウン】](https://dot-illust.net/businessbag_brown/) |
| けんこう | [カプセル剤【レッド】](https://dot-illust.net/medicine_capsule_red/) |
| おもいで | [本（開き）【ブラウン】](https://dot-illust.net/book_open_brown/) |
| ともだち | [フキダシ（ハート/レッド）【ホワイト】](https://dot-illust.net/fukidashi_heart_red_white/) |
| せってい | [フキダシ（…）【ホワイト】](https://dot-illust.net/fukidashi_mugon_white/) |
| みおくる | [羽【ホワイト】](https://dot-illust.net/hane_white/) |
| 部屋の常設PC | オリジナルのデスクトップPC（このプロジェクトの描画コード） |
| 窓・睡眠のやくそく | [晴れ](https://dot-illust.net/weather_sunny/) |
| 窓・睡眠のやくそく | [月【ライトイエロー】](https://dot-illust.net/moon_lightyellow/) |
| 窓・バランスゲーム | [曇り【ホワイト】](https://dot-illust.net/weather_cloudy_white/) |
| なつきど・なでる・ぷろろーぐ | [ハートマーク【ピンク01】](https://dot-illust.net/mark_heart_pink_01/) |

おみやげ12種類、季節の小物と雨粒・桜吹雪・満月、たまご・羽ばたくハエ・茶色のうんち・モップ・横向きのベッド・部屋の基本構造・操作案内のボタン・ハエ叩き・PC・「いってきます」の張り紙・クレジットのマークは、このプロジェクトの描画コード。PCは32×32の座標で黄色い筐体・台座・電源ランプ・コード画面を描き、部屋で68pxで表示する。交流用の追加のPCは置かない。

Gopherはユーザー提供の参照画像から制作した36フレームを使用。黒目・笑顔は別の描画層にして位置と形を揃える。[制作指示・保存先・変換方法](character-design.md)に記録。Go Gopherの原作はRenee French、[CC BY 4.0](https://creativecommons.org/licenses/by/4.0/)。制作表記はavocadoneko。原作・素材の表記はメニューの最後の「クレジット」からも確認できる。フォントは画面内に載せず、配布用の `FONT-LICENSE.txt` に記載する。

## 初回の準備

1. 上記ページの「主線あり」のPNGをダウンロードする。ファイル名は `tools/icons.json` の `file` と一致させる。`source: project` の項目は取得不要。
2. Pillowを使えるPythonで変換する。

```sh
python3 tools/make_icons.py --source-dir /path/to/downloads
```

PNGはGit管理外の `assets/dot-illust/` にコピーされ、ファームウェア用の `Gopher/DotIcons.generated.h` が生成される。現在の作業環境には準備済み。準備後の通常ビルドは画像ツールやインターネット接続を使わない。

変換は透明な背景を維持し、32×32の領域へ最近傍で収め、横方向の連続する同色画素として符号化する。描画時は用途に合わせて拡大・縮小する。元ファイルのハッシュが違う場合は停止する。配布元で素材が更新された場合は、見た目と規約を再確認してからマニフェストを更新する。

素材単体のPNG・SVG・生成ヘッダーをソース配布に含めない。ファームウェアはゲーム全体としてビルドする。

## フォント

日本語は [M PLUS Rounded 1c Medium](https://github.com/google/fonts/tree/main/ofl/mplusrounded1c) から必要な文字だけを14×16ピクセルへ変換。丸みのある形で、画面上でも読みやすさを保つ。出典・SHA-256は `tools/font.json`、配布条件と著作権表示は `FONT-LICENSE.txt` に記録。生成したビットマップは元のフォント名で配布しない。

## 制作者アイコン

クレジットの1ページ目には、avocadonekoから提供された `assets/creator/Bjork-profile_v2_round.png` を使用。原本の透明な丸い形を維持し、136×136へ縮小して実機のRGB332へ変換する。絵を描き直す処理は行わない。

`python3 tools/make_creator_icon.py` で `Gopher/CreatorIcon.generated.h` を再生成できる。横方向の連続する同色画素で符号化し、表示時に画像全体の追加バッファは作らない。ユーザー提供の原本と生成ヘッダーはこのプロジェクトでGit管理する。
