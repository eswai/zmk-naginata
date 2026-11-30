#include <zephyr/device.h>
#include <zephyr/kernel.h>
#include <drivers/behavior.h>
#include <zephyr/logging/log.h>

#include <dt-bindings/zmk/keys.h>
#include <zmk/event_manager.h>
#include <zmk/events/keycode_state_changed.h>
#include <zmk/behavior.h>
#include <zmk/behavior_queue.h>
#include <zmk_naginata/naginata_func.h>

static int64_t timestamp;

void naginata_set_timestamp(int64_t ts) { timestamp = ts; }
int64_t naginata_get_timestamp(void) { return timestamp; }

user_config_t naginata_config;

static void tap_key(uint32_t kc) {
    raise_zmk_keycode_state_changed_from_encoded(kc, true, timestamp);
    raise_zmk_keycode_state_changed_from_encoded(kc, false, timestamp);
}

// Win/LinuxとMacで異なるショートカットを1行で出し分ける
static void tap_os_key(uint32_t win_kc, uint32_t mac_kc) {
    tap_key(naginata_config.os == NG_MACOS ? mac_kc : win_kc);
}

// 同じキーを指定回数タップする
static void tap_repeat(uint32_t kc, uint8_t count) {
    for (uint8_t i = 0; i < count; i++) {
        tap_key(kc);
    }
}

// Shiftを押した状態で指定キーを繰り返しタップする(範囲選択など)
static void tap_shifted(uint32_t kc, uint8_t count) {
    raise_zmk_keycode_state_changed_from_encoded(LSHIFT, true, timestamp);
    tap_repeat(kc, count);
    raise_zmk_keycode_state_changed_from_encoded(LSHIFT, false, timestamp);
}

// 薙刀式をオン
void naginata_on(void) {
    tap_os_key(INT4, LANG1);
}

// 薙刀式をオフ
void naginata_off(void) {
    tap_os_key(INT5, LANG2);
}

static uint32_t char_to_keycode(char c) {
    static const uint32_t alpha[26] = {
        A, B, C, D, E, F, G, H, I, J, K, L, M,
        N, O, P, Q, R, S, T, U, V, W, X, Y, Z,
    };
    static const uint32_t digits[10] = {
        N0, N1, N2, N3, N4, N5, N6, N7, N8, N9,
    };

    if (c >= 'a' && c <= 'z') {
        return alpha[c - 'a'];
    }
    if (c >= 'A' && c <= 'Z') {
        return alpha[c - 'A'];
    }
    if (c >= '0' && c <= '9') {
        return digits[c - '0'];
    }

    switch (c) {
    case ' ':
        return SPACE;
    case '-':
        return MINUS;
    case ',':
        return COMMA;
    case '.':
        return DOT;
    case '/':
        return SLASH;
    case '\b':
        return BSPC;
    case '\n':
        return ENTER;
    case '\x7f':
        return DELETE;
    default:
        return 0;
    }
}

static void ng_send_kana(const char *kana) {
    for (const char *p = kana; *p != '\0'; p++) {
        uint32_t kc = char_to_keycode(*p);
        if (kc != 0) {
            tap_key(kc);
        }
    }
}

static void press_compose_key(void) {
    switch (naginata_config.os) {
    case NG_MACOS:
        raise_zmk_keycode_state_changed_from_encoded(LEFT_ALT, true, timestamp);
        k_sleep(K_MSEC(50));
        return;
    case NG_WINDOWS:
        tap_key(RIGHT_ALT);
        tap_key(U);
        k_sleep(K_MSEC(50));
        return;
    case NG_LINUX:
        tap_key(LC(LS(U)));
        k_sleep(K_MSEC(50));
        return;
    case NG_IOS:
        break;
    }
}

static void release_compose_key(void) {
    switch (naginata_config.os) {
    case NG_MACOS:
        raise_zmk_keycode_state_changed_from_encoded(LEFT_ALT, false, timestamp);
        k_sleep(K_MSEC(50));
        return;
    case NG_WINDOWS:
        tap_key(ENTER);
        k_sleep(K_MSEC(50));
        return;
    case NG_LINUX:
        tap_key(LC(LS(U)));
        k_sleep(K_MSEC(50));
        return;
    case NG_IOS:
        break;
    }
}

static void input_unicode_hex_internal(uint32_t n1, uint32_t n2, uint32_t n3, uint32_t n4,
                                       bool newline) {
    if (naginata_config.os == NG_IOS) {
        return;
    }

    press_compose_key();
    tap_key(n1);
    k_sleep(K_MSEC(10));
    tap_key(n2);
    k_sleep(K_MSEC(10));
    tap_key(n3);
    k_sleep(K_MSEC(10));
    tap_key(n4);
    k_sleep(K_MSEC(10));
    release_compose_key();

    if (newline && naginata_config.os != NG_MACOS) {
        tap_key(ENTER);
    }
}

static void ng_send_unicode_hex(const char *hex4, bool newline) {
    uint32_t n1 = char_to_keycode(hex4[0]);
    uint32_t n2 = char_to_keycode(hex4[1]);
    uint32_t n3 = char_to_keycode(hex4[2]);
    uint32_t n4 = char_to_keycode(hex4[3]);
    input_unicode_hex_internal(n1, n2, n3, n4, newline);
}

static void ng_home(void) {
    tap_os_key(HOME, LC(A));
}

static void ng_end(void) {
    tap_os_key(END, LC(E));
}

static void ng_paste(void) {
    if (naginata_config.os == NG_MACOS) {
        raise_zmk_keycode_state_changed_from_encoded(LGUI, true, timestamp);
        k_sleep(K_MSEC(100));
        tap_key(V);
        k_sleep(K_MSEC(100));
        raise_zmk_keycode_state_changed_from_encoded(LGUI, false, timestamp);
        k_sleep(K_MSEC(100));
    } else {
        tap_key(LC(V));
    }
}

static void ng_saihenkan(void) {
    if (naginata_config.os == NG_MACOS) {
        tap_key(LANG1);
        tap_key(LANG1);
    } else {
        tap_key(INT4);
    }
}

// 辞書アクションの実行
void ng_exec_action(uint8_t action, const char *kana) {
    switch (action) {
    case ACT_KANA:
        ng_send_kana(kana);
        break;
    case ACT_UC:
        ng_send_unicode_hex(kana, true);
        break;
    case ACT_NG_ON:
        naginata_on();
        break;
    case ACT_NG_OFF:
        naginata_off();
        break;
    case ACT_LEFT:
        tap_key(LEFT);
        break;
    case ACT_RIGHT:
        tap_key(RIGHT);
        break;
    case ACT_UP:
        tap_key(UP);
        break;
    case ACT_DOWN:
        tap_key(DOWN);
        break;
    case ACT_S_LEFT:
        tap_shifted(LEFT, 1);
        break;
    case ACT_S_RIGHT:
        tap_shifted(RIGHT, 1);
        break;
    case ACT_S_UP:
        tap_shifted(UP, 1);
        break;
    case ACT_S_DOWN:
        tap_shifted(DOWN, 1);
        break;
    case ACT_S_LEFT7:
        tap_shifted(LEFT, 7);
        break;
    case ACT_S_RIGHT7:
        tap_shifted(RIGHT, 7);
        break;
    case ACT_S_UP7:
        tap_shifted(UP, 7);
        break;
    case ACT_S_DOWN7:
        tap_shifted(DOWN, 7);
        break;
    case ACT_HOME:
        ng_home();
        break;
    case ACT_END:
        ng_end();
        break;
    case ACT_S_HOME:
        raise_zmk_keycode_state_changed_from_encoded(LSHIFT, true, timestamp);
        ng_home();
        raise_zmk_keycode_state_changed_from_encoded(LSHIFT, false, timestamp);
        break;
    case ACT_S_END:
        raise_zmk_keycode_state_changed_from_encoded(LSHIFT, true, timestamp);
        ng_end();
        raise_zmk_keycode_state_changed_from_encoded(LSHIFT, false, timestamp);
        break;
    case ACT_SELECT_LINE:
        ng_end();
        raise_zmk_keycode_state_changed_from_encoded(LSHIFT, true, timestamp);
        ng_home();
        raise_zmk_keycode_state_changed_from_encoded(LSHIFT, false, timestamp);
        break;
    case ACT_DEL_TO_END:
        raise_zmk_keycode_state_changed_from_encoded(LSHIFT, true, timestamp);
        ng_end();
        raise_zmk_keycode_state_changed_from_encoded(LSHIFT, false, timestamp);
        tap_key(BSPC);
        break;
    case ACT_ENT_END:
        tap_key(ENTER);
        ng_end();
        break;
    case ACT_S_ESC3:
        tap_shifted(ESC, 3);
        break;
    case ACT_CUT:
        tap_os_key(LC(X), LG(X));
        break;
    case ACT_COPY:
        tap_os_key(LC(C), LG(C));
        break;
    case ACT_PASTE:
        ng_paste();
        break;
    case ACT_UNDO:
        tap_os_key(LC(Z), LG(Z));
        break;
    case ACT_REDO:
        tap_os_key(LC(Y), LS(LG(Z)));
        break;
    case ACT_SAVE:
        tap_os_key(LC(S), LG(S));
        break;
    case ACT_KATAKANA:
        tap_os_key(LC(I), LC(K));
        break;
    case ACT_HIRAGANA:
        tap_os_key(LC(U), LC(J));
        break;
    case ACT_SAIHENKAN:
        ng_saihenkan();
        break;
    case ACT_EOF:
        tap_os_key(LC(END), LG(DOWN));
        break;
    case ACT_ELLIPSIS:
        ng_send_unicode_hex("2026", false);
        ng_send_unicode_hex("2026", true);
        break;
    case ACT_DASH:
        ng_send_unicode_hex("2015", false);
        ng_send_unicode_hex("2015", true);
        break;
    case ACT_MCW:
        // 空白文字はスペースキーで入力。UNICODEで送るとキー入力過多で途中で止まる。
        tap_repeat(SPACE, 3);
        ng_send_unicode_hex("00D7", false);
        tap_repeat(SPACE, 3);
        ng_send_unicode_hex("00D7", false);
        tap_repeat(SPACE, 3);
        ng_send_unicode_hex("00D7", false);
        if (naginata_config.os != NG_MACOS) {
            tap_key(ENTER);
        }
        break;
    case ACT_MCE:
        ng_home();
        tap_key(RIGHT);
        ng_end();
        tap_repeat(DELETE, 2);
        tap_key(LEFT);
        break;
    case ACT_MCR:
        ng_home();
        tap_key(ENTER);
        tap_key(SPACE);
        tap_key(LEFT);
        break;
    case ACT_MCD:
        ng_home();
        tap_key(RIGHT);
        ng_end();
        tap_repeat(DELETE, 4);
        tap_key(LEFT);
        break;
    case ACT_MCF:
        ng_home();
        tap_key(ENTER);
        tap_repeat(SPACE, 3);
        tap_key(LEFT);
        break;
    case ACT_MCG:
        tap_repeat(SPACE, 3);
        break;
    case ACT_MCC:
        ng_send_unicode_hex("300D", true);
        tap_key(ENTER);
        break;
    case ACT_MCV:
        ng_send_unicode_hex("300D", true);
        tap_key(ENTER);
        ng_send_unicode_hex("300C", true);
        break;
    case ACT_MCB:
        ng_send_unicode_hex("300D", true);
        tap_key(ENTER);
        tap_key(SPACE);
        break;
    }
}
