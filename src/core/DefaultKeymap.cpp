#include "DefaultKeymap.h"

namespace {

// キー割り当て表。仕様は docs/keybindings.md
QList<KeyBinding> commonTable()
{
    return {
        // カーソル移動
        {"Ctrl+E", "cursor.up"},
        {"Ctrl+X", "cursor.down"},
        {"Ctrl+S", "cursor.left"},
        {"Ctrl+D", "cursor.right"},
        {"Ctrl+A", "cursor.wordLeft"},
        {"Ctrl+F", "cursor.wordRight"},
        {"Ctrl+R", "cursor.pageUp"},
        {"Ctrl+C", "cursor.pageDown"},
        {"Ctrl+Q S", "cursor.rowStart"},
        {"Ctrl+Q D", "cursor.rowEnd"},
        {"Ctrl+Q E", "cursor.screenTop"},
        {"Ctrl+Q X", "cursor.screenBottom"},
        {"Ctrl+Q R", "cursor.fileStart"},
        {"Ctrl+Q C", "cursor.fileEnd"},

        // 削除
        {"Ctrl+G", "delete.next"},
        {"Ctrl+H", "delete.previous"},
        {"Ctrl+T", "delete.wordRight"},
        {"Ctrl+Y", "delete.row"},

        // 選択・クリップボード
        {"Ctrl+K B", "block.begin"},
        {"Ctrl+K K", "block.copy"},
        {"Ctrl+K Y", "block.cut"},
        {"Ctrl+K C", "clipboard.paste"},
        {"Ctrl+K V", "clipboard.pasteHistory"},
        {"Esc", "selection.cancel"},

        // 検索・置換
        {"Ctrl+Q F", "search.find"},
        {"Ctrl+L", "search.findNext"},
        {"Ctrl+Q A", "search.replace"},
        {"F3", "search.advanced"},

        // 表示
        {"Ctrl+O R", "view.wrapWidth"},

        // ファイル
        {"Alt+F N", "file.new"},
        {"Alt+F O", "file.open"},
        {"Alt+F W", "file.openInNewWindow"},
        {"Ctrl+Shift+O", "file.openInNewWindow"},
        {"Alt+F S", "file.save"},
        {"Alt+F A", "file.saveAs"},
        {"Alt+F X", "file.exit"},
        {"Alt+F4", "file.exit"},
    };
}

// 共通の表との違いだけを書く。command を空にすると割り当ての取り消しになる
QList<KeyBinding> platformTable(KeymapPlatform platform)
{
    switch (platform) {
    case KeymapPlatform::Desktop:
        return {};
    case KeymapPlatform::Android:
        return {}; // フェーズ2の実機確認の結果を見て決める
    }
    return {};
}

} // namespace

KeymapPlatform currentKeymapPlatform()
{
#ifdef Q_OS_ANDROID
    return KeymapPlatform::Android;
#else
    return KeymapPlatform::Desktop;
#endif
}

QList<KeyBinding> defaultKeyTable(KeymapPlatform platform)
{
    return commonTable() + platformTable(platform);
}

Keymap defaultKeymap(KeymapPlatform platform)
{
    Keymap keymap;
    const bool ok = keymap.bindTable(defaultKeyTable(platform));
    Q_ASSERT_X(ok, "defaultKeymap", "キー割り当て表に誤りがある");
    Q_UNUSED(ok);
    return keymap;
}
