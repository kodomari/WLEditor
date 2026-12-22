// v1.3.0 のキー動作の記録。ステップ1-2、1-3 でも変更せずに通ること。
#include "EditorTestBase.h"

class TestCurrentKeys : public EditorTestBase
{
    Q_OBJECT

private slots:
    // --- ダイヤモンド移動など ---
    void diamondMove()
    {
        load("abc\ndef\nghi", 5); // 2行目の e の前
        ctrl('S');
        QCOMPARE(position(), 4);
        ctrl('D');
        QCOMPARE(position(), 5);
        ctrl('E');
        QCOMPARE(position(), 1);
        ctrl('X');
        QCOMPARE(position(), 5);
        ctrl('X');
        QCOMPARE(position(), 9);
        QCOMPARE(text(), QString("abc\ndef\nghi"));
    }

    void moveStopsAtDocumentEdges()
    {
        load("abc");
        ctrl('S');
        QCOMPARE(position(), 0);
        setPosition(3);
        ctrl('D');
        QCOMPARE(position(), 3);
    }

    void wordMove()
    {
        load("abc def ghi");
        ctrl('F');
        QCOMPARE(position(), 4);
        ctrl('F');
        QCOMPARE(position(), 8);
        ctrl('A');
        QCOMPARE(position(), 4);
        QVERIFY(!editor->textCursor().hasSelection()); // 全選択にならない
    }

    void pageMove()
    {
        load(numberedLines(200));
        const int step = pageStep();
        QVERIFY(step > 1);
        ctrl('C');
        QCOMPARE(line(), step);
        ctrl('C');
        QCOMPARE(line(), step * 2);
        ctrl('R');
        QCOMPARE(line(), step);
        ctrl('R');
        ctrl('R');
        QCOMPARE(line(), 0);
    }

    // --- 削除 ---
    void deleteCharacters()
    {
        load("abcd", 2);
        ctrl('G');
        QCOMPARE(text(), QString("abd"));
        ctrl('H');
        QCOMPARE(text(), QString("ad"));
        QCOMPARE(position(), 1);
    }

    void deleteWordRight()
    {
        load("hello world", 2);
        ctrl('T');
        QCOMPARE(text(), QString("he world"));
    }

    void deleteLine()
    {
        load("abc\ndef\nghi", 5);
        ctrl('Y');
        QCOMPARE(text(), QString("abc\nghi"));
        QCOMPARE(position(), 4);
    }

    // --- Ctrl+Q 系（2打目は文字単体、または Ctrl を押したまま）---
    void ctrlQMove_data()
    {
        QTest::addColumn<char>("key");
        QTest::addColumn<bool>("holdCtrl");
        QTest::addColumn<int>("expected");
        const struct { char key; int expected; } rows[] = {
            {'S', 4}, {'D', 7}, {'R', 0}, {'C', 11}};
        for (const auto &r : rows) {
            QTest::addRow("Ctrl+Q %c", r.key) << r.key << false << r.expected;
            QTest::addRow("Ctrl+Q Ctrl+%c", r.key) << r.key << true << r.expected;
        }
    }

    void ctrlQMove()
    {
        QFETCH(char, key);
        QFETCH(bool, holdCtrl);
        QFETCH(int, expected);
        load("abc\ndef\nghi", 5);
        if (holdCtrl)
            chordHoldingCtrl('Q', key);
        else
            chord('Q', key);
        QCOMPARE(position(), expected);
        QCOMPARE(text(), QString("abc\ndef\nghi"));
    }

    void ctrlQScreenTopAndBottom()
    {
        load(numberedLines(200));
        editor->verticalScrollBar()->setValue(editor->verticalScrollBar()->maximum() / 2);
        const int lineHeight = editor->cursorRect().height();

        chord('Q', 'E');
        const int top = line();
        QVERIFY(top > 0);
        QVERIFY(editor->cursorRect().top() < lineHeight);

        chord('Q', 'X');
        QVERIFY(line() > top);
        QVERIFY(editor->cursorRect().bottom() > editor->viewport()->height() - lineHeight * 2);
    }

    // --- 2段階キーの待ち状態 ---
    void unassignedSecondKeyCancels_data()
    {
        QTest::addColumn<char>("first");
        QTest::newRow("Ctrl+Q Z") << 'Q';
        QTest::newRow("Ctrl+K Z") << 'K';
    }

    void unassignedSecondKeyCancels()
    {
        QFETCH(char, first);
        load("abc", 1);
        chord(first, 'Z');
        QCOMPARE(text(), QString("abc")); // 2打目は入力されない
        QCOMPARE(position(), 1);
        letter('S'); // 待ち状態は解除済みなので、普通の入力になる
        QCOMPARE(text(), QString("asbc"));
    }

    void escapeCancelsWaiting()
    {
        load("abc", 1);
        ctrl('Q');
        escape();
        letter('S');
        QCOMPARE(text(), QString("asbc"));
    }

    // --- 選択とクリップボード ---
    void blockCopyAndPaste_data()
    {
        QTest::addColumn<bool>("holdCtrl");
        QTest::newRow("second key alone") << false;
        QTest::newRow("holding ctrl") << true;
    }

    void blockCopyAndPaste()
    {
        QFETCH(bool, holdCtrl);
        const auto k = [&](char c) { holdCtrl ? chordHoldingCtrl('K', c) : chord('K', c); };
        load("abcdef", 1);
        k('B');
        ctrl('D');
        ctrl('D');
        k('K');
        QCOMPARE(clipboard(), QString("bc"));
        QCOMPARE(text(), QString("abcdef"));
        QCOMPARE(position(), 3);
        QVERIFY(!editor->textCursor().hasSelection());

        chord('Q', 'C');
        k('C');
        QCOMPARE(text(), QString("abcdefbc"));
    }

    void blockCopyBackward()
    {
        load("abcdef", 4);
        chord('K', 'B');
        ctrl('S');
        ctrl('S');
        chord('K', 'K');
        QCOMPARE(clipboard(), QString("cd"));
    }

    void blockWithOtherMoves()
    {
        load("abc def\nghi", 0);
        chord('K', 'B');
        ctrl('F');
        chord('K', 'K');
        QCOMPARE(clipboard(), QString("abc "));

        setPosition(0);
        chord('K', 'B');
        chord('Q', 'D');
        chord('K', 'K');
        QCOMPARE(clipboard(), QString("abc def"));
    }

    void blockCut()
    {
        load("abcdef", 1);
        chord('K', 'B');
        ctrl('D');
        ctrl('D');
        chord('K', 'Y');
        QCOMPARE(text(), QString("adef"));
        QCOMPARE(clipboard(), QString("bc"));
        QCOMPARE(position(), 1);
        chord('K', 'C');
        QCOMPARE(text(), QString("abcdef"));
    }

    void multiLineCopyAndPasteInsideEditor()
    {
        load("ab\ncd\n");
        chord('K', 'B');
        chord('Q', 'C');
        chord('K', 'K');
        chord('K', 'C');
        QCOMPARE(text(), QString("ab\ncd\nab\ncd\n"));
    }

    void copyAndCutWithoutBlockMode()
    {
        QApplication::clipboard()->setText("before");
        load("abc", 1);
        chord('K', 'K');
        chord('K', 'Y');
        QCOMPARE(clipboard(), QString("before")); // 選択なしなら何もしない
        QCOMPARE(text(), QString("abc"));

        // マウスなどによる通常の選択
        editor->selectAll();
        chord('K', 'K');
        QCOMPARE(clipboard(), QString("abc"));
        QVERIFY(!editor->textCursor().hasSelection());
        editor->selectAll();
        chord('K', 'Y');
        QCOMPARE(text(), QString());
    }

    void escapeCancelsBlockMode()
    {
        load("abc");
        chord('K', 'B');
        ctrl('D');
        escape();
        chord('K', 'K');
        QCOMPARE(clipboard(), QString());
        QCOMPARE(position(), 1);
    }

    void pasteFromSystemClipboardWhenHistoryIsEmpty()
    {
        QApplication::clipboard()->setText("XY");
        load("abc", 1);
        chord('K', 'C');
        QCOMPARE(text(), QString("aXYbc"));
    }

    void clipboardHistoryKeepsTenAndWraps()
    {
        load("0123456789ab");
        for (int i = 0; i < 12; ++i) { // 1文字ずつ12件コピーする
            chord('K', 'B');
            ctrl('D');
            chord('K', 'K');
        }
        load("");
        for (int i = 0; i < 11; ++i)
            chord('K', 'V');
        // 新しい順に10件（b から 2 まで）、その次は最新に戻る
        QCOMPARE(text(), QString("ba98765432b"));
    }

    // --- 検索・置換 ---
    void findAndFindNext()
    {
        load("foo bar foo baz foo");
        QString title;
        QTimer::singleShot(100, this, [&] {
            auto *dialog = qobject_cast<QDialog *>(QApplication::activeModalWidget());
            if (!dialog)
                return;
            title = dialog->windowTitle();
            auto *edit = dialog->findChild<QLineEdit *>();
            edit->setText("foo");
            for (auto *button : dialog->findChildren<QPushButton *>()) {
                if (button->text() == "Find Next") {
                    button->click();
                    return;
                }
            }
            dialog->reject();
        });
        chord('Q', 'F');
        QCOMPARE(title, QString("WordStar Search"));
        QCOMPARE(editor->textCursor().selectionStart(), 0);
        ctrl('L');
        QCOMPARE(editor->textCursor().selectionStart(), 8);
        ctrl('L');
        QCOMPARE(editor->textCursor().selectionStart(), 16);
        ctrl('L'); // 末尾まで行ったら先頭に戻る
        QCOMPARE(editor->textCursor().selectionStart(), 0);
    }

    void replaceDialogOpens()
    {
        chord('Q', 'A');
        auto *dialog = window->findChild<FindReplaceDialog *>();
        QVERIFY(dialog);
        QVERIFY(dialog->isVisible());
        dialog->close();
    }

    // --- File メニューのアクセスキー ---
    void altFSaveOverwrites()
    {
        const QString path = tempDir.filePath("save.txt");
        QFile file(path);
        QVERIFY(file.open(QIODevice::WriteOnly));
        file.write("abc\n");
        file.close();

        window->openFileFromArgs(path);
        letter('X');
        QTest::keyClick(editor, Qt::Key_F, Qt::AltModifier);
        QTRY_VERIFY(QApplication::activePopupWidget());
        QTest::keyClick(QApplication::activePopupWidget(), Qt::Key_S);

        QVERIFY(file.open(QIODevice::ReadOnly));
        QCOMPARE(file.readAll(), QByteArray("xabc\n"));
        QVERIFY(!editor->document()->isModified());
    }

    void altFSaveAsOpensDialog()
    {
        QString title;
        QTimer::singleShot(300, this, [&] {
            if (auto *dialog = qobject_cast<QDialog *>(QApplication::activeModalWidget())) {
                title = dialog->windowTitle();
                dialog->reject();
            }
        });
        QTest::keyClick(editor, Qt::Key_F, Qt::AltModifier);
        QVERIFY(QApplication::activePopupWidget());
        QTest::keyClick(QApplication::activePopupWidget(), Qt::Key_A);
        QCOMPARE(title, QString("Save File"));
    }
};

QTEST_MAIN(TestCurrentKeys)
#include "tst_current_keys.moc"
