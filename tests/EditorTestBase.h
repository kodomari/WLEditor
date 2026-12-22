#ifndef EDITORTESTBASE_H
#define EDITORTESTBASE_H

#include <QtTest>
#include <QClipboard>
#include <QScrollBar>
#include <QTemporaryDir>
#include <memory>

#include "MainWindow.h"

// MainWindow を表示し、実際のキーボードに近い順序でキーイベントを送るための土台
class EditorTestBase : public QObject
{
    Q_OBJECT

protected:
    std::unique_ptr<MainWindow> window;
    CustomTextEdit *editor = nullptr;
    QTemporaryDir tempDir;

    static void sendKey(QWidget *w, bool press, int key, Qt::KeyboardModifiers mods, const QString &text)
    {
        QTest::simulateEvent(w, press, key, mods, text, false);
    }

    void ctrlDown() { sendKey(editor, true, Qt::Key_Control, Qt::NoModifier, QString()); }
    void ctrlUp() { sendKey(editor, false, Qt::Key_Control, Qt::ControlModifier, QString()); }

    // Ctrl を押している間の文字キー
    void letterWithCtrl(char c)
    {
        const QString text(QChar(c - 'A' + 1));
        sendKey(editor, true, c, Qt::ControlModifier, text);
        sendKey(editor, false, c, Qt::ControlModifier, text);
    }

    // 文字キー単体
    void letter(char c)
    {
        const QString text = QString(QChar(c)).toLower();
        sendKey(editor, true, c, Qt::NoModifier, text);
        sendKey(editor, false, c, Qt::NoModifier, text);
    }

    // Ctrl+文字（Ctrl を押して、文字を打って、Ctrl を離す）
    void ctrl(char c)
    {
        ctrlDown();
        letterWithCtrl(c);
        ctrlUp();
    }

    // 2段階キー: Ctrl+first を離してから、second を単体で打つ
    void chord(char first, char second)
    {
        ctrl(first);
        letter(second);
    }

    // 2段階キー: Ctrl を押したまま first、second と打つ
    void chordHoldingCtrl(char first, char second)
    {
        ctrlDown();
        letterWithCtrl(first);
        letterWithCtrl(second);
        ctrlUp();
    }

    void escape() { QTest::keyClick(editor, Qt::Key_Escape); }

    void load(const QString &text, int position = 0)
    {
        editor->setPlainText(text);
        setPosition(position);
    }

    void setPosition(int position)
    {
        QTextCursor cursor = editor->textCursor();
        cursor.setPosition(position);
        editor->setTextCursor(cursor);
    }

    int position() const { return editor->textCursor().position(); }
    int line() const { return editor->textCursor().blockNumber(); }
    QString text() const { return editor->toPlainText(); }
    static QString clipboard() { return QApplication::clipboard()->text(); }

    static QString numberedLines(int count)
    {
        QStringList lines;
        for (int i = 0; i < count; ++i)
            lines << QString("line%1").arg(i);
        return lines.join('\n');
    }

    // 現行の Ctrl+R / Ctrl+C が1回で動く行数
    int pageStep() const
    {
        return editor->viewport()->height() / QFontMetrics(editor->font()).height() - 1;
    }

private slots:
    void initTestCase()
    {
        // 普段使っている設定ファイルに触れないようにする
        QVERIFY(tempDir.isValid());
        QCoreApplication::setOrganizationName("WLEditorTest");
        QCoreApplication::setApplicationName("WLEditorTest");
        QSettings::setPath(QSettings::NativeFormat, QSettings::UserScope, tempDir.path());
    }

    void init()
    {
        QSettings().clear();
        QApplication::clipboard()->clear();
        window = std::make_unique<MainWindow>();
        editor = window->findChild<CustomTextEdit *>();
        QVERIFY(editor);
        window->show();
        window->activateWindow();
        QVERIFY(QTest::qWaitForWindowActive(window.get()));
        editor->setFocus();
        QVERIFY(editor->hasFocus());
    }

    void cleanup()
    {
        editor = nullptr;
        window.reset();
    }
};

#endif // EDITORTESTBASE_H
