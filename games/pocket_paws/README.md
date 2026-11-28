# Pocket Paws

夕暮れの森を舞台にした、ウサギとキツネの1人用対戦格闘ゲームです。相手はCPUです。1ラウンド45秒で、先に2ラウンド取ると勝利です。時間切れでは残り体力が多いほうが勝ちます。

| ボタン | 操作 |
| --- | --- |
| タイトルで ← / → | ウサギ・キツネを切り替え |
| START | 対戦開始・再戦 |
| ← / → | 移動 |
| ↑ | ジャンプ |
| ↓ | ガード |
| A | 出が速いジャブ |
| B | リーチが長いキック |

ChromaticおよびGame Boy Color向けのカートリッジイメージは `Pocket Paws.gbc` です。

GB Studio 4.3.2で `project.gbsproj` を開けます。対戦のルールと描画はプロジェクト内のエンジンプラグイン `plugins/pocket-paws/engine/src/pocket_paws.c` にあります。ドット絵の生成元は `source/draw_art.py` です。絵を変更するときはこのスクリプトをPython 3で実行してからROMを再ビルドしてください。
