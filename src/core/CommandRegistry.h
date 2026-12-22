#ifndef COMMANDREGISTRY_H
#define COMMANDREGISTRY_H

#include <QHash>
#include <QString>

#include <functional>

class EditorCore;

// 名前で呼び出せるコマンドの一覧。キーマップとメニューは、ここを通して機能を呼ぶ
class CommandRegistry
{
public:
    void add(const QString &name, std::function<void()> command);
    // 状況によっては何もしないコマンド。何もしなかったら false を返す
    void addConditional(const QString &name, std::function<bool()> command);

    bool contains(const QString &name) const { return m_commands.contains(name); }
    // コマンドがないか、何もしなかったら false
    bool execute(const QString &name) const;

private:
    QHash<QString, std::function<bool()>> m_commands;
};

// カーソル移動、削除、ブロック選択などのコマンドを登録する。core は commands より長く存在すること
void registerEditorCommands(CommandRegistry &commands, EditorCore &core);

#endif // COMMANDREGISTRY_H
