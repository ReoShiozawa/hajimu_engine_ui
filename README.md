# hajimu_engine_ui

**v1.2.1** | 選択状態、ドロップダウンの引数、日本語入力の削除処理を修正。

```sh
hajimu pkg add engine_ui
hajimu pkg audit
```


> **はじむ言語**向け IMGUI スタイル UI 状態管理プラグイン

描画は行わず **UI 状態 (ホバー/クリック/値)** だけを管理します。  
実際の描画は `hajimu_engine_render` の矩形・文字描画関数で行うため、  
自分でテーマを自由にカスタマイズできます。

---

## 機能

| 関数 | 説明 |
|------|------|
| `UI初期化()` | 内部状態をリセット |
| `UI更新(mx,my,押下中,クリック,離した)` | 毎フレーム呼ぶ |
| `UIホバー(x,y,w,h)` | マウスが矩形内か |
| `UIクリック(x,y,w,h)` | クリック瞬間か |
| `UI離した(x,y,w,h)` | リリース瞬間か |
| `UI押下中(x,y,w,h)` | 押下継続中か |
| `UIボタン(id,x,y,w,h)` | 0=通常 1=ホバー 2=押下 3=クリック |
| `UIチェックボックス(id,x,y,w,h,初期値)` | トグル状態 (真/偽) |
| `UIスライダー(id,x,y,w,h,値)` | 0.0〜1.0 の正規化値 |
| `UIスクロール(id,x,y,w,表示高,コンテンツ高,ホイール)` | スクロール量 |
| `UIテキスト入力(id,追加文字,削除数,最大長)` | 入力文字列 |
| `UIテキストクリア(id)` | テキストフィールドをクリア |
| `UIレイアウト開始(x,y,幅,間隔)` | 縦積みレイアウト初期化 |
| `UI次行(高さ)` | カーソルを次行へ |
| `UIカーソルX()` / `UIカーソルY()` | 現在レイアウト位置 |
| `UIボタン色(状態)` | "r,g,b,a" CSV 文字列 |
| `UIHPバー色(比率)` | "r,g,b" CSV 文字列 (緑→黄→赤) |

## インストール

### 推奨: はじむパッケージマネージャー

```bash
hajimu パッケージ 追加 ReoShiozawa/hajimu_engine_ui
```

### ソースからビルド

```bash
git clone https://github.com/ReoShiozawa/hajimu_engine_ui.git
cd hajimu_engine_ui

make          # → build/engine_ui.hjp
make install  # → ~/.hajimu/plugins/engine_ui/
```

> `hajimu_engine_render` も必要です。

## サンプル

- [examples/hello_ui.jp](examples/hello_ui.jp) — ボタン・チェックボックス・スライダー・スクロール・レイアウトデモ

---

## ライセンス

MIT License — Copyright (c) 2026 Reo Shiozawa

ドロップダウンで項目をクリック選択する場合は、7番目の引数に項目数を指定します（例：`UIドロップダウン(1, 0, 0, 100, 20, 0, 3)`）。選択結果は0始まりです。テキスト入力の削除はUTF-8の文字単位、容量は最大255バイトです。
