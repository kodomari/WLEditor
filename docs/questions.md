# 質問と、気づいた問題

まだ決まっていないこと、確認が必要なことを書く。答えが出たら `docs/progress.md` の「決まったこと」に移す。

## 人間の確認待ち

### Q1. Android 版を、どのソースから作るか（フェーズ2の前に必要）
- 公開している v1.3.0 の APK の中身を調べたところ、画面は QML、編集機能は `TextEngine` という別のクラスで作られていた。`docs/ANDROID_BUILD_SUCCESS.md` の説明と一致する
- そのソース（`src/core/TextEngine.*`、`src/mobile/main.cpp`、`src/mobile/main.qml`）は、リポジトリの全ブランチの履歴のどこにもない。`wledit.pro` は今もこれらを参照しているので、このままでは qmake でビルドできない
- 選択肢
  - **案A（おすすめ）: Linux 版と同じ画面（Qt Widgets）を Android でも使う。** ソースが1つで済み、フェーズ1のキーマップと編集機能がそのまま入る。`wledit.pro` を今のソースに合わせて書き直す（この ARM64 機で、Linux 向けには qmake でビルドと起動ができることを確認済み）。タッチ操作や画面の大きさへの対応は、実機で見て後から直す
  - 案B: N95 機で見つかった QML 版のソースを使う。画面は v1.3.0 と同じになるが、`TextEngine` をフェーズ1の中核部分に置き換える作業が必要で、今後も画面を2種類保守することになる
- 状態: N95 機のソースの有無を人間が確認中。案A なら、見つからなくても進められる

## 気づいた問題（質問ではないもの）

### ビルド
- 現行コードは Qt 6.10.2（ARM64）で、変更なし・警告なしでビルドできた（`-Wall -Wextra` でも警告なし）
- `CMakeLists.txt` のバージョンは 1.2.0、アプリ側（`src/main.cpp`）は 1.3.0 で食い違っている。Android 側も `wledit.pro` は 1.3.0、`AndroidManifest.xml` と `android/build.gradle` は 1.2.0
- `docs/BUILDING.md` などの旧資料には、コードと合わない記述がある
- Android の `scripts/build-android-quick.sh` は、Qt を使わない土台のほうをビルドするもので、CLAUDE.md の qmake の手順とは別物

### 動作（`tests/tst_known_issues.cpp` に記録済み）
- 仕様で「必須」の Ctrl+U / W / N / M / I は未実装で、押しても何も起きない。Ctrl+Z と Ctrl+V は Qt の標準動作（元に戻す / 貼り付け）になる。フェーズ3で実装する

### 動作（テストには書いていないもの）
- 新規文書のタイトルが「WLEditor」に上書きされるため、未保存の印（`*`）が付かない。ファイルを開くか保存した後は付く
