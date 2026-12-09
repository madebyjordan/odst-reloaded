#pragma once
#include "../runtime/port_abi.h"

#ifdef __cplusplus
extern "C" {
#endif

enum e_port_keycap_color {
    k_keycap_silver, k_keycap_green, k_keycap_red, k_keycap_blue, k_keycap_gold, k_keycap_color_count
};

// A private-use character encodes both the resolved binding and its action color. Every color draws the same tan
// keycap of the menus (port/tools/generate_keycap.py); the color stays in the character so callers keep their meaning.
enum { k_keycap_first = 0xe800, k_keycap_stride = 128 };
PORT_MS_ABI unsigned port_keycap_character(const char *label, enum e_port_keycap_color color);
// Native s_font_cache_character_metrics immediately followed by packed ARGB4444 pixels: the baked strike nearest
// `line_height`, which lays the key out and draws it when HD Assets is off.
PORT_MS_ABI const void *port_keycap_record(unsigned character, int line_height);
// The binding a keycap character names (0 for any other character). Its key is drawn with the label in capitals.
PORT_MS_ABI const char *port_keycap_label(unsigned character);

#ifdef __cplusplus
}
#endif
