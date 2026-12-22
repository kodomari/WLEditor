#include "EditorCore.h"
#include "EditorView.h"
#include "TextNavigation.h"

namespace {
constexpr int MaxClipboardHistory = 10;
constexpr int MessageTimeoutMs = 2000;
}

EditorCore::EditorCore(EditorView &view)
    : m_view(view)
{
}

// --- カーソル移動 ---

void EditorCore::moveUp() { m_view.moveCursorByRows(-1); }
void EditorCore::moveDown() { m_view.moveCursorByRows(1); }

void EditorCore::moveLeft() { moveHorizontally(false); }
void EditorCore::moveRight() { moveHorizontally(true); }

void EditorCore::moveHorizontally(bool toRight)
{
    const int position = m_view.cursorPosition();
    // 右から左に書く段落（アラビア語など）では、右が文書の前の方向になる
    const bool forward = toRight != m_view.paragraphAt(position).text.isRightToLeft();
    if (hasSelection()) { // 選択範囲の端に移って、選択を解除する
        const int anchor = m_view.cursorAnchor();
        m_view.setCursorPosition(forward ? qMax(anchor, position) : qMin(anchor, position));
        return;
    }
    m_view.setCursorPosition(forward ? TextNavigation::nextCharacter(m_view, position)
                                     : TextNavigation::previousCharacter(m_view, position));
}

void EditorCore::moveWordLeft()
{
    m_view.setCursorPosition(TextNavigation::previousWord(m_view, m_view.cursorPosition()));
}

void EditorCore::moveWordRight()
{
    m_view.setCursorPosition(TextNavigation::nextWord(m_view, m_view.cursorPosition()));
}

void EditorCore::pageUp() { m_view.moveCursorByRows(-qMax(0, m_view.visibleRowCount() - 1)); }
void EditorCore::pageDown() { m_view.moveCursorByRows(qMax(0, m_view.visibleRowCount() - 1)); }

void EditorCore::moveToRowStart() { m_view.setCursorPosition(m_view.rowStart(m_view.cursorPosition())); }
void EditorCore::moveToRowEnd() { m_view.setCursorPosition(m_view.rowEnd(m_view.cursorPosition())); }
void EditorCore::moveToScreenTop() { m_view.setCursorPosition(m_view.positionAtScreenTop()); }
void EditorCore::moveToScreenBottom() { m_view.setCursorPosition(m_view.positionAtScreenBottom()); }
void EditorCore::moveToFileStart() { m_view.setCursorPosition(0); }
void EditorCore::moveToFileEnd() { m_view.setCursorPosition(m_view.length()); }

// --- 削除 ---

void EditorCore::deleteCharacter()
{
    if (!removeSelection())
        m_view.removeNextCharacter(m_view.cursorPosition());
}

void EditorCore::deletePreviousCharacter()
{
    if (!removeSelection())
        m_view.removePreviousCharacter(m_view.cursorPosition());
}

void EditorCore::deleteWordRight()
{
    const int anchor = m_view.cursorAnchor();
    const int end = TextNavigation::endOfWord(m_view, m_view.cursorPosition());
    if (anchor != end)
        m_view.removeText(anchor, end);
}

void EditorCore::deleteRow()
{
    // 画面上の1行だけを消す。改行で終わる行なら改行ごと、折り返しの途中なら文字だけ
    const int position = m_view.cursorPosition();
    const EditorView::Paragraph paragraph = m_view.paragraphAt(position);
    const int paragraphEnd = paragraph.start + int(paragraph.text.size());
    const int start = m_view.rowStart(position);
    int end = m_view.rowLimit(position);
    if (end == paragraphEnd && end < m_view.length())
        ++end;
    if (start != end)
        m_view.removeText(start, end);
}

// --- ブロック選択とクリップボード ---

void EditorCore::beginBlock()
{
    m_view.setMark(m_view.cursorPosition());
    m_blockMode = true;
    m_view.blockModeChanged(true);
}

void EditorCore::copyBlock()
{
    if (!m_blockMode) {
        if (hasSelection()) {
            m_view.copySelection();
            m_view.clearSelection();
        }
        return;
    }

    const Range range = blockRange();
    if (!range.isEmpty())
        storeInClipboard(m_view.textBetween(range.start, range.end));
    m_blockMode = false;
    m_view.clearSelection();
    m_view.blockModeChanged(false);
    m_view.showMessage(QStringLiteral("Block copied to clipboard"), MessageTimeoutMs);
}

void EditorCore::cutBlock()
{
    if (!m_blockMode) {
        if (hasSelection())
            m_view.cutSelection();
        return;
    }

    const Range range = blockRange();
    if (!range.isEmpty()) {
        storeInClipboard(m_view.textBetween(range.start, range.end));
        m_view.removeText(range.start, range.end);
    }
    endBlock();
    m_view.showMessage(QStringLiteral("Block cut to clipboard"), MessageTimeoutMs);
}

void EditorCore::paste()
{
    m_view.pasteClipboard();
}

void EditorCore::pasteFromHistory()
{
    if (m_clipboardHistory.isEmpty()) {
        m_view.pasteClipboard();
        return;
    }
    m_view.insertAtCursor(m_clipboardHistory.at(m_historyIndex));
    m_historyIndex = (m_historyIndex + 1) % int(m_clipboardHistory.size());
}

bool EditorCore::cancelSelection()
{
    if (m_blockMode) {
        endBlock();
        m_view.clearSelection();
        return true;
    }
    if (hasSelection()) {
        m_view.clearSelection();
        return true;
    }
    return false;
}

EditorCore::Range EditorCore::blockRange() const
{
    const int mark = m_view.mark();
    const int position = m_view.cursorPosition();
    return {qMin(mark, position), qMax(mark, position)};
}

bool EditorCore::hasSelection() const
{
    return m_view.cursorAnchor() != m_view.cursorPosition();
}

bool EditorCore::removeSelection()
{
    if (!hasSelection())
        return false;
    m_view.removeText(m_view.cursorAnchor(), m_view.cursorPosition());
    return true;
}

void EditorCore::storeInClipboard(QString text)
{
    // 他のアプリでも改行になるよう、段落と行の区切りを普通の改行にする
    text.replace(QChar(QChar::ParagraphSeparator), QLatin1Char('\n'));
    text.replace(QChar(QChar::LineSeparator), QLatin1Char('\n'));
    m_view.setClipboardText(text);
    m_clipboardHistory.prepend(text);
    if (m_clipboardHistory.size() > MaxClipboardHistory)
        m_clipboardHistory.removeLast();
    m_historyIndex = 0;
}

void EditorCore::endBlock()
{
    m_blockMode = false;
    m_view.blockModeChanged(false);
}
