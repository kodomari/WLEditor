// 中核部分の文字・単語の区切りが、QTextCursor と同じになることを確かめる。
// Qt のバージョンによる違いも、ここで見つかる。
#include <QtTest>
#include <QTextEdit>

#include "TextEditView.h"
#include "core/TextNavigation.h"

class TestTextEditView : public QObject
{
    Q_OBJECT

private slots:
    void navigationMatchesQTextCursor_data()
    {
        QTest::addColumn<QString>("text");
        QTest::newRow("empty") << QString();
        QTest::newRow("ascii") << QString("foo.bar  (baz)--x_y 1+2=3 \"q\" 'r' `s` ~|\\ \n\n  end. ");
        QTest::newRow("separators") << QString(" !\"#$%&'()*+,-./:;<=>?@[\\]^_`{|}~");
        QTest::newRow("japanese") << QString::fromUtf8("日本語の文章。　次の、文「カッコ」です\nカタカナ ﾊﾝｶｸ １２３");
        QTest::newRow("clusters") << QString::fromUtf8("か\u3099 e\u0301 😀 👨‍👩‍👧 🇯🇵 葛󠄀");
        QTest::newRow("spaces") << QString("a\tb") + QChar(0xa0) + "c" + QChar(0x2028) + "d" + QChar(0x3000) + QChar(0x200b) + "e";
    }

    void navigationMatchesQTextCursor()
    {
        QFETCH(QString, text);
        QTextEdit edit;
        edit.setPlainText(text);
        const TextEditView view(&edit);

        const auto expected = [&](int position, QTextCursor::MoveOperation operation) {
            QTextCursor cursor(edit.document());
            cursor.setPosition(position);
            cursor.movePosition(operation);
            return cursor.position();
        };
        // カーソルが実際に止まる位置（文字の境目）だけを調べる
        for (int p = 0;;) {
            QCOMPARE(TextNavigation::nextCharacter(view, p), expected(p, QTextCursor::NextCharacter));
            QCOMPARE(TextNavigation::previousCharacter(view, p), expected(p, QTextCursor::PreviousCharacter));
            QCOMPARE(TextNavigation::nextWord(view, p), expected(p, QTextCursor::NextWord));
            QCOMPARE(TextNavigation::previousWord(view, p), expected(p, QTextCursor::PreviousWord));
            QCOMPARE(TextNavigation::endOfWord(view, p), expected(p, QTextCursor::EndOfWord));
            const int next = expected(p, QTextCursor::NextCharacter);
            if (next == p)
                break;
            p = next;
        }
    }
};

QTEST_MAIN(TestTextEditView)
#include "tst_text_edit_view.moc"
