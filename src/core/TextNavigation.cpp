#include "TextNavigation.h"
#include "EditorView.h"

#include <QTextBoundaryFinder>

namespace {

// 単語の区切りとして扱う記号（QTextCursor と同じ集合）
bool isWordSeparator(QChar c)
{
    static const QString separators = QStringLiteral(".,?!@#$:;-<>[](){}=/+%&^*'\"`~|\\");
    return separators.contains(c);
}

bool isWordCharacter(QChar c)
{
    return !c.isSpace() && !isWordSeparator(c);
}

} // namespace

namespace TextNavigation {

int nextCharacter(const EditorView &view, int position)
{
    if (position >= view.length())
        return position;
    const EditorView::Paragraph p = view.paragraphAt(position);
    const int offset = position - p.start;
    if (offset >= p.text.size())
        return position + 1; // 次の段落へ
    QTextBoundaryFinder finder(QTextBoundaryFinder::Grapheme, p.text);
    finder.setPosition(offset);
    const int next = int(finder.toNextBoundary());
    return p.start + (next < 0 ? int(p.text.size()) : next);
}

int previousCharacter(const EditorView &view, int position)
{
    if (position <= 0)
        return 0;
    const EditorView::Paragraph p = view.paragraphAt(position);
    const int offset = position - p.start;
    if (offset == 0)
        return position - 1; // 前の段落へ
    QTextBoundaryFinder finder(QTextBoundaryFinder::Grapheme, p.text);
    finder.setPosition(offset);
    const int previous = int(finder.toPreviousBoundary());
    return p.start + qMax(previous, 0);
}

int nextWord(const EditorView &view, int position)
{
    if (position >= view.length())
        return position;
    const EditorView::Paragraph p = view.paragraphAt(position);
    const int size = int(p.text.size());
    int i = position - p.start;
    if (i >= size)
        return position + 1;
    if (isWordSeparator(p.text.at(i))) {
        while (i < size && isWordSeparator(p.text.at(i)))
            ++i;
    } else {
        while (i < size && isWordCharacter(p.text.at(i)))
            ++i;
    }
    while (i < size && p.text.at(i).isSpace())
        ++i;
    return p.start + i;
}

int previousWord(const EditorView &view, int position)
{
    if (position <= 0)
        return 0;
    const EditorView::Paragraph p = view.paragraphAt(position);
    int i = position - p.start;
    if (i == 0)
        return position - 1;
    while (i > 0 && p.text.at(i - 1).isSpace())
        --i;
    if (i > 0 && isWordSeparator(p.text.at(i - 1))) {
        while (i > 0 && isWordSeparator(p.text.at(i - 1)))
            --i;
    } else {
        while (i > 0 && isWordCharacter(p.text.at(i - 1)))
            --i;
    }
    return p.start + i;
}

int endOfWord(const EditorView &view, int position)
{
    const EditorView::Paragraph p = view.paragraphAt(position);
    const int size = int(p.text.size());
    int i = position - p.start;
    if (i >= size)
        return position;
    if (isWordSeparator(p.text.at(i))) {
        while (i < size && isWordSeparator(p.text.at(i)))
            ++i;
    } else {
        while (i < size && isWordCharacter(p.text.at(i)))
            ++i;
    }
    return p.start + i;
}

} // namespace TextNavigation
