// v1.3.0 の挙動のうち、まだ仕様と違うものの記録。
// 直したら、そのステップで期待値を新しい仕様に書き換える（docs/questions.md を参照）。
#include "EditorTestBase.h"

class TestKnownIssues : public EditorTestBase
{
    Q_OBJECT

private slots:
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
