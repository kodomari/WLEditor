#ifndef TEXTNAVIGATION_H
#define TEXTNAVIGATION_H

class EditorView;

// 文字・単語単位の位置の計算（折り返しに影響されないもの）。
// 区切りの規則は QTextCursor と同じにしてある。
namespace TextNavigation {

int nextCharacter(const EditorView &view, int position);
int previousCharacter(const EditorView &view, int position);
int nextWord(const EditorView &view, int position);
int previousWord(const EditorView &view, int position);
int endOfWord(const EditorView &view, int position);

} // namespace TextNavigation

#endif // TEXTNAVIGATION_H
