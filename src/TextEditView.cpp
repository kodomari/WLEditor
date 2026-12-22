#include "TextEditView.h"

#include <QAbstractTextDocumentLayout>
#include <QApplication>
#include <QClipboard>
#include <QFontMetrics>
#include <QMainWindow>
#include <QStatusBar>
#include <QTextBlock>
#include <QTextDocument>
#include <QTextEdit>
#include <QTextLayout>

TextEditView::TextEditView(QTextEdit *edit)
    : m_edit(edit)
{
}

QTextCursor TextEditView::cursorAt(int position) const
{
    QTextCursor cursor(m_edit->document());
    cursor.setPosition(position);
    return cursor;
}

QTextCursor TextEditView::cursorSelecting(int from, int to) const
{
    QTextCursor cursor = cursorAt(from);
    cursor.setPosition(to, QTextCursor::KeepAnchor);
    return cursor;
}

int TextEditView::length() const
{
    return m_edit->document()->characterCount() - 1; // 末尾に必ずある段落の区切りを除く
}

EditorView::Paragraph TextEditView::paragraphAt(int position) const
{
    const QTextBlock block = m_edit->document()->findBlock(position);
    return {block.position(), block.text()};
}

QString TextEditView::textBetween(int start, int end) const
{
    return cursorSelecting(start, end).selectedText();
}

void TextEditView::removeText(int from, int to)
{
    cursorSelecting(from, to).removeSelectedText();
}

void TextEditView::removeNextCharacter(int position)
{
    cursorAt(position).deleteChar();
}

void TextEditView::removePreviousCharacter(int position)
{
    cursorAt(position).deletePreviousChar();
}

void TextEditView::insertAtCursor(const QString &text)
{
    m_edit->insertPlainText(text);
}

int TextEditView::cursorPosition() const
{
    return m_edit->textCursor().position();
}

int TextEditView::cursorAnchor() const
{
    return m_edit->textCursor().anchor();
}

void TextEditView::setCursorPosition(int position)
{
    QTextCursor cursor = m_edit->textCursor();
    cursor.setPosition(position);
    m_edit->setTextCursor(cursor);
}

void TextEditView::clearSelection()
{
    QTextCursor cursor = m_edit->textCursor();
    cursor.clearSelection();
    m_edit->setTextCursor(cursor);
}

void TextEditView::moveCursorByRows(int rows)
{
    const QTextCursor::MoveOperation operation = rows < 0 ? QTextCursor::Up : QTextCursor::Down;
    QTextCursor cursor = m_edit->textCursor();
    for (int i = 0; i < qAbs(rows); ++i) {
        if (!cursor.movePosition(operation))
            break;
    }
    m_edit->setTextCursor(cursor);
}

void TextEditView::setMark(int position)
{
    m_mark = cursorAt(position);
}

int TextEditView::mark() const
{
    return m_mark.position();
}

int TextEditView::rowStart(int position) const
{
    QTextCursor cursor = cursorAt(position);
    cursor.movePosition(QTextCursor::StartOfLine);
    return cursor.position();
}

int TextEditView::rowEnd(int position) const
{
    QTextCursor cursor = cursorAt(position);
    cursor.movePosition(QTextCursor::EndOfLine);
    return cursor.position();
}

int TextEditView::rowLimit(int position) const
{
    const QTextBlock block = m_edit->document()->findBlock(position);
    // まだレイアウトされていない段落なら、ここでレイアウトさせる
    m_edit->document()->documentLayout()->blockBoundingRect(block);
    const QTextLine line = block.layout()->lineForTextPosition(position - block.position());
    if (!line.isValid())
        return block.position() + block.length() - 1;
    return block.position() + line.textStart() + line.textLength();
}

int TextEditView::visibleRowCount() const
{
    return m_edit->viewport()->height() / QFontMetrics(m_edit->font()).height();
}

int TextEditView::positionAtScreenTop() const
{
    return m_edit->cursorForPosition(QPoint(0, 0)).position();
}

int TextEditView::positionAtScreenBottom() const
{
    return m_edit->cursorForPosition(QPoint(0, m_edit->viewport()->height())).position();
}

void TextEditView::setClipboardText(const QString &text)
{
    QApplication::clipboard()->setText(text);
}

void TextEditView::copySelection() { m_edit->copy(); }
void TextEditView::cutSelection() { m_edit->cut(); }
void TextEditView::pasteClipboard() { m_edit->paste(); }

void TextEditView::showMessage(const QString &message, int timeoutMs)
{
    if (auto *mainWindow = qobject_cast<QMainWindow *>(m_edit->window()))
        mainWindow->statusBar()->showMessage(message, timeoutMs);
}

void TextEditView::blockModeChanged(bool active)
{
    m_blockActive = active;
    refreshBlockHighlight();
}

void TextEditView::refreshBlockHighlight()
{
    QList<QTextEdit::ExtraSelection> selections;
    if (m_blockActive && mark() != cursorPosition()) {
        QTextEdit::ExtraSelection selection;
        selection.cursor = cursorSelecting(mark(), cursorPosition());
        selection.format.setBackground(QColor(Qt::blue).lighter(160));
        selections.append(selection);
    }
    m_edit->setExtraSelections(selections);
}
