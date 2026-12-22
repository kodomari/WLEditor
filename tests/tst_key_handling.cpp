// 2段階キー、キーマップとメニューの連携、ステップ1-3で仕様に合わせた動作のテスト
#include "EditorTestBase.h"

#include <QInputMethodEvent>

class TestKeyHandling : public EditorTestBase
{
    Q_OBJECT

    void altF() { QTest::keyClick(editor, Qt::Key_F, Qt::AltModifier); }
    QString statusMessage() const { return window->statusBar()->currentMessage(); }

    // 次に開くダイアログの題名を調べて閉じる
    void rejectNextDialog(QString *title)
    {
        QTimer::singleShot(200, this, [title] {
            if (auto *dialog = qobject_cast<QDialog *>(QApplication::activeModalWidget())) {
                *title = dialog->windowTitle();
                dialog->reject();
            }
        });
    }

private slots:
    void everyBindingHasCommand()
    {
        const QList<KeyBinding> bindings = editor->keymap().bindings();
        QVERIFY(!bindings.isEmpty());
        for (const KeyBinding &binding : bindings)
            QVERIFY2(editor->commands().contains(binding.command), qPrintable(binding.keys + " " + binding.command));
    }

    // --- 待ち状態 ---
    void secondKeyAfterRepressingCtrl()
    {
        load("abc\ndef", 6);
        ctrl('Q');
        ctrl('S');
        QCOMPARE(position(), 4);
        ctrl('K');
        ctrl('B');
        ctrl('D');
        ctrl('K');
        ctrl('K');
        QCOMPARE(clipboard(), QString("d"));
    }

    void waitingNeverTimesOut()
    {
        load("abc", 2);
        ctrl('Q');
        QTest::qWait(3300); // 以前は3秒で解除していた
        QCOMPARE(statusMessage(), QString("Ctrl+Q pressed, waiting for second key..."));
        letter('S');
        QCOMPARE(position(), 0);
        QCOMPARE(text(), QString("abc"));
        QCOMPARE(statusMessage(), QString());
    }

    void statusBarShowsPrefix()
    {
        ctrl('K');
        QCOMPARE(statusMessage(), QString("Ctrl+K pressed, waiting for second key..."));
        escape();
        QCOMPARE(statusMessage(), QString());
        ctrl('O');
        QCOMPARE(statusMessage(), QString("Ctrl+O pressed, waiting for second key..."));
        letter('Z');
        QCOMPARE(statusMessage(), QString());
        altF();
        QCOMPARE(statusMessage(), QString("Alt+F pressed, waiting for second key..."));
        escape();
    }

    void escapeWhileWaitingKeepsBlock()
    {
        load("abc");
        chord('K', 'B');
        ctrl('D');
        ctrl('Q');
        escape(); // 1回目は待ちの解除だけ
        chord('K', 'K');
        QCOMPARE(clipboard(), QString("a"));
    }

    void secondKeyIsNotTakenByShortcuts()
    {
        load("foo foo");
        ctrl('Q');
        ctrl('L'); // 「次を検索」にならず、待ちが解除されるだけ
        QVERIFY(!QApplication::activeModalWidget());
        ctrl('Q');
        QTest::keyClick(editor, Qt::Key_V, Qt::AltModifier); // View メニューも開かない
        QVERIFY(!QApplication::activePopupWidget());
        letter('X');
        QCOMPARE(text(), QString("xfoo foo"));
    }

    void inputMethodCommitCancelsWaiting()
    {
        load("");
        ctrl('Q');
        QInputMethodEvent commit;
        commit.setCommitString(QString::fromUtf8("日本"));
        QApplication::sendEvent(editor, &commit);
        letter('S');
        QCOMPARE(text(), QString::fromUtf8("日本s"));
        QCOMPARE(statusMessage(), QString());
    }

    // --- Alt+F、Ctrl+O、1段階のショートカット ---
    void altFNew()
    {
        load("abc");
        editor->document()->setModified(false);
        altF();
        QVERIFY(!QApplication::activePopupWidget());
        letter('N');
        QCOMPARE(text(), QString());
    }

    void altFHoldingAlt()
    {
        load("abc");
        editor->document()->setModified(false);
        altF();
        QTest::keyClick(editor, Qt::Key_N, Qt::AltModifier);
        QCOMPARE(text(), QString());
    }

    void otherMenusStillOpenByAccessKey()
    {
        QTest::keyClick(editor, Qt::Key_V, Qt::AltModifier);
        QVERIFY(QApplication::activePopupWidget());
        QApplication::activePopupWidget()->close();
    }

    void fileMenuAccessKeysAreUnique()
    {
        auto *menu = qobject_cast<QMenu *>(window->menuBar()->actions().first()->menu());
        QVERIFY(menu);
        QSet<QString> seen;
        for (QAction *action : menu->actions()) {
            if (action->isSeparator())
                continue;
            const QString key = QKeySequence::mnemonic(action->text()).toString();
            QVERIFY2(!key.isEmpty() && !seen.contains(key), qPrintable(action->text()));
            seen.insert(key);
        }
        QVERIFY(seen.contains("Alt+W"));
    }

    void ctrlORAsksWrapWidth()
    {
        QString title;
        rejectNextDialog(&title);
        chord('O', 'R');
        QCOMPARE(title, QString("Wrap Width"));
    }

    void shortcutWorksOutsideEditor()
    {
        window->findChild<QSpinBox *>()->setFocus();
        QTest::keyClick(QApplication::focusWidget(), Qt::Key_F3);
        auto *dialog = window->findChild<FindReplaceDialog *>();
        QVERIFY(dialog && dialog->isVisible());
        dialog->close();
    }

    // --- クリップボード ---
    void pasteUsesSystemClipboard()
    {
        load("abc");
        chord('K', 'B');
        ctrl('D');
        chord('K', 'K');
        QApplication::clipboard()->setText("OTHER");
        load("");
        chord('K', 'C');
        QCOMPARE(text(), QString("OTHER"));
        chord('K', 'V');
        QCOMPARE(text(), QString("OTHERa"));
    }

    void multiLineCopyUsesPlainNewline()
    {
        load("ab\ncd");
        chord('K', 'B');
        chord('Q', 'C');
        chord('K', 'K');
        QCOMPARE(clipboard(), QString("ab\ncd"));
        load("");
        chord('K', 'V');
        QCOMPARE(text(), QString("ab\ncd"));
        QCOMPARE(editor->document()->blockCount(), 2);
    }

    // --- 画面上の1行の削除 ---
    void deleteRow_data()
    {
        QTest::addColumn<QString>("before");
        QTest::addColumn<int>("position");
        QTest::addColumn<QString>("after");
        QTest::newRow("wrapped, first row") << "0123456789abcde\nnext" << 3 << "abcde\nnext";
        QTest::newRow("wrapped, start of second row") << "0123456789abcde\nnext" << 10 << "0123456789next";
        QTest::newRow("wrapped, end of paragraph") << "0123456789abcde\nnext" << 15 << "0123456789next";
        QTest::newRow("wrapped at space") << "aaaa bbbb cccc dddd" << 1 << "cccc dddd";
        QTest::newRow("exactly one row") << "0123456789\nnext" << 0 << "next";
        QTest::newRow("empty row") << "a\n\nb" << 2 << "a\nb";
        QTest::newRow("last row") << "a\nb" << 2 << "a\n";
        QTest::newRow("japanese") << QString::fromUtf8("あいうえおかきくけこ\n次") << 0
                                  << QString();
    }

    void deleteRow()
    {
        QFETCH(QString, before);
        QFETCH(int, position);
        QFETCH(QString, after);
        editor->setWrapWidth(10);
        load(before, position);
        if (after.isNull()) { // 折り返し位置がフォントで変わるので、画面行の先頭を調べて決める
            QTextCursor cursor = editor->textCursor();
            cursor.movePosition(QTextCursor::Down);
            QVERIFY(cursor.position() > 0);
            after = before.mid(cursor.position());
        }
        ctrl('Y');
        QCOMPARE(text(), after);
        ctrl('Z'); // 1回の Undo で戻る
        QCOMPARE(text(), before);
    }

    // --- 選択中の表示 ---
    void blockModeOnlyColorsRange()
    {
        editor->setCursorWidth(0);
        load("abc def");
        const QImage plain = editor->viewport()->grab().toImage();
        chord('K', 'B');
        QTest::qWait(20);
        QCOMPARE(editor->viewport()->grab().toImage(), plain); // 案内文も開始位置の印も出ない

        ctrl('D');
        ctrl('D');
        QCOMPARE(editor->extraSelections().size(), 1);
        QCOMPARE(editor->extraSelections().first().cursor.selectedText(), QString("ab"));
        QVERIFY(editor->viewport()->grab().toImage() != plain);
        ctrl('S');
        QCOMPARE(editor->extraSelections().first().cursor.selectedText(), QString("a"));
        chord('K', 'K');
        QVERIFY(editor->extraSelections().isEmpty());
        QVERIFY(clipboard() == "a");
    }
};

QTEST_MAIN(TestKeyHandling)
#include "tst_key_handling.moc"
