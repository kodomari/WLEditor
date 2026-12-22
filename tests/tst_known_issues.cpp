// v1.3.0 の挙動のうち、後のステップで直すもの、または仕様と違うものの記録。
// 直したら、そのステップで期待値を新しい仕様に書き換える（docs/questions.md を参照）。
#include "EditorTestBase.h"

class TestKnownIssues : public EditorTestBase
{
    Q_OBJECT

private slots:
    // ステップ1-3で直す: Ctrl を離して押し直すと、Ctrl キー自体が2打目とみなされて待ちが解除される
    void repressingCtrlCancelsWaiting()
    {
        load("abc\ndef", 6);
        ctrl('Q');
        ctrl('S');
        QCOMPARE(position(), 5); // 行頭（4）ではなく、1文字左への移動になる
    }

    // ステップ1-3で直す: 3秒のタイムアウトをなくし、2打目を待ち続ける
    void waitingTimesOutAfterThreeSeconds()
    {
        load("abc", 1);
        ctrl('Q');
        QTest::qWait(3300);
        letter('S');
        QCOMPARE(text(), QString("asbc"));
    }

    // ステップ1-3で直す: 選択中は、Esc で選択だけが消えて待ち状態が残る
    void escapeInBlockModeKeepsWaiting()
    {
        load("abc", 2);
        chord('K', 'B');
        ctrl('Q');
        escape();
        letter('S');
        QCOMPARE(text(), QString("abc"));
        QCOMPARE(position(), 0);
    }

    // ステップ1-3以降で直す: Ctrl+K C は、履歴があると普通のクリップボードより履歴を優先する
    void pastePrefersHistoryOverClipboard()
    {
        load("abc");
        chord('K', 'B');
        ctrl('D');
        chord('K', 'K');
        QApplication::clipboard()->setText("OTHER");
        load("");
        chord('K', 'C');
        QCOMPARE(text(), QString("a"));
    }

    // 複数行をコピーすると、改行が U+2029 のままクリップボードに入る
    void multiLineCopyPutsParagraphSeparatorOnClipboard()
    {
        load("ab\ncd");
        chord('K', 'B');
        chord('Q', 'C');
        chord('K', 'K');
        QCOMPARE(clipboard(), QString("ab") + QChar(QChar::ParagraphSeparator) + "cd");
    }

    // N のアクセスキーが2項目で重複していて、Alt+F N では新規作成が実行されない
    void altFNewIsAmbiguous()
    {
        load("abc");
        editor->document()->setModified(false);
        QTest::keyClick(editor, Qt::Key_F, Qt::AltModifier);
        QVERIFY(QApplication::activePopupWidget());
        QTest::keyClick(QApplication::activePopupWidget(), Qt::Key_N);
        QVERIFY(QApplication::activePopupWidget()); // メニューが開いたまま
        QCOMPARE(text(), QString("abc"));
        while (QWidget *popup = QApplication::activePopupWidget())
            popup->close();
    }

    // 折り返された行での Ctrl+Y は、画面上の1行に加えて、次の画面行の先頭1文字（a）も消してしまう
    void deleteLineOnWrappedLineEatsOneExtraCharacter()
    {
        editor->setWrapWidth(10);
        load("0123456789abcdefghijABCDE\nnext");
        ctrl('Y');
        QCOMPARE(text(), QString("bcdefghijABCDE\nnext"));
    }

    // Ctrl+Z / Ctrl+V は未実装で、Qt の標準動作（元に戻す / 貼り付け）になる
    void ctrlZandCtrlVUseQtDefaults()
    {
        load("abc");
        ctrl('G');
        QCOMPARE(text(), QString("bc"));
        ctrl('Z');
        QCOMPARE(text(), QString("abc"));
        QApplication::clipboard()->setText("XY");
        setPosition(0);
        ctrl('V');
        QCOMPARE(text(), QString("XYabc"));
    }

    // 仕様では「必須」だが未実装で、押しても何も起きないキー（フェーズ3で実装する）
    void unimplementedKeysDoNothing()
    {
        for (char key : QByteArray("UWNMI")) {
            load("abc\ndef", 5);
            ctrl(key);
            QCOMPARE(text(), QString("abc\ndef"));
            QCOMPARE(position(), 5);
        }
    }
};

QTEST_MAIN(TestKnownIssues)
#include "tst_known_issues.moc"
