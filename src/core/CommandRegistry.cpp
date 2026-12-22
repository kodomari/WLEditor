#include "CommandRegistry.h"
#include "EditorCore.h"

void CommandRegistry::add(const QString &name, std::function<void()> command)
{
    m_commands.insert(name, [command = std::move(command)] {
        command();
        return true;
    });
}

void CommandRegistry::addConditional(const QString &name, std::function<bool()> command)
{
    m_commands.insert(name, std::move(command));
}

bool CommandRegistry::execute(const QString &name) const
{
    const std::function<bool()> command = m_commands.value(name);
    return command && command();
}

void registerEditorCommands(CommandRegistry &commands, EditorCore &core)
{
    const struct {
        const char *name;
        void (EditorCore::*function)();
    } table[] = {
        {"cursor.up", &EditorCore::moveUp},
        {"cursor.down", &EditorCore::moveDown},
        {"cursor.left", &EditorCore::moveLeft},
        {"cursor.right", &EditorCore::moveRight},
        {"cursor.wordLeft", &EditorCore::moveWordLeft},
        {"cursor.wordRight", &EditorCore::moveWordRight},
        {"cursor.pageUp", &EditorCore::pageUp},
        {"cursor.pageDown", &EditorCore::pageDown},
        {"cursor.rowStart", &EditorCore::moveToRowStart},
        {"cursor.rowEnd", &EditorCore::moveToRowEnd},
        {"cursor.screenTop", &EditorCore::moveToScreenTop},
        {"cursor.screenBottom", &EditorCore::moveToScreenBottom},
        {"cursor.fileStart", &EditorCore::moveToFileStart},
        {"cursor.fileEnd", &EditorCore::moveToFileEnd},
        {"delete.next", &EditorCore::deleteCharacter},
        {"delete.previous", &EditorCore::deletePreviousCharacter},
        {"delete.wordRight", &EditorCore::deleteWordRight},
        {"delete.row", &EditorCore::deleteRow},
        {"block.begin", &EditorCore::beginBlock},
        {"block.copy", &EditorCore::copyBlock},
        {"block.cut", &EditorCore::cutBlock},
        {"clipboard.paste", &EditorCore::paste},
        {"clipboard.pasteHistory", &EditorCore::pasteFromHistory},
    };
    for (const auto &entry : table) {
        commands.add(QLatin1String(entry.name),
                     [&core, function = entry.function] { (core.*function)(); });
    }
    commands.addConditional(QStringLiteral("selection.cancel"), [&core] { return core.cancelSelection(); });
}
