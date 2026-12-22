#ifndef KEYMAP_H
#define KEYMAP_H

#include <QHash>
#include <QList>
#include <QString>

// 1回の打鍵（修飾キーと、文字や Esc などのキー）
struct KeyStroke {
    int key = 0; // Qt::Key
    Qt::KeyboardModifiers modifiers = Qt::NoModifier;

    bool isValid() const { return key != 0; }
    // Ctrl や Shift など、修飾キーだけの打鍵か
    bool isModifierOnly() const;
    QString toString() const; // "Ctrl+K" など
    static KeyStroke fromString(const QString &text); // 読めなければ isValid() が false

    friend bool operator==(const KeyStroke &a, const KeyStroke &b)
    {
        return a.key == b.key && a.modifiers == b.modifiers;
    }
};

inline size_t qHash(const KeyStroke &stroke, size_t seed = 0)
{
    return qHashMulti(seed, stroke.key, stroke.modifiers.toInt());
}

// キー割り当て表の1行
struct KeyBinding {
    QString keys;    // "Ctrl+E" や、2段階キーなら "Ctrl+K B"
    QString command; // コマンド名。空なら割り当てを取り消す（プラットフォームごとの上書き用）
};

// キー割り当て。表（KeyBinding の並び）から作る
class Keymap
{
public:
    // 後から加えた行が優先される。書き方が正しくない行や、1段階の割り当てと2段階キーの
    // 先頭キーが重なる行は加えずに false を返す
    bool bind(const KeyBinding &binding);
    bool bindTable(const QList<KeyBinding> &table);

    bool isPrefix(const KeyStroke &stroke) const { return m_prefixes.contains(stroke); }
    QString command(const KeyStroke &stroke) const { return m_single.value(stroke); }
    // 2打目は、文字単体でも、Ctrl や先頭キーの修飾キーを押したままでもよい
    QString command(const KeyStroke &prefix, const KeyStroke &second) const;

    QList<KeyBinding> bindings() const; // 今の割り当ての一覧（順不同）

private:
    QHash<KeyStroke, QString> m_single;
    QHash<KeyStroke, QHash<int, QString>> m_prefixes; // 先頭キー → 2打目のキー → コマンド
};

// 打鍵を受け取り、2段階キーの待ち状態を管理して、実行するコマンドを決める
class KeyDispatcher
{
public:
    enum class Result {
        NotBound,  // 割り当てなし。普通のキー入力として扱う
        Ignored,   // 待ち状態に影響しない打鍵（修飾キーだけ、押しっぱなしの繰り返し）
        Waiting,   // 2段階キーの1打目。2打目を待つ
        Cancelled, // 待ち状態を解除した。何もしない
        Command    // command を実行する
    };
    struct Outcome {
        Result result;
        QString command;
    };

    explicit KeyDispatcher(const Keymap &keymap) : m_keymap(keymap) {}

    const Keymap &keymap() const { return m_keymap; }
    Outcome press(const KeyStroke &stroke, bool autoRepeat = false);
    // press() が NotBound 以外を返す打鍵か（状態は変えない）
    bool wants(const KeyStroke &stroke) const;

    bool isWaiting() const { return m_prefix.isValid(); }
    KeyStroke prefix() const { return m_prefix; }
    void cancel() { m_prefix = KeyStroke(); }

private:
    Keymap m_keymap;
    KeyStroke m_prefix; // 待ち状態でなければ無効な値
};

#endif // KEYMAP_H
