// Back + Start as the Guide button (port/sdk/xam/guide_shortcut.h):
//   clang -Iport/sdk/include port/tools/tests/guide_shortcut.c -o guide_shortcut && ./guide_shortcut
#include "../../sdk/xam/guide_shortcut.h"
#include <stdio.h>

static int g_shortcut;
PORT_MS_ABI int port_config_guide_shortcut(void) { return g_shortcut; }

static int g_failed;
#define CHECK(condition) \
    do { if (!(condition)) { printf("line %d: %s\n", __LINE__, #condition); g_failed = 1; } } while (0)

int main(void)
{
    const unsigned short chord = PORT_XINPUT_BACK | PORT_XINPUT_START;
    int held = 0;
    // Off: the buttons reach the game as they are.
    CHECK(guide_shortcut_buttons(chord, &held) == chord && !held);
    g_shortcut = 1;
    // One button alone is itself.
    CHECK(guide_shortcut_buttons(PORT_XINPUT_BACK, &held) == PORT_XINPUT_BACK);
    CHECK(guide_shortcut_buttons(PORT_XINPUT_START, &held) == PORT_XINPUT_START);
    // Both: one Guide press, and neither button until both are let go.
    CHECK(guide_shortcut_buttons(chord | PORT_XINPUT_A, &held) == (PORT_XINPUT_GUIDE | PORT_XINPUT_A));
    CHECK(guide_shortcut_buttons(chord, &held) == 0);
    CHECK(guide_shortcut_buttons(PORT_XINPUT_START, &held) == 0);
    CHECK(guide_shortcut_buttons(0, &held) == 0 && !held);
    CHECK(guide_shortcut_buttons(chord, &held) == PORT_XINPUT_GUIDE);
    printf(g_failed ? "FAILED\n" : "guide shortcut: ok\n");
    return g_failed;
}
