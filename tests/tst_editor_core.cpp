// 中核部分（EditorCore、TextNavigation）の単体テスト。
// Qt Core とテスト用の簡単な画面だけで動き、ウィジェットは使わない。
#include <QtTest>

#include "core/EditorCore.h"
#include "core/EditorView.h"
#include "core/TextNavigation.h"

// 文字列1本で本文を持つ、テスト用の画面。width 文字で折り返す（0 なら折り返さない）
class FakeView : public EditorView
{
public:
    QString body;
    int position = 0;
    int anchor = 0;
    int markPosition = 0;
    int width = 0;
    int visibleRows = 5;
    int screenTop = 0;
    int screenBottom = 0;
    QString clipboard;
    QString message;

    explicit FakeView(const QString &text = QString(), int cursor = 0)
        : body(text), position(cursor), anchor(cursor) {}

    int length() const override { return int(body.size()); }
    Paragraph paragraphAt(int pos) const override
    {
        const int start = pos == 0 ? 0 : int(body.lastIndexOf('\n', pos - 1)) + 1;
        int end = int(body.indexOf('\n', pos));
        if (end < 0)
            end = length();
        return {start, body.mid(start, end - start)};
    }
    QString textBetween(int start, int end) const override
    {
        return body.mid(start, end - start).replace('\n', QChar(QChar::ParagraphSeparator));
    }
    void removeText(int from, int to) override
    {
        const int start = qMin(from, to);
        const int count = qAbs(to - from);
        body.remove(start, count);
        for (int *p : {&position, &anchor, &markPosition}) {
            if (*p > start)
                *p = qMax(start, *p - count);
        }
    }
    void removeNextCharacter(int pos) override
    {
        removeText(TextNavigation::nextCharacter(*this, pos), pos);
    }
    void removePreviousCharacter(int pos) override
    {
        if (pos > 0)
            removeText(pos - 1, pos);
    }
    void insertAtCursor(const QString &text) override
    {
        removeText(anchor, position);
        const int at = position;
        body.insert(at, text);
        for (int *p : {&position, &anchor, &markPosition}) {
            if (*p >= at)
                *p += int(text.size());
        }
    }

    int cursorPosition() const override { return position; }
    int cursorAnchor() const override { return anchor; }
    void setCursorPosition(int pos) override { position = anchor = pos; }
    void clearSelection() override { anchor = position; }
    void moveCursorByRows(int rows) override
    {
        const int column = position - rowStart(position);
        for (; rows < 0 && rowStart(position) > 0; ++rows)
            position = rowStart(rowStart(position) - 1);
        for (; rows > 0 && nextRowStart(position) >= 0; --rows)
            position = nextRowStart(position);
        setCursorPosition(qMin(position + column, rowEnd(position)));
    }

    void setMark(int pos) override { markPosition = pos; }
    int mark() const override { return markPosition; }

    int rowStart(int pos) const override
    {
        const Paragraph p = paragraphAt(pos);
        return width ? p.start + (pos - p.start) / width * width : p.start;
    }
    int rowEnd(int pos) const override
    {
        const Paragraph p = paragraphAt(pos);
        const int end = p.start + int(p.text.size());
        return width ? qMin(rowStart(pos) + width, end) : end;
    }
    int rowLimit(int pos) const override { return rowEnd(pos); }
    int visibleRowCount() const override { return visibleRows; }
    int positionAtScreenTop() const override { return screenTop; }
    int positionAtScreenBottom() const override { return screenBottom; }

    void setClipboardText(const QString &text) override { clipboard = text; }
    void copySelection() override { clipboard = body.mid(qMin(anchor, position), qAbs(position - anchor)); }
    void cutSelection() override
    {
        copySelection();
        removeText(anchor, position);
    }
    void pasteClipboard() override { insertAtCursor(clipboard); }

    void showMessage(const QString &text, int) override { message = text; }
    void blockModeChanged(bool) override {}

private:
    int nextRowStart(int pos) const
    {
        const int end = rowEnd(pos);
        if (end >= length())
            return -1;
        return body.at(end) == '\n' ? end + 1 : end;
    }
};

class TestEditorCore : public QObject
{
    Q_OBJECT

private slots:
    void moveByCharacter()
    {
        FakeView view(QString::fromUtf8("a😀か\u3099\nb"));
        EditorCore core(view);
        // a / 絵文字（2単位）/ か+結合濁点（2単位）/ 改行 / b
        for (int expected : {1, 3, 5, 6, 7, 7}) {
            core.moveRight();
            QCOMPARE(view.position, expected);
        }
        for (int expected : {6, 5, 3, 1, 0, 0}) {
            core.moveLeft();
            QCOMPARE(view.position, expected);
        }
    }

    void moveWithSelectionGoesToItsEdge()
    {
        FakeView view("abcdef");
        EditorCore core(view);
        view.anchor = 1;
        view.position = 4;
        core.moveLeft();
        QCOMPARE(view.position, 1);
        QCOMPARE(view.anchor, 1);
        view.position = 4;
        core.moveRight();
        QCOMPARE(view.position, 4);
        QCOMPARE(view.anchor, 4);
    }

    void moveInRightToLeftParagraph()
    {
        FakeView view(QString::fromUtf8("אבג"), 1);
        EditorCore core(view);
        core.moveLeft();
        QCOMPARE(view.position, 2);
        core.moveRight();
        QCOMPARE(view.position, 1);
    }

    void moveByWord()
    {
        FakeView view(QString::fromUtf8("foo.bar  日本語　x\n\ny"));
        EditorCore core(view);
        const QList<int> stops = {0, 3, 4, 9, 13, 14, 15, 16, 17};
        for (int i = 1; i < stops.size(); ++i) {
            core.moveWordRight();
            QCOMPARE(view.position, stops[i]);
        }
        core.moveWordRight();
        QCOMPARE(view.position, 17);
        for (int i = int(stops.size()) - 2; i >= 0; --i) {
            core.moveWordLeft();
            QCOMPARE(view.position, stops[i]);
        }
        core.moveWordLeft();
        QCOMPARE(view.position, 0);
    }

    void moveByRowScreenAndFile()
    {
        FakeView view("0123456789\nabc", 5);
        view.width = 4;
        view.screenTop = 4;
        view.screenBottom = 11;
        EditorCore core(view);
        core.moveToRowStart();
        QCOMPARE(view.position, 4);
        core.moveDown();
        QCOMPARE(view.position, 8);
        core.moveUp();
        core.moveUp();
        QCOMPARE(view.position, 0);
        core.pageDown(); // 画面の行数 - 1 だけ動く
        QCOMPARE(view.position, 11);
        core.moveToRowEnd();
        QCOMPARE(view.position, 14);
        core.moveToScreenTop();
        QCOMPARE(view.position, 4);
        core.moveToScreenBottom();
        QCOMPARE(view.position, 11);
        core.pageUp();
        QCOMPARE(view.position, 0);
        core.moveToFileEnd();
        QCOMPARE(view.position, 14);
        core.moveToFileStart();
        QCOMPARE(view.position, 0);
    }

    void pageMoveOnTinyScreen()
    {
        FakeView view("a\nb\nc", 2);
        view.visibleRows = 0;
        EditorCore core(view);
        core.pageDown();
        core.pageUp();
        QCOMPARE(view.position, 2);
    }

    void deletion()
    {
        FakeView view("hello world\nabc", 2);
        EditorCore core(view);
        core.deleteCharacter();
        QCOMPARE(view.body, QString("helo world\nabc"));
        core.deletePreviousCharacter();
        QCOMPARE(view.body, QString("hlo world\nabc"));
        core.deleteWordRight();
        QCOMPARE(view.body, QString("h world\nabc"));
        core.deleteRow();
        QCOMPARE(view.body, QString("abc"));
        core.deleteRow();
        QCOMPARE(view.body, QString());
        core.deleteRow();
        core.deleteCharacter();
        core.deletePreviousCharacter();
        core.deleteWordRight();
        QCOMPARE(view.body, QString());
    }

    void deleteRowOnWrappedText()
    {
        FakeView view("0123456789abcde\nnext", 3);
        view.width = 10;
        EditorCore core(view);
        core.deleteRow(); // 折り返しの途中の行は、文字だけ
        QCOMPARE(view.body, QString("abcde\nnext"));
        QCOMPARE(view.position, 0);
        core.deleteRow(); // 改行で終わる行は、改行ごと
        QCOMPARE(view.body, QString("next"));
        core.deleteRow();
        QCOMPARE(view.body, QString());
    }

    void copyUsesPlainNewlines()
    {
        FakeView view("ab\ncd");
        EditorCore core(view);
        core.beginBlock();
        core.moveToFileEnd();
        core.copyBlock();
        QCOMPARE(view.clipboard, QString("ab\ncd"));
    }

    void pasteIgnoresHistory()
    {
        FakeView view("a");
        EditorCore core(view);
        core.beginBlock();
        core.moveRight();
        core.cutBlock();
        view.clipboard = "OTHER";
        core.paste();
        QCOMPARE(view.body, QString("OTHER"));
        core.pasteFromHistory();
        QCOMPARE(view.body, QString("OTHERa"));
    }

    void deletionRemovesSelection()
    {
        for (int i = 0; i < 2; ++i) {
            FakeView view("abcdef");
            EditorCore core(view);
            view.anchor = 4;
            view.position = 1;
            i ? core.deleteCharacter() : core.deletePreviousCharacter();
            QCOMPARE(view.body, QString("aef"));
        }
    }

    void blockCopyCutAndPaste()
    {
        FakeView view("abcdef", 4);
        EditorCore core(view);
        core.beginBlock();
        QVERIFY(core.isBlockMode());
        core.moveLeft();
        core.moveLeft();
        core.copyBlock();
        QVERIFY(!core.isBlockMode());
        QCOMPARE(view.clipboard, QString("cd"));
        QCOMPARE(view.message, QString("Block copied to clipboard"));

        core.beginBlock();
        core.moveToFileEnd();
        core.cutBlock();
        QCOMPARE(view.body, QString("ab"));
        QCOMPARE(view.clipboard, QString("cdef"));
        QCOMPARE(view.message, QString("Block cut to clipboard"));
        core.paste();
        QCOMPARE(view.body, QString("abcdef"));
    }

    void emptyBlockLeavesClipboardAlone()
    {
        FakeView view("abc", 1);
        view.clipboard = "before";
        EditorCore core(view);
        core.beginBlock();
        core.copyBlock();
        core.beginBlock();
        core.cutBlock();
        QCOMPARE(view.clipboard, QString("before"));
        QCOMPARE(view.body, QString("abc"));
        QVERIFY(!core.isBlockMode());
    }

    void cancelSelection()
    {
        FakeView view("abc");
        EditorCore core(view);
        QVERIFY(!core.cancelSelection());
        view.position = 2;
        QVERIFY(core.cancelSelection());
        QCOMPARE(view.anchor, 2);
        core.beginBlock();
        QVERIFY(core.cancelSelection());
        QVERIFY(!core.isBlockMode());
        QVERIFY(!core.cancelSelection());
    }

    void historyKeepsTenAndWraps()
    {
        FakeView view("0123456789ab");
        EditorCore core(view);
        for (int i = 0; i < 12; ++i) {
            core.beginBlock();
            core.moveRight();
            core.copyBlock();
        }
        view.body.clear();
        view.setCursorPosition(0);
        for (int i = 0; i < 11; ++i)
            core.pasteFromHistory();
        QCOMPARE(view.body, QString("ba98765432b"));
    }
};

QTEST_APPLESS_MAIN(TestEditorCore)
#include "tst_editor_core.moc"
