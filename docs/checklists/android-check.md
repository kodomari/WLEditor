# フェーズ2: x64 Linux 版と Android 版の確認手順

ARM64 機でのフェーズ1が終わったので、x64 機で続きを行うための手順。ARM64 機には x64 と Android のビルド環境がないため、**この手順は x64 機ではまだ試していない**。違うところがあれば、ここを直す。

- 元にするブランチ: `feature/step1-3-keymap`（フェーズ1の成果が全部入っている。main にはまだ入っていない）
- x64 機で作業している間、ARM64 機では作業しない。受け渡しは GitHub で行う

## 0. 始める前に決めること
**Android 版をどのソースから作るか**（`docs/questions.md` の Q1）。
- 案A: Linux 版と同じ画面（Qt Widgets）を使う（おすすめ）
- 案B: v1.3.0 の QML 版のソースを N95 機から持ってくる

手順3は案A で書いてある。案B の場合は、先に N95 機のソースをリポジトリに入れてから、手順を書き直す。手順1と2は、どちらの案でも同じ。

## 1. フェーズ1で変わったこと
| 場所 | 内容 |
|---|---|
| `src/core/`（Qt Core のみ） | 編集機能の中核、キー割り当て表、2段階キーの処理、コマンドの一覧 |
| `src/core/DefaultKeymap.cpp` | キー割り当て表。**Android だけ変えたいキーは `platformTable()` の Android の欄に書く**（今は空） |
| `src/TextEditView.*` | 中核部分と `QTextEdit` をつなぐ層 |
| `src/MainWindow.*` | 画面。キーの処理は `CustomTextEdit::keyPressEvent`、日本語入力は `inputMethodEvent` |
| `tests/` | テスト6本（CMake 側だけ） |

- `wledit.pro` は、リポジトリにないファイルを参照しているので、**今のままではビルドできない**
- `android/` は、Qt を使わない古い土台用のもの。`AndroidManifest.xml` が Qt を起動しない `MainActivity` を指しているので、Qt 版にそのまま使わない

## 2. 環境の確認と x64 Linux 版（ステップ2-0 と x64 版）
### 環境
- [ ] 環境変数がそろっている
  ```bash
  for v in WLEDITOR_NTFY_TOPIC QT_DESKTOP_DIR QT_ANDROID_DIR ANDROID_SDK_ROOT ANDROID_NDK_ROOT; do
    [ -n "${!v}" ] && echo "OK   $v" || echo "なし $v"
  done
  "$QT_DESKTOP_DIR/bin/qmake" -query QT_VERSION   # 6.5.3
  "$QT_ANDROID_DIR/bin/qmake" -query QT_VERSION   # 6.5.3
  java -version                                    # 17
  adb version
  ```
- [ ] 必要なパッケージがある（起動時に xcb のエラーが出たら `libxcb-cursor0` を確認する）
  ```bash
  sudo apt install -y build-essential cmake ninja-build libgl1-mesa-dev libxkbcommon-dev libxcb-cursor0 fonts-noto-cjk
  ```
- [ ] main ブランチ（v1.3.0 相当）の x64 版をビルドして起動できる
- [ ] 公開済みの v1.3.0 の APK を実機に入れて起動できる
  - CLAUDE.md のステップ2-0 には「v1.3.0 から APK を作る」とあるが、ソースがないので作れない。代わりに、APK を作れる環境かどうかは手順3で確かめる

### ビルドとテスト
```bash
git switch feature/step1-3-keymap && git pull
git switch -c feature/step2-x64-android
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release -DCMAKE_PREFIX_PATH="$QT_DESKTOP_DIR"
cmake --build build
QT_QPA_PLATFORM=offscreen ctest --test-dir build --output-on-failure
```
- [ ] ビルドが通る（同じ Qt 6.5.3 で GitHub Actions は成功している）
- [ ] テスト6本が全部通る
- [ ] `./build/wledit` を起動し、`docs/checklists/step1-3.md` の項目が ARM64 版と同じように動く（WSLg で画面が出るので、VNC は不要）

## 3. Android 版を作る（案A）
### `wledit.pro` を今のソースに合わせる
次の内容にする。Linux 向けには、同じソースの並びで ARM64 機の qmake（Qt 6.10.2）でビルドと起動ができた。Android 向けの部分は未確認。
```pro
QT += core gui widgets
CONFIG += c++17
TARGET = wledit
TEMPLATE = app

INCLUDEPATH += src

SOURCES += \
    src/main.cpp \
    src/MainWindow.cpp \
    src/TextEditView.cpp \
    src/core/CommandRegistry.cpp \
    src/core/DefaultKeymap.cpp \
    src/core/EditorCore.cpp \
    src/core/Keymap.cpp \
    src/core/TextNavigation.cpp

HEADERS += \
    src/MainWindow.h \
    src/TextEditView.h \
    src/core/CommandRegistry.h \
    src/core/DefaultKeymap.h \
    src/core/EditorCore.h \
    src/core/EditorView.h \
    src/core/Keymap.h \
    src/core/TextNavigation.h

android {
    ANDROID_PACKAGE_SOURCE_DIR = $$PWD/android-qt
    ANDROID_MIN_SDK_VERSION = 26
    ANDROID_TARGET_SDK_VERSION = 33
    ANDROID_VERSION_NAME = 1.3.0
    ANDROID_VERSION_CODE = 13
}
```
### Qt 用のマニフェストを用意する
1. `android-qt/` を作り、`$QT_ANDROID_DIR/src/android/templates/AndroidManifest.xml` をコピーする
2. パッケージ名を `com.wleditor.app` にする（v1.3.0 と同じ）
3. アイコンは `android/res/` のものをコピーして使う

最初は `ANDROID_PACKAGE_SOURCE_DIR` の行を外し、Qt の標準の設定のままで APK ができるかを見ると、問題を切り分けやすい（その場合、パッケージ名は別の名前になる）。

### ビルドとインストール
```bash
mkdir -p build-android && cd build-android
"$QT_ANDROID_DIR/bin/qmake" ../wledit.pro -spec android-clang CONFIG+=release
make -j$(nproc)
make apk
find . -name '*.apk'
```
- [ ] APK ができる
- [ ] 署名して実機に入れ、起動できる
  - 署名のキーストアとパスワードは、リポジトリに書かない
  - `INSTALL_FAILED_UPDATE_INCOMPATIBLE` が出たら、v1.3.0 をアンインストールしてから入れる
- [ ] ビルドで作られたファイルが `git status` に出てこない（出たら `.gitignore` に足す）

## 4. 実機での確認（チェックポイント2）
外付けキーボードと、画面のキーボードの両方で試す。結果の欄に「OK」か、実際に起きたことを書く。

端末名: ＿＿＿＿　Android のバージョン: ＿＿＿＿　外付けキーボード: ＿＿＿＿　画面のキーボードのアプリ: ＿＿＿＿

### Android の標準の操作とぶつかりやすいキー（外付けキーボード）
| 操作 | こうなるはず | ぶつかった場合に起きること | 結果 |
|---|---|---|---|
| Ctrl+X | 1行下へ動く | 切り取り | |
| Ctrl+A | 1単語左へ動く | 全選択 | |
| Ctrl+C | 1画面下へ動く | コピー | |
| Ctrl+S / D / E / F / R | 左 / 右 / 上 / 1単語右 / 1画面上へ動く | 何も起きない、など | |
| Ctrl+G / H / Y | 右の1文字 / 左の1文字 / 1行が消える | 何も起きない、など | |
| Esc | 選択が消える | 「戻る」になり、アプリが閉じる | |

Ctrl+Z と Ctrl+V は未実装なので、今は「元に戻す」と「貼り付け」になるのが正しい（フェーズ3で変わる）。

### 2段階キー
| 操作 | こうなるはず | 結果（外付け） | 結果（画面のキーボード） |
|---|---|---|---|
| Ctrl+Q を押す | ステータスバーに待ち状態が出る | | |
| Ctrl+Q、離して S | 行頭へ動く | | |
| Ctrl+Q、離して Ctrl+S | 行頭へ動く | | |
| Ctrl を押したまま Q、S | 行頭へ動く | | |
| Ctrl+K → B、Ctrl+D を数回、Ctrl+K → K | 範囲に色が付き、コピーされる | | |
| Ctrl+K → C | 貼り付けられる | | |
| Alt+F → S | 上書き保存（新規なら保存先を聞かれる） | | |
| Ctrl+O → R | 折り返し幅を入力する欄が出る | | |
| Ctrl+Q → Esc | 待ち状態が消える | | |

画面のキーボードには Ctrl や Alt がないものが多い。その場合は「Ctrl なし」と書く。

**特に見てほしいところ**: Ctrl+Q の後に S を単体で打ったとき、行頭に動かずに「s」が入力されないか。画面のキーボードは、文字を「キー」ではなく「日本語入力の確定文字」として送ることがあり、今のコードは、その場合に待ち状態を解除して文字を入れる。起きた場合は `CustomTextEdit::inputMethodEvent` を直す（確定した文字が英字1文字なら、2打目として扱う）。

### 表示と基本操作
- [ ] 日本語が正しく表示され、日本語入力ができる
- [ ] 画面のキーボードを出しても、カーソルのある行が見える
- [ ] タッチでカーソルを動かせる
- [ ] ファイルを開いて、編集して、上書き保存できる
- [ ] 他のアプリでコピーした文字を Ctrl+K → C で貼り付けられる

## 5. 終わったら
1. `docs/progress.md` に結果と決まったことを書く。Android だけ変えるキーがあれば `platformTable()` に加え、テストも書く
2. コミットして push し、GitHub Actions の成功を確認する
3. CLAUDE.md の「通知」の手順で連絡し、チェックポイント2として人間の確認を待つ
4. OK が出たら x64 機での作業を止め、ARM64 機でフェーズ3を始める
