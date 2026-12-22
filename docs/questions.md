# 質問と、気づいた問題

まだ決まっていないこと、確認が必要なことを書く。答えが出たら `docs/progress.md` の「決まったこと」に移す。

## 人間の確認待ち

今はなし。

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
