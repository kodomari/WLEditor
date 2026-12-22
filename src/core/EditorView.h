#ifndef EDITORVIEW_H
#define EDITORVIEW_H

#include <QString>

// 中核部分（EditorCore）から見た編集画面。
// 本文とカーソルの実体、折り返しなどの表示位置、クリップボードは画面側が持ち、
// 中核部分はこのインターフェースだけを通して操作する。ここは Qt Core のみで書く。
//
// 位置は文書先頭からの UTF-16 単位の番号で、段落（改行で区切られた行）の区切りも1文字と数える。
class EditorView
{
public:
    struct Paragraph {
        int start = 0;  // 段落の先頭の位置
        QString text;   // 段落の本文（改行は含まない）
    };

    virtual ~EditorView() = default;

    // --- 本文 ---
    virtual int length() const = 0;
    virtual Paragraph paragraphAt(int position) const = 0;
    // 範囲の本文。段落の区切りは U+2029 で返す
    virtual QString textBetween(int start, int end) const = 0;
    // 範囲の削除。from と to の前後は問わないが、Undo で戻したときに、
    // from < to なら印やカーソルは戻った文字の後ろ、from > to なら前に付く
    virtual void removeText(int from, int to) = 0;
    // 1文字の削除。連続した削除が1回の Undo にまとまるよう、removeText と区別する
    virtual void removeNextCharacter(int position) = 0;
    virtual void removePreviousCharacter(int position) = 0;
    // カーソル位置に挿入する（選択範囲があれば置き換える）
    virtual void insertAtCursor(const QString &text) = 0;

    // --- カーソルと選択 ---
    virtual int cursorPosition() const = 0;
    virtual int cursorAnchor() const = 0; // 選択がなければ cursorPosition() と同じ
    virtual void setCursorPosition(int position) = 0; // 選択は解除される
    virtual void clearSelection() = 0; // 位置も、上下移動用の横位置も変えずに選択だけ解除する
    // 画面上の行単位で上下に動く（負の数で上へ）。横位置はできるだけ保つ
    virtual void moveCursorByRows(int rows) = 0;

    // --- 印（ブロック選択の開始位置）。本文が編集されたら一緒にずれる ---
    virtual void setMark(int position) = 0;
    virtual int mark() const = 0;

    // --- 表示位置（折り返しとスクロールを考慮したもの）---
    virtual int rowStart(int position) const = 0;
    virtual int rowEnd(int position) const = 0;
    // 画面上の1行の終わり。折り返しの途中なら次の画面行の先頭と同じ位置、
    // 段落の最後の画面行なら改行の直前（rowEnd と違い、折り返し位置の空白も含む）
    virtual int rowLimit(int position) const = 0;
    virtual int visibleRowCount() const = 0;
    virtual int positionAtScreenTop() const = 0;
    virtual int positionAtScreenBottom() const = 0;

    // --- クリップボード ---
    virtual void setClipboardText(const QString &text) = 0;
    virtual void copySelection() = 0;
    virtual void cutSelection() = 0;
    virtual void pasteClipboard() = 0;

    // --- 画面への通知 ---
    virtual void showMessage(const QString &message, int timeoutMs) = 0;
    virtual void blockModeChanged(bool active) = 0;
};

#endif // EDITORVIEW_H
