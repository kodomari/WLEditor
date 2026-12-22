#ifndef TEXTEDITVIEW_H
#define TEXTEDITVIEW_H

#include "core/EditorView.h"

#include <QTextCursor>

class QTextEdit;

// QTextEdit を、中核部分から EditorView として扱えるようにする層
class TextEditView : public EditorView
{
public:
    explicit TextEditView(QTextEdit *edit);

    // ブロック選択の範囲に色を付け直す。カーソルや本文が変わったときに呼ぶ
    void refreshBlockHighlight();

    int length() const override;
    Paragraph paragraphAt(int position) const override;
    QString textBetween(int start, int end) const override;
    void removeText(int from, int to) override;
    void removeNextCharacter(int position) override;
    void removePreviousCharacter(int position) override;
    void insertAtCursor(const QString &text) override;

    int cursorPosition() const override;
    int cursorAnchor() const override;
    void setCursorPosition(int position) override;
    void clearSelection() override;
    void moveCursorByRows(int rows) override;

    void setMark(int position) override;
    int mark() const override;

    int rowStart(int position) const override;
    int rowEnd(int position) const override;
    int rowLimit(int position) const override;
    int visibleRowCount() const override;
    int positionAtScreenTop() const override;
    int positionAtScreenBottom() const override;

    void setClipboardText(const QString &text) override;
    void copySelection() override;
    void cutSelection() override;
    void pasteClipboard() override;

    void showMessage(const QString &message, int timeoutMs) override;
    void blockModeChanged(bool active) override;

private:
    QTextCursor cursorAt(int position) const;
    QTextCursor cursorSelecting(int from, int to) const;

    QTextEdit *m_edit;
    QTextCursor m_mark; // 本文の編集に合わせて自動でずれる
    bool m_blockActive = false;
};

#endif // TEXTEDITVIEW_H
