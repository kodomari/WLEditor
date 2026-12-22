#ifndef DEFAULTKEYMAP_H
#define DEFAULTKEYMAP_H

#include "Keymap.h"

enum class KeymapPlatform { Desktop, Android };

KeymapPlatform currentKeymapPlatform();

// 共通の表の後ろに、プラットフォームごとの上書きを並べた表
QList<KeyBinding> defaultKeyTable(KeymapPlatform platform);

// 共通の表に、プラットフォームごとの上書きを重ねたキー割り当て
Keymap defaultKeymap(KeymapPlatform platform);

#endif // DEFAULTKEYMAP_H
