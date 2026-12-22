// キー割り当て表と、2段階キーの状態管理の単体テスト（Qt Core のみ）
#include <QtTest>

#include "core/CommandRegistry.h"
#include "core/DefaultKeymap.h"
#include "core/Keymap.h"

using Result = KeyDispatcher::Result;

class TestKeymap : public QObject
{
    Q_OBJECT

    static KeyStroke stroke(const char *text) { return KeyStroke::fromString(QLatin1String(text)); }

private slots:
    void parseKeyStroke()
    {
        QCOMPARE(stroke("Ctrl+K").key, int(Qt::Key_K));
        QCOMPARE(stroke("Ctrl+K").modifiers, Qt::KeyboardModifiers(Qt::ControlModifier));
        QCOMPARE(stroke("F12").key, int(Qt::Key_F12));
        QCOMPARE(stroke("Esc").key, int(Qt::Key_Escape));
        for (const char *text : {"Ctrl+Alt+Shift+Backspace", "Alt+F4", "Ctrl+M", "F1", "Delete", "7"})
            QCOMPARE(stroke(text).toString(), QString(text));
        for (const char *text : {"", "Ctrl+", "Ctl+K", "k", "F13", "Foo", "Ctrl++"})
            QVERIFY2(!stroke(text).isValid(), text);
    }

    void bindRejectsMistakes()
    {
        Keymap keymap;
        QVERIFY(keymap.bind({"Ctrl+E", "a"}));
        QVERIFY(keymap.bind({"Ctrl+K B", "b"}));
        QVERIFY(!keymap.bind({"Ctrl+E B", "c"})); // 1段階の割り当てと重なる
        QVERIFY(!keymap.bind({"Ctrl+K", "c"}));   // 先頭キーと重なる
        QVERIFY(!keymap.bind({"Ctrl+K Ctrl+B", "c"}));
        QVERIFY(!keymap.bind({"Ctrl+K Esc", "c"})); // Esc は待ちの解除に使う
        QVERIFY(!keymap.bind({"Ctrl+K B B", "c"}));
        QVERIFY(!keymap.bind({"Ctrl+?", "c"}));
        QCOMPARE(keymap.bindings().size(), 2);
    }

    void laterRowsOverride()
    {
        Keymap keymap;
        QVERIFY(keymap.bindTable({{"Ctrl+E", "a"}, {"Ctrl+K B", "b"}, {"Ctrl+K C", "c"}}));
        QVERIFY(keymap.bindTable({{"Ctrl+E", "x"}, {"Ctrl+K B", "y"}, {"Ctrl+K C", ""}}));
        QCOMPARE(keymap.command(stroke("Ctrl+E")), QString("x"));
        QCOMPARE(keymap.command(stroke("Ctrl+K"), stroke("B")), QString("y"));
        QCOMPARE(keymap.command(stroke("Ctrl+K"), stroke("C")), QString());
        // 全部取り消せば、先頭キーでもなくなる
        QVERIFY(keymap.bindTable({{"Ctrl+E", ""}, {"Ctrl+K B", ""}}));
        QVERIFY(!keymap.isPrefix(stroke("Ctrl+K")));
        QVERIFY(keymap.bindings().isEmpty());
    }

    void defaultTableIsValid_data()
    {
        QTest::addColumn<int>("platform");
        QTest::newRow("desktop") << int(KeymapPlatform::Desktop);
        QTest::newRow("android") << int(KeymapPlatform::Android);
    }

    void defaultTableIsValid()
    {
        QFETCH(int, platform);
        Keymap keymap;
        QVERIFY(keymap.bindTable(defaultKeyTable(KeymapPlatform(platform))));
        for (const char *prefix : {"Ctrl+K", "Ctrl+Q", "Ctrl+O", "Alt+F"})
            QVERIFY2(keymap.isPrefix(stroke(prefix)), prefix);
    }

    void secondStroke_data()
    {
        QTest::addColumn<QString>("first");
        QTest::addColumn<QString>("second");
        QTest::addColumn<QString>("command"); // 空なら待ちを解除する
        QTest::newRow("alone") << "Ctrl+K" << "B" << "block.begin";
        QTest::newRow("with ctrl") << "Ctrl+K" << "Ctrl+B" << "block.begin";
        QTest::newRow("alt prefix, alone") << "Alt+F" << "S" << "file.save";
        QTest::newRow("alt prefix, with ctrl") << "Alt+F" << "Ctrl+S" << "file.save";
        QTest::newRow("alt prefix, holding alt") << "Alt+F" << "Alt+S" << "file.save";
        QTest::newRow("unassigned") << "Ctrl+K" << "Z" << "";
        QTest::newRow("unassigned, bound alone") << "Ctrl+K" << "Ctrl+E" << "";
        QTest::newRow("prefix again") << "Ctrl+Q" << "Ctrl+Q" << "";
        QTest::newRow("shift") << "Ctrl+K" << "Shift+B" << "";
        QTest::newRow("alt after ctrl") << "Ctrl+K" << "Alt+B" << "";
        QTest::newRow("escape") << "Ctrl+K" << "Esc" << "";
    }

    void secondStroke()
    {
        QFETCH(QString, first);
        QFETCH(QString, second);
        QFETCH(QString, command);
        KeyDispatcher keys(defaultKeymap(KeymapPlatform::Desktop));
        QCOMPARE(keys.press(KeyStroke::fromString(first)).result, Result::Waiting);
        QVERIFY(keys.isWaiting());
        QCOMPARE(keys.prefix().toString(), first);
        const auto outcome = keys.press(KeyStroke::fromString(second));
        QCOMPARE(outcome.command, command);
        QCOMPARE(outcome.result, command.isEmpty() ? Result::Cancelled : Result::Command);
        QVERIFY(!keys.isWaiting());
    }

    void modifiersAndAutoRepeatKeepWaiting()
    {
        KeyDispatcher keys(defaultKeymap(KeymapPlatform::Desktop));
        keys.press(stroke("Ctrl+K"));
        QCOMPARE(keys.press(stroke("Ctrl+K"), true).result, Result::Ignored);
        for (int key : {Qt::Key_Control, Qt::Key_Shift, Qt::Key_Alt, Qt::Key_CapsLock})
            QCOMPARE(keys.press({key, Qt::NoModifier}).result, Result::Ignored);
        QVERIFY(keys.isWaiting());
        QCOMPARE(keys.press(stroke("Ctrl+K")).command, QString("block.copy"));
    }

    void singleStroke()
    {
        KeyDispatcher keys(defaultKeymap(KeymapPlatform::Desktop));
        QCOMPARE(keys.press(stroke("Ctrl+E")).command, QString("cursor.up"));
        QCOMPARE(keys.press(stroke("E")).result, Result::NotBound);
        QCOMPARE(keys.press(stroke("Ctrl+Shift+E")).result, Result::NotBound);
        QVERIFY(keys.wants(stroke("Ctrl+E")));
        QVERIFY(keys.wants(stroke("Alt+F")));
        QVERIFY(!keys.wants(stroke("Alt+V")));
        keys.press(stroke("Ctrl+Q"));
        QVERIFY(keys.wants(stroke("Alt+V"))); // 待っている間は、すべて受け取る
    }

    void commandRegistry()
    {
        CommandRegistry commands;
        int count = 0;
        commands.add("yes", [&] { ++count; });
        commands.addConditional("no", [&] { ++count; return false; });
        QVERIFY(commands.execute("yes"));
        QVERIFY(!commands.execute("no"));
        QCOMPARE(count, 2);
        QVERIFY(!commands.execute("missing"));
    }
};

QTEST_APPLESS_MAIN(TestKeymap)
#include "tst_keymap.moc"
