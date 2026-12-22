# 質問と、気づいた問題

まだ決まっていないこと、確認が必要なことを書く。答えが出たら `docs/progress.md` の「決まったこと」に移す。

## 人間の確認待ち

### Q1. Android 版 v1.3.0 のソースがリポジトリにない（フェーズ2の前に必要）
- `wledit.pro` が参照する `src/core/TextEngine.*`、`src/mobile/main.cpp`、`src/desktop/*` と、`mobile.qrc` が参照する `src/mobile/main.qml` は、全ブランチの履歴のどこにもない
- リポジトリにある Android 用コード（`src/android_main.cpp`、`MainActivity.java`）は、Qt を使わない簡単な土台だけ
- このままでは qmake で APK を作れず、ステップ2-0 の「現行の v1.3.0 から APK が作れる」も満たせない
- 状態: 人間が N95 機に残っていないか確認中（2026-12-22）

### Q5. 折り返された行での Ctrl+Q → D（フェーズ3の「カーソル移動」までに決める）
- 現行は、折り返しの途中の行（空白以外で折り返した行）で Ctrl+Q → D を押すと、カーソルが次の画面行の先頭に表示される。続けて Ctrl+Y を押すと、次の画面行が消える
- 秀丸ではどこに止まるか。案: 見えている行の最後の文字の後ろに表示する。それが難しければ、最後の文字の前に止める

### Q6. 仕様にない現行のキーを残すか（フェーズ3までに決める）
- ステップ1-3では、現行の割り当てを全部そのまま表に移した。次のものは `docs/keybindings.md` にないか、「割り当てないキー」に入っている
  - Alt+F → O（開く）、W（新しいウィンドウで開く）、X（終了）、Ctrl+Shift+O（新しいウィンドウで開く）、Alt+F4（終了）
  - Ctrl+T（単語の残りを削除）、F3（詳細な検索・置換）
- 案: Alt+F → O / W / X と Alt+F4 は残し、Ctrl+T、F3、Ctrl+Shift+O は外す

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
