#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QTextEdit>
#include <QMenuBar>
#include <QStatusBar>
#include <QLabel>
#include <QSpinBox>
#include <QFontComboBox>
#include <QAction>
#include <QFileDialog>
#include <QMessageBox>
#include <QTextStream>
#include <QApplication>
#include <QCloseEvent>
#include <QSettings>
#include <QTextCursor>
#include <QTextDocument>
#include <QDialog>
#include <QLineEdit>
#include <QPushButton>
#include <QCheckBox>
#include <QGridLayout>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QFontMetrics>
#include <QResizeEvent>
#include <QKeyEvent>
#include <QTimer>
#include <QPaintEvent>
#include <QToolBar>
#include <QGroupBox>
#include <QWidget>
#include <QProcess>

#include "TextEditView.h"
#include "core/CommandRegistry.h"
#include "core/EditorCore.h"
#include "core/Keymap.h"

class FindReplaceDialog;

// カスタムテキストエディタクラス（WordStarキーバインド対応）
class CustomTextEdit : public QTextEdit
{
    Q_OBJECT

public:
    CustomTextEdit(QWidget *parent = nullptr);
    void setWrapWidth(int characters);
    int getWrapWidth() const { return wrapCharacters; }

    // コマンドの一覧。キーマップから呼ばれる。ウィンドウ側のコマンドもここに加える
    CommandRegistry &commands() { return commandRegistry; }
    const Keymap &keymap() const { return keys.keymap(); }

protected:
    void resizeEvent(QResizeEvent *event) override;
    bool event(QEvent *event) override;
    void keyPressEvent(QKeyEvent *event) override;
    void inputMethodEvent(QInputMethodEvent *event) override;

private:
    void updateWrapWidth();
    void showWaitingState();
    
    int wrapCharacters;
    bool useCharacterWrap;
    
    // 編集機能の中核（カーソル移動、削除、ブロック選択、クリップボード履歴）
    TextEditView view;
    EditorCore core;
    
    // コマンドと、キー割り当て（2段階キーの待ち状態を含む）
    CommandRegistry commandRegistry;
    KeyDispatcher keys;
};

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    MainWindow(QWidget *parent = nullptr);
    ~MainWindow();
    void openFileFromArgs(const QString &fileName);

    // WordStar検索メソッド
    void wordstarFind();
    void wordstarReplace();  
    void wordstarFindNext();

private slots:
    void newFile();
    void openFile();
    void openInNewWindow();
    void saveFile();
    void saveAsFile();
    void copy();
    void cut();
    void paste();
    void undo();
    void redo();
    void selectAll();
    void findReplace();
    void setFont();
    void setWrapWidth();
    void updateStatusBar();
    void documentModified();
    void onWrapWidthChanged(int value);
    void toggleToolBar();
    void toggleStatusBarExtras();
    void showPreferences();

private:
    void registerCommands();
    void bindToCommand(QAction *action, const QString &command);
    void setupMenus();
    void setupStatusBar();
    void setupToolBar();
    void closeEvent(QCloseEvent *event) override;
    bool maybeSave();
    void setCurrentFile(const QString &fileName);
    void loadSettings();
    void saveSettings();
    
    // WordStar検索用プライベートメソッド
    void performWordStarSearch();
    
    CustomTextEdit *textEditor;
    QString currentFile;
    QLabel *statusLabel;
    QLabel *positionLabel;
    QLabel *encodingLabel;
    QSpinBox *wrapWidthSpinBox;
    QFontComboBox *fontComboBox;
    QSpinBox *fontSizeSpinBox;
    QSettings *settings;
    
    // アクション
    QAction *newAction;
    QAction *openAction;
    QAction *openInNewWindowAction;
    QAction *saveAction;
    QAction *saveAsAction;
    QAction *exitAction;
    QAction *copyAction;
    QAction *cutAction;
    QAction *pasteAction;
    QAction *undoAction;
    QAction *redoAction;
    QAction *selectAllAction;
    QAction *findReplaceAction;
    
    FindReplaceDialog *findDialog;
    QAction *toggleToolBarAction;
    QAction *toggleStatusExtrasAction;
    QAction *preferencesAction;
    
    // 設定用メンバー
    bool toolBarVisible;
    bool statusExtrasVisible;
    
    // UI要素の参照
    QToolBar *mainToolBar;
    QWidget *statusExtrasWidget;
    
    // WordStar検索用メンバー
    QString lastSearchText;
    bool lastCaseSensitive;
    bool lastWholeWord;
};

// 検索・置換ダイアログ
class FindReplaceDialog : public QDialog
{
    Q_OBJECT

public:
    FindReplaceDialog(QWidget *parent = nullptr);
    void setTextEdit(QTextEdit *editor);
    void setSearchText(const QString &text);
    void setReplaceText(const QString &text);

private slots:
    void findNext();
    void findPrevious();
    void replace();
    void replaceAll();

private:
    QLineEdit *findLineEdit;
    QLineEdit *replaceLineEdit;
    QPushButton *findNextButton;
    QPushButton *findPrevButton;
    QPushButton *replaceButton;
    QPushButton *replaceAllButton;
    QPushButton *closeButton;
    QCheckBox *caseSensitiveCheckBox;
    QCheckBox *wholeWordCheckBox;
    
    QTextEdit *textEditor;
    QTextCursor lastFoundCursor;
};

#endif // MAINWINDOW_H