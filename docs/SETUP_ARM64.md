# ARM64 開発機（Orange Pi 5）のセットアップ手順

WLEditor の開発を Orange Pi 5（Linux ARM64）で始めるまでの手順。Windows から SSH でつなぐ前提。
上から順に進める。コマンドはすべて Orange Pi 5 の上で実行する（「Windows 側」と書いたものを除く）。

## 1. 必要なパッケージを入れる
```bash
sudo apt update
sudo apt install -y build-essential cmake ninja-build git gh tmux curl xauth \
  qt6-base-dev qt6-base-dev-tools libgl1-mesa-dev
```

Qt のバージョンを確認する:
```bash
apt-cache policy qt6-base-dev | head -3
```
- 2026-12 時点の Orange Pi 5（Armbian / Ubuntu 26.04）では 6.10.2
- Android 版は 6.5.3 なので、6.6 以降の API を使わないよう `CLAUDE.md` で指示し、GitHub Actions で 6.5.3 のビルドを確認する

## 2. Windows から GUI を見られるようにする（SSH の X11 転送）
Orange Pi 5 側で X11 転送が有効か確認する:
```bash
grep -i '^X11Forwarding' /etc/ssh/sshd_config
```
`X11Forwarding yes` でなければ、`/etc/ssh/sshd_config` を直して `sudo systemctl restart ssh`。

Windows 側（WSL のターミナル）から、`-X` を付けてつなぐ:
```bash
ssh -X <ユーザー>@<Orange Pi 5 のアドレス>
```
この接続で起動した GUI アプリは、WSLg によって Windows のデスクトップに表示される。

- キーバインドの確認はこの方法で十分
- 日本語入力（IME）との組み合わせは X11 転送ではうまく確かめられないことがある。その確認は、リモートデスクトップか、Orange Pi 5 に直接モニタとキーボードをつないで行う

## 3. Git と GitHub の設定
```bash
git config --global user.name "kodomari"
git config --global user.email "<GitHub に登録したメールアドレス>"
gh auth login -s workflow   # GitHub.com → HTTPS → ブラウザでログイン（表示されたコードを Windows のブラウザで入力）
                            # -s workflow は .github/workflows/ のファイルを push するのに必要
gh auth setup-git    # git push で gh の認証を使う
```

## 4. リポジトリを clone して、新しいドキュメントを入れる
```bash
mkdir -p ~/src && cd ~/src
gh repo clone kodomari/WLEditor
cd WLEditor
mkdir -p docs/checklists
```

チャットでもらった4つのファイルを Windows にダウンロードし、Windows 側（WSL）から Orange Pi 5 に送る:
```bash
# Windows 側（WSL）で。ダウンロード先は自分の環境に合わせる
cd /mnt/c/Users/<Windowsのユーザー名>/Downloads
scp CLAUDE.md <ユーザー>@<アドレス>:~/src/WLEditor/
scp keybindings.md commands.md SETUP_ARM64.md <ユーザー>@<アドレス>:~/src/WLEditor/docs/
ssh <ユーザー>@<アドレス> mkdir -p ~/src/WLEditor/.github/workflows
scp build-qt653.yml <ユーザー>@<アドレス>:~/src/WLEditor/.github/workflows/
```

Orange Pi 5 側でコミットして push する（ドキュメントの更新なので、人間が main に直接入れてよい）:
```bash
cd ~/src/WLEditor
git add CLAUDE.md docs/keybindings.md docs/commands.md docs/SETUP_ARM64.md .github/workflows/build-qt653.yml
git commit -m "開発方針・キーバインド仕様・機能仕様・ARM64セットアップ手順を追加"
git push origin main
```

push したら、GitHub Actions で Qt 6.5.3 のビルドが通るか確認する（現行コードがそのまま 6.5.3 でビルドできるかの確認にもなる）:
```bash
gh run list --limit 3
gh run watch        # 実行中のものを最後まで見守る
```

## 5. 通知（ntfy）の準備
1. スマホに ntfy アプリを入れる
2. 他人に推測されないトピック名を作る:
   ```bash
   echo "wleditor-$(openssl rand -hex 6)"
   ```
3. ntfy アプリで、そのトピックを購読する
4. Orange Pi 5 の `~/.bashrc` に追記して、読み込み直す:
   ```bash
   echo 'export WLEDITOR_NTFY_TOPIC=<作ったトピック名>' >> ~/.bashrc
   source ~/.bashrc
   ```
5. 届くか試す:
   ```bash
   curl -s -d "WLEditor: 通知テスト" ntfy.sh/$WLEDITOR_NTFY_TOPIC
   ```

## 6. Claude Code を入れる
```bash
curl -fsSL https://claude.ai/install.sh | bash
```
終わったらターミナルを開き直して確認する:
```bash
claude --version
claude doctor
```

## 7. Claude Code のプロジェクト設定
`~/src/WLEditor/.claude/settings.local.json` を作る。このファイルは自分専用で、リポジトリには入れない（Claude Code が自動で git の除外に入れるが、手で作った場合は念のため `git status` で出てこないことを確認する）。

```json
{
  "permissions": {
    "allow": [
      "Bash(cmake *)",
      "Bash(ctest *)",
      "Bash(git push origin feature/*)",
      "Bash(curl -s -d * ntfy.sh/*)"
    ],
    "deny": [
      "Bash(git push --force*)",
      "Bash(git push -f*)",
      "Bash(git push origin main*)"
    ]
  },
  "hooks": {
    "Notification": [
      { "hooks": [ { "type": "command",
        "command": "curl -s -d 'WLEditor: Claude Code が確認待ちで停止中' ntfy.sh/$WLEDITOR_NTFY_TOPIC" } ] }
    ]
  }
}
```
- `allow`: ビルド、テスト、feature ブランチへの push、通知を、毎回の確認なしで実行させる
- `deny`: force push と main への push は禁止する
- `hooks`: Claude Code が許可待ちなどで止まったら、スマホに通知する

## 8. Claude Code を起動して作業を始める
SSH が切れても作業が続くよう、tmux の中で起動する:
```bash
tmux new -s wleditor
cd ~/src/WLEditor
claude
```
初回はブラウザでのログインを求められる。表示された URL を Windows のブラウザで開いてログインする。

最初の指示は、いきなり作業させずに計画を確認する:
```
CLAUDE.md と docs/keybindings.md、docs/commands.md を読んで、ステップ1-1 の作業計画を説明して。まだ作業は始めないで。
```
計画に問題がなければ:
```
その計画でステップ1-1 を始めて。チェックポイント1-1 まで進んだら通知して止まって。
```

- tmux から抜ける（作業は続く）: `Ctrl+B` → `D`
- 戻る: `tmux attach -t wleditor`

## 9. チェックポイントで試すとき
通知が来たら、Windows 側（WSL）から `ssh -X` でつなぎ、通知に書かれた場所の実行ファイルを起動する:
```bash
~/wleditor-builds/<ステップ名>-<コミット>/wledit
```
`docs/checklists/<ステップ名>.md` に沿って試し、結果を tmux の Claude Code に伝える。問題がなければ「OK、次のステップへ進んで」と伝える。
