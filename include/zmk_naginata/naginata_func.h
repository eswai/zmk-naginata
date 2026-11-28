#pragma once

#include <stdint.h>
#include <zmk_naginata/naginata_config.h>

// 辞書アクション種別
typedef enum {
    ACT_KANA = 0,    // kana文字列をキーコード列として送出
    ACT_UC,          // kana文字列(4桁16進Unicode)をUnicode送出
    ACT_NG_ON,       // 薙刀式オン
    ACT_NG_OFF,      // 薙刀式オフ
    ACT_LEFT,        // ←
    ACT_RIGHT,       // →
    ACT_UP,          // ↑
    ACT_DOWN,        // ↓
    ACT_S_LEFT,      // +{←}
    ACT_S_RIGHT,     // +{→}
    ACT_S_UP,        // +{↑}
    ACT_S_DOWN,      // +{↓}
    ACT_S_LEFT7,     // +{← 7}
    ACT_S_RIGHT7,    // +{→ 7}
    ACT_S_UP7,       // +{↑ 7}
    ACT_S_DOWN7,     // +{↓ 7}
    ACT_HOME,        // Home
    ACT_END,         // End
    ACT_S_HOME,      // +{Home}
    ACT_S_END,       // +{End}
    ACT_SELECT_LINE, // {End}+{Home}
    ACT_DEL_TO_END,  // +{End}{BS}
    ACT_ENT_END,     // {Enter}{End}
    ACT_S_ESC3,      // +{Esc 3}
    ACT_CUT,         // ^x / ⌘x
    ACT_COPY,        // ^c / ⌘c
    ACT_PASTE,       // ^v / ⌘v
    ACT_UNDO,        // ^z / ⌘z
    ACT_REDO,        // ^y / ⇧⌘z
    ACT_SAVE,        // ^s / ⌘s
    ACT_KATAKANA,    // ^i / ^k
    ACT_HIRAGANA,    // ^u / ^j
    ACT_SAIHENKAN,   // 再変換
    ACT_EOF,         // ^{End} / ⌘↓
    ACT_ELLIPSIS,    // ……
    ACT_DASH,        // ――
    ACT_MCW,         // 　　　×　　　×　　　×{改行}
    ACT_MCE,         // {Home}{→}{End}{Del 2}{←}
    ACT_MCR,         // {Home}{改行}{Space 1}{←}
    ACT_MCD,         // {Home}{→}{End}{Del 4}{←}
    ACT_MCF,         // {Home}{改行}{Space 3}{←}
    ACT_MCG,         // {Space 3}
    ACT_MCC,         // 」{改行}
    ACT_MCV,         // 」{改行}「
    ACT_MCB,         // 」{改行}{Space}
} ng_action_t;

void naginata_set_timestamp(int64_t ts);
int64_t naginata_get_timestamp(void);
void naginata_on(void);
void naginata_off(void);
void ng_exec_action(uint8_t action, const char *kana);
