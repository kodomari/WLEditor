#include "Keymap.h"

#include <QStringList>

namespace {

struct NamedKey {
    const char *name;
    int key;
};

const NamedKey namedKeys[] = {
    {"Esc", Qt::Key_Escape},
    {"Enter", Qt::Key_Return},
    {"Tab", Qt::Key_Tab},
    {"Backspace", Qt::Key_Backspace},
    {"Delete", Qt::Key_Delete},
};

struct NamedModifier {
    const char *name;
    Qt::KeyboardModifier modifier;
};

const NamedModifier namedModifiers[] = {
    {"Ctrl", Qt::ControlModifier},
    {"Alt", Qt::AltModifier},
    {"Shift", Qt::ShiftModifier},
    {"Meta", Qt::MetaModifier},
};

int keyFromName(const QString &name)
{
    for (const NamedKey &named : namedKeys) {
        if (name == QLatin1String(named.name))
            return named.key;
    }
    if (name.size() == 1) {
        const char16_t c = name.at(0).unicode();
        // 文字と数字は、Qt::Key の値が文字コードと同じ
        if ((c >= u'A' && c <= u'Z') || (c >= u'0' && c <= u'9'))
            return c;
    }
    if (name.startsWith(QLatin1Char('F'))) {
        bool ok = false;
        const int number = name.mid(1).toInt(&ok);
        if (ok && number >= 1 && number <= 12)
            return Qt::Key_F1 + number - 1;
    }
    return 0;
}

QString nameOfKey(int key)
{
    for (const NamedKey &named : namedKeys) {
        if (key == named.key)
            return QLatin1String(named.name);
    }
    if (key >= Qt::Key_F1 && key <= Qt::Key_F12)
        return QLatin1Char('F') + QString::number(key - Qt::Key_F1 + 1);
    return QString(QChar(key));
}

} // namespace

bool KeyStroke::isModifierOnly() const
{
    switch (key) {
    case Qt::Key_Control:
    case Qt::Key_Shift:
    case Qt::Key_Alt:
    case Qt::Key_AltGr:
    case Qt::Key_Meta:
    case Qt::Key_Super_L:
    case Qt::Key_Super_R:
    case Qt::Key_CapsLock:
        return true;
    default:
        return false;
    }
}

QString KeyStroke::toString() const
{
    QString text;
    for (const NamedModifier &named : namedModifiers) {
        if (modifiers & named.modifier)
            text += QLatin1String(named.name) + QLatin1Char('+');
    }
    return text + nameOfKey(key);
}

KeyStroke KeyStroke::fromString(const QString &text)
{
    QStringList parts = text.split(QLatin1Char('+'));
    KeyStroke stroke;
    stroke.key = keyFromName(parts.takeLast());
    for (const QString &part : std::as_const(parts)) {
        bool known = false;
        for (const NamedModifier &named : namedModifiers) {
            if (part == QLatin1String(named.name)) {
                stroke.modifiers |= named.modifier;
                known = true;
            }
        }
        if (!known)
            return KeyStroke();
    }
    return stroke;
}

bool Keymap::bind(const KeyBinding &binding)
{
    const QStringList parts = binding.keys.split(QLatin1Char(' '));
    const KeyStroke first = KeyStroke::fromString(parts.first());
    if (parts.size() > 2 || !first.isValid())
        return false;

    if (parts.size() == 1) {
        if (binding.command.isEmpty())
            m_single.remove(first);
        else if (m_prefixes.contains(first))
            return false;
        else
            m_single.insert(first, binding.command);
        return true;
    }

    const KeyStroke second = KeyStroke::fromString(parts.last());
    if (!second.isValid() || second.modifiers != Qt::NoModifier || second.key == Qt::Key_Escape)
        return false;
    if (binding.command.isEmpty()) {
        const auto prefix = m_prefixes.find(first);
        if (prefix != m_prefixes.end()) {
            prefix->remove(second.key);
            if (prefix->isEmpty())
                m_prefixes.erase(prefix);
        }
        return true;
    }
    if (m_single.contains(first))
        return false;
    m_prefixes[first].insert(second.key, binding.command);
    return true;
}

bool Keymap::bindTable(const QList<KeyBinding> &table)
{
    bool ok = true;
    for (const KeyBinding &binding : table)
        ok = bind(binding) && ok;
    return ok;
}

QString Keymap::command(const KeyStroke &prefix, const KeyStroke &second) const
{
    if (second.modifiers != Qt::NoModifier && second.modifiers != Qt::ControlModifier
        && second.modifiers != prefix.modifiers)
        return QString();
    return m_prefixes.value(prefix).value(second.key);
}

QList<KeyBinding> Keymap::bindings() const
{
    QList<KeyBinding> result;
    for (auto it = m_single.begin(); it != m_single.end(); ++it)
        result.append({it.key().toString(), it.value()});
    for (auto prefix = m_prefixes.begin(); prefix != m_prefixes.end(); ++prefix) {
        for (auto it = prefix->begin(); it != prefix->end(); ++it) {
            const KeyStroke second{it.key(), Qt::NoModifier};
            result.append({prefix.key().toString() + QLatin1Char(' ') + second.toString(), it.value()});
        }
    }
    return result;
}

KeyDispatcher::Outcome KeyDispatcher::press(const KeyStroke &stroke, bool autoRepeat)
{
    if (isWaiting()) {
        // Ctrl を離して押し直したときや、1打目を長く押したときに、待ち状態を保つ
        if (stroke.isModifierOnly() || autoRepeat)
            return {Result::Ignored, QString()};
        const QString command = m_keymap.command(m_prefix, stroke);
        cancel();
        if (command.isEmpty())
            return {Result::Cancelled, QString()};
        return {Result::Command, command};
    }

    if (m_keymap.isPrefix(stroke)) {
        m_prefix = stroke;
        return {Result::Waiting, QString()};
    }
    const QString command = m_keymap.command(stroke);
    if (command.isEmpty())
        return {Result::NotBound, QString()};
    return {Result::Command, command};
}

bool KeyDispatcher::wants(const KeyStroke &stroke) const
{
    return isWaiting() || m_keymap.isPrefix(stroke) || !m_keymap.command(stroke).isEmpty();
}
