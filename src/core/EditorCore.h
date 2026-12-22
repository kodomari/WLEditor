#ifndef EDITORCORE_H
#define EDITORCORE_H

#include <QString>
#include <QStringList>

class EditorView;

// 編集機能の中核。カーソル移動、削除、ブロック選択、クリップボード履歴を受け持つ。
// Qt Core のみに依存し、画面とは EditorView を通してやり取りする。
class EditorCore
{
public:
    explicit EditorCore(EditorView &view);

    // --- カーソル移動 ---
    void moveUp();
    void moveDown();
    void moveLeft();
    void moveRight();
    void moveWordLeft();
    void moveWordRight();
    void pageUp();
    void pageDown();
    void moveToRowStart();
    void moveToRowEnd();
    void moveToScreenTop();
    void moveToScreenBottom();
    void moveToFileStart();
    void moveToFileEnd();

    // --- 削除 ---
    void deleteCharacter();
    void deletePreviousCharacter();
    void deleteWordRight();
    void deleteRow();

    // --- ブロック選択とクリップボード ---
    bool isBlockMode() const { return m_blockMode; }
    void beginBlock();
    void copyBlock();
    void cutBlock();
    void paste();
    void pasteFromHistory();
    // ブロック選択か通常の選択があれば取り消して true を返す
    bool cancelSelection();

private:
    struct Range {
        int start;
        int end;
        bool isEmpty() const { return start == end; }
    };

    void moveHorizontally(bool toRight);
    Range blockRange() const;
    bool hasSelection() const;
    bool removeSelection();
    void storeInClipboard(const QString &text);
    void endBlock();

    EditorView &m_view;
    bool m_blockMode = false;
    QStringList m_clipboardHistory; // 新しい順
    int m_historyIndex = 0;
};

#endif // EDITORCORE_H
