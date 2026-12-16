// ODST Reloaded - Windows GUI Launcher & First-Run Setup (Halo3ODST.exe)
//
// Zero-dependency Win32 GUI (/subsystem:windows, x86_64):
//   - Zero black console window when double-clicked or launched from Start Menu / Desktop
//   - Its own window (launcher_windows_ui.h, the Halo 3 Reloaded launcher's window in ODST's colours): add
//     the ODST Disc 1 image or folder by button or by drag-and-drop, a live progress bar reading
//     `PROGRESS <pct> <msg>` from xiso.exe and shaderpack.exe, then Play, with the gamertag and
//     "Check for update" along the top; updates are downloaded and installed from inside it
//   - Stores ODST game data in %LOCALAPPDATA%\halo3-odst and config in %APPDATA%\halo3-odst\halo3_odst.ini
//   - Hold Shift while launching (or pass --setup) to open Setup / Maintenance anytime
//   - Full CLI compatibility (--iso, --disc, --res, --scale, --fps, --raw-mouse, --lan, --live, etc.)

#define UNICODE
#define _UNICODE
#define WIN32_LEAN_AND_MEAN
#define COBJMACROS

#include <windows.h>
#include <commdlg.h>
#include <shellapi.h>
#include <shlobj.h>
#include <stdarg.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <wchar.h>

#include "../sdk/kernel/storage.h"

#define IDI_ODST 101

__declspec(dllexport) DWORD NvOptimusEnablement = 0x00000001u;
__declspec(dllexport) int AmdPowerXpressRequestHighPerformance = 1;

#define IDC_BTN_ISO     1001
#define IDC_BTN_FOLDER  1002
#define IDC_BTN_PLAY    1003
#define IDC_BTN_REBUILD 1004
#define IDC_BTN_DATA      1005
#define IDC_BTN_CANCEL    1006
#define IDC_EDIT_PROFILE  1008
#define IDC_LNK_PROFILE   1009
#define IDC_CHK_SKIP      1010
#define IDC_LNK_UPDATE    1011
#define IDC_BTN_RELOADED  1024
#define IDC_STATUS_GAME   1012
#define IDC_BTN_UPDATE    1013
#define IDC_LNK_NOTES     1014
#define IDC_CHK_ORIGINAL  1015
#define IDC_SEL_VERSION   1016
#define IDC_BTN_REPAIR    1022
#define IDM_PROF_BASE     2000
#define IDM_PROF_NEW      2100
#define IDM_CHAN_RELEASE  2200  // the Version box's list: "Release", then "Beta"
#define IDM_CHAN_BETA     2201

#define WM_APP_PROGRESS (WM_APP + 1)
#define WM_APP_DONE     (WM_APP + 2)
#define WM_APP_UPDATED  (WM_APP + 3)
#define WM_APP_LAYOUT   (WM_APP + 4)
#define WM_APP_CHECKED  (WM_APP + 5)

// How far an update has got. Only a download can be cancelled.
enum { UPDATE_IDLE, UPDATE_STARTING, UPDATE_DOWNLOADING, UPDATE_INSTALLING };

#include "../shaders/shader_pack.h"
#include "../shaders/managed_shader_abi.h"

#define PATH_CAP 2048
#define CMD_CAP 12288
#define GAMERTAG_MAX 15
#define PROFILE_LIST_MAX 64

// The versions a copy can follow: the releases, or the public beta (the repository's pre-releases). A copy
// whose choice was never made follows the beta when it runs a beta build, and the releases otherwise.
enum { CHANNEL_UNSET, CHANNEL_RELEASE, CHANNEL_BETA };

typedef struct {
    wchar_t here_dir[PATH_CAP];
    wchar_t bin_dir[PATH_CAP];
    wchar_t data_dir[PATH_CAP];
    wchar_t profiles_dir[PATH_CAP];
    wchar_t iso_path[PATH_CAP];
    wchar_t disc_path[PATH_CAP];
    wchar_t saved_disc_path[PATH_CAP];
    wchar_t shader_pack[PATH_CAP];
    wchar_t local_version[128];
    wchar_t shader_abi[64];
    char    profile_name[GAMERTAG_MAX + 1];
    char    profiles[PROFILE_LIST_MAX][GAMERTAG_MAX + 1];
    int     profile_count;
    int     profile_from_cli;
    int     skip_launcher;
    int     original_shaders;
    int     original_shaders_from_cli;
    int     custom_shader_pack;
    int     portable_mode;
    int     data_scoped;
    int     reextract;
    int     rebuild_shaders;
    int requested_abi;
    int     force_setup;
    int     headless;
    int     do_update; // 0 = auto, 1 = force, -1 = no
    int     just_updated; // this launcher was started by the update that installed it
    int     offer_update; // look for a newer version once the window is open, and offer it there
    int     channel;      // the version this copy follows, as chosen: one of CHANNEL_*
    int     jobs;
} LauncherConfig;

typedef struct {
    HWND     hwnd;
    HWND     edit_profile;
    HFONT    font_title;
    HFONT    font_version;
    HFONT    font_label;   // TV Nord: the small links and boxes
    HFONT    font_heading;
    HFONT    font_card;
    HFONT    font_text;
    HFONT    font_small;
    HFONT    font_name;    // Conduit: the gamertag
    HFONT    font_play;
    HFONT    font_avatar;
    HICON    icon_big;
    HICON    icon_small;
    HBRUSH   brush_input;
    HCURSOR  cursor_arrow;
    HCURSOR  cursor_hand;

    // The window is drawn into back_dc on top of a copy of bg_dc, which holds everything that never changes.
    HDC      bg_dc;
    HDC      back_dc;
    HBITMAP  bg_bmp;
    HBITMAP  back_bmp;
    uint32_t *back_bits;
    int      width;
    int      height;
    double   scale;       // window pixels per layout unit: the display scale, less if the screen is small

    // Ids of the targets under the pointer, held down, and chosen with the keyboard. 0 is none.
    int      hover;
    int      pressed;
    int      focus;
    int      focus_keys;  // the focus was moved with the keyboard, so it is drawn
    int      can_finish;  // an ODST disc is here but the game is not prepared from it yet
    int      editing_name; // the gamertag is being typed
    int      can_update;  // this copy of the game can look for a newer version of itself
    int      update_check; // it is looking now: 1 by itself, 2 because the person asked
    wchar_t  update_version[64]; // the newer version that was found, "" for none
    wchar_t *update_notes; // what is new in it, or NULL
    int      notes_open;  // those notes are on screen
    int      notes_scroll; // how far down they are scrolled, in pixels
    volatile int updating; // it is being installed now: one of UPDATE_*
    int upgrade_reloaded;  // explicit handoff, never an automatic game update
    HANDLE   update_cancel; // set to ask the updater to stop
    int      switching;   // another version was chosen: what the look for it finds is installed at once
    int      look_again;  // a version was chosen while a look was under way: look again when it is over

    int      progress_pending;
    int      busy;
    int      publishing;
    int      original_compile_job;
    int      ready_to_play;
    int      prewarming;      // the shaders are being warmed up before the game starts
    int      prewarm_window;  // the window was opened just to show that
    HANDLE   prewarm_progress;
    int      prewarm_finished, prewarm_visible;
    int      launch_after_ui;
    int      has_error;
    int      progress_pct;
    wchar_t  stage_text[256];
    wchar_t  detail_text[512];
    wchar_t  profile_err[128];

    CRITICAL_SECTION lock;
    HANDLE   worker_thread;
    HANDLE   active_child;
    volatile LONG cancel_requested;
} UiState;

static LauncherConfig g_cfg;
static UiState        g_ui;
static int            prepare_only, direct_play, repair_mode, reloaded_play;

static void launcher_error(const wchar_t *msg, const wchar_t *title) {
    if (prepare_only || (direct_play && !reloaded_play) || g_cfg.headless) {
        fwprintf(stderr, L"%ls: %ls\n", title, msg);
        fflush(stderr);
    } else {
        MessageBoxW(NULL, msg, title, MB_ICONERROR);
    }
}

static void trim_ws(wchar_t *s) {
    size_t n = wcslen(s);
    while (n > 0 && (s[n - 1] == L'\r' || s[n - 1] == L'\n' || s[n - 1] == L' ' || s[n - 1] == L'\t')) {
        s[--n] = 0;
    }
}

static int file_exists(const wchar_t *path) {
    DWORD a = GetFileAttributesW(path);
    return (a != INVALID_FILE_ATTRIBUTES) && !(a & FILE_ATTRIBUTE_DIRECTORY);
}

static int dir_exists(const wchar_t *path) {
    DWORD a = GetFileAttributesW(path);
    return (a != INVALID_FILE_ATTRIBUTES) && (a & FILE_ATTRIBUTE_DIRECTORY);
}

static int join_path(wchar_t *out, size_t cap, const wchar_t *a, const wchar_t *b) {
    size_t la = wcslen(a), lb = wcslen(b);
    size_t sep = la > 0 && a[la - 1] != L'\\' && a[la - 1] != L'/';
    if (la + sep + lb >= cap) {
        out[0] = 0;
        return 0;
    }
    wmemcpy(out, a, la);
    if (sep) out[la++] = L'\\';
    wmemcpy(out + la, b, lb + 1);
    return 1;
}

// Keep the output terminated with CRTs that return -1 on truncation.
static int format_wide(wchar_t *out, size_t cap, const wchar_t *fmt, ...) {
    if (!out || !cap) return 0;
    out[0] = 0;
    va_list ap;
    va_start(ap, fmt);
    int n = _vsnwprintf(out, cap, fmt, ap);
    va_end(ap);
    out[cap - 1] = 0;
    return n >= 0 && (size_t)n < cap;
}

static int absolute_path(wchar_t out[PATH_CAP], const wchar_t *path) {
    wchar_t full[PATH_CAP];
    DWORD n = GetFullPathNameW(path, PATH_CAP, full, NULL);
    if (!n || n >= PATH_CAP) return 0;
    wcscpy(out, full);
    return 1;
}

// The game uses narrow Win32 storage APIs. Check the handoff before staging files.
static int game_path_supported(const wchar_t *path, size_t suffix_length) {
    char narrow[PORT_STORAGE_PATH];
    wchar_t wide[PORT_STORAGE_PATH];
    int n = WideCharToMultiByte(CP_ACP, 0, path, -1, narrow, sizeof(narrow), NULL, NULL);
    return n > 0 && (size_t)n + suffix_length <= sizeof(narrow) &&
           MultiByteToWideChar(CP_ACP, 0, narrow, n, wide, PORT_STORAGE_PATH) &&
           wcscmp(path, wide) == 0;
}

static void ensure_dir_recursive(const wchar_t *path) {
    wchar_t tmp[PATH_CAP];
    wcsncpy(tmp, path, PATH_CAP - 1);
    tmp[PATH_CAP - 1] = 0;
    for (wchar_t *p = tmp; *p; ++p) {
        if (*p == L'/') *p = L'\\';
    }
    size_t len = wcslen(tmp);
    while (len > 3 && tmp[len - 1] == L'\\') tmp[--len] = 0;
    for (wchar_t *p = tmp + 1; *p; ++p) {
        if (*p == L'\\') {
            if (p > tmp && *(p - 1) == L':') continue;
            *p = 0;
            CreateDirectoryW(tmp, NULL);
            *p = L'\\';
        }
    }
    CreateDirectoryW(tmp, NULL);
}

static void read_small_text_file(const wchar_t *path, wchar_t *out, size_t cap) {
    out[0] = 0;
    HANDLE h = CreateFileW(path, GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE, NULL, OPEN_EXISTING, 0, NULL);
    if (h == INVALID_HANDLE_VALUE) return;
    char buf[256];
    DWORD n = 0;
    if (ReadFile(h, buf, sizeof(buf) - 1, &n, NULL) && n > 0) {
        buf[n] = 0;
        if (n < sizeof(buf) - 1 && MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, buf, -1, out, (int)cap))
            trim_ws(out);
        else
            out[0] = 0;
    }
    CloseHandle(h);
}

static int write_small_text_file(const wchar_t *path, const wchar_t *text) {
    char utf8[256];
    int n = WideCharToMultiByte(CP_UTF8, 0, text, -1, utf8, sizeof(utf8), NULL, NULL);
    if (!n) return 0;
    utf8[n - 1] = '\n';
    FILE *f = _wfopen(path, L"wb");
    if (!f) return 0;
    int ok = fwrite(utf8, 1, (size_t)n, f) == (size_t)n;
    return fclose(f) == 0 && ok;
}

static int is_valid_disc_dir(const wchar_t *dir) {
    if (!dir || !dir[0] || !dir_exists(dir)) return 0;
    wchar_t xex[PATH_CAP], mm[PATH_CAP], h100[PATH_CAP], intro[PATH_CAP], mid[PATH_CAP], arm[PATH_CAP];
    if (!join_path(xex, PATH_CAP, dir, L"default.xex") ||
        !join_path(mm, PATH_CAP, dir, L"maps\\mainmenu.map") ||
        !join_path(h100, PATH_CAP, dir, L"maps\\h100.map") ||
        !join_path(intro, PATH_CAP, dir, L"maps\\005_intro.map") ||
        !join_path(mid, PATH_CAP, dir, L"maps\\midship.map") ||
        !join_path(arm, PATH_CAP, dir, L"maps\\armory.map"))
        return 0;
    return file_exists(xex) && file_exists(mm) && file_exists(h100) &&
           !file_exists(intro) && !file_exists(mid) && !file_exists(arm);
}

static int xdvdfs_find_entry(FILE *fp, uint64_t part_base, uint32_t dir_sector, uint32_t dir_size,
                             const char *target, uint32_t *out_sec, uint32_t *out_sz, uint8_t *out_attr) {
    if (dir_size == 0 || dir_size > (16u << 20)) return 0;
    uint8_t *buf = (uint8_t *)malloc(dir_size);
    if (!buf) return 0;
    if (_fseeki64(fp, (int64_t)(part_base + (uint64_t)dir_sector * 2048ull), SEEK_SET) != 0 ||
        fread(buf, 1, dir_size, fp) != dir_size) {
        free(buf);
        return 0;
    }
    // This is the binary search tree within one directory. The caller only reads the root and maps/.
    uint16_t stack[4097] = {0};
    uint8_t visited[8192] = {0};
    size_t sp = 1;
    int found = 0;
    for (unsigned steps = 0; sp > 0 && steps < 4096; ++steps) {
        uint16_t node = stack[--sp];
        uint32_t off = (uint32_t)node * 4u;
        if (off + 14u > dir_size || (visited[node / 8] & (1u << (node % 8)))) continue;
        visited[node / 8] |= (uint8_t)(1u << (node % 8));
        uint16_t left  = (uint16_t)(buf[off] | ((uint16_t)buf[off + 1] << 8));
        uint16_t right = (uint16_t)(buf[off + 2] | ((uint16_t)buf[off + 3] << 8));
        uint32_t esec  = (uint32_t)buf[off + 4] | ((uint32_t)buf[off + 5] << 8) |
                         ((uint32_t)buf[off + 6] << 16) | ((uint32_t)buf[off + 7] << 24);
        uint32_t esz   = (uint32_t)buf[off + 8] | ((uint32_t)buf[off + 9] << 8) |
                         ((uint32_t)buf[off + 10] << 16) | ((uint32_t)buf[off + 11] << 24);
        uint8_t attr = buf[off + 12];
        uint8_t nlen = buf[off + 13];
        if (off + 14u + nlen > dir_size) continue;
        char ename[256];
        memcpy(ename, buf + off + 14, nlen);
        ename[nlen] = 0;
        if (_stricmp(ename, target) == 0) {
            if (out_sec) *out_sec = esec;
            if (out_sz) *out_sz = esz;
            if (out_attr) *out_attr = attr;
            found = 1;
            break;
        }
        if (left != 0 && left != 0xFFFF) stack[sp++] = left;
        if (right != 0 && right != 0xFFFF) stack[sp++] = right;
    }
    free(buf);
    return found;
}

// Fast (<1ms) check verifying an Xbox 360 XDVDFS ISO is Halo 3: ODST Campaign Disc 1.
static int validate_odst_iso(const wchar_t *iso_path, wchar_t *reason, size_t reason_cap) {
    if (reason && reason_cap) reason[0] = 0;
    if (!iso_path || !iso_path[0] || !file_exists(iso_path)) {
        if (reason && reason_cap) format_wide(reason, reason_cap, L"Choose an ISO file the launcher can read.");
        return 0;
    }
    FILE *fp = _wfopen(iso_path, L"rb");
    if (!fp) {
        if (reason && reason_cap) format_wide(reason, reason_cap, L"Choose an ISO file the launcher can read.");
        return 0;
    }
    static const uint64_t bases[] = { 0x00000000ull, 0x0FD90000ull, 0x02080000ull, 0x18300000ull };
    uint64_t part_base = 0;
    uint32_t root_sec = 0, root_sz = 0;
    int valid_xiso = 0;
    uint8_t hdr[32];
    for (size_t i = 0; i < sizeof(bases) / sizeof(bases[0]); ++i) {
        if (_fseeki64(fp, (int64_t)(bases[i] + 32ull * 2048ull), SEEK_SET) != 0) continue;
        if (fread(hdr, 1, sizeof(hdr), fp) != sizeof(hdr)) continue;
        if (memcmp(hdr, "MICROSOFT*XBOX*MEDIA", 20) == 0) {
            part_base = bases[i];
            root_sec = (uint32_t)hdr[20] | ((uint32_t)hdr[21] << 8) | ((uint32_t)hdr[22] << 16) | ((uint32_t)hdr[23] << 24);
            root_sz  = (uint32_t)hdr[24] | ((uint32_t)hdr[25] << 8) | ((uint32_t)hdr[26] << 16) | ((uint32_t)hdr[27] << 24);
            valid_xiso = 1;
            break;
        }
    }
    if (!valid_xiso) {
        fclose(fp);
        if (reason && reason_cap)
            format_wide(reason, reason_cap, L"Not a valid Xbox 360 XDVDFS disc image. Select Halo 3: ODST Campaign Disc 1.");
        return 0;
    }

    uint32_t maps_sec = 0, maps_sz = 0;
    uint8_t maps_attr = 0, xex_attr = 0;
    int has_xex = xdvdfs_find_entry(fp, part_base, root_sec, root_sz, "default.xex", NULL, NULL, &xex_attr) &&
                  !(xex_attr & 0x10u);
    int has_maps = xdvdfs_find_entry(fp, part_base, root_sec, root_sz, "maps", &maps_sec, &maps_sz, &maps_attr) &&
                   (maps_attr & 0x10u);
    if (!has_maps) {
        fclose(fp);
        if (reason && reason_cap)
            format_wide(reason, reason_cap, L"Not a valid Halo 3: ODST Campaign Disc 1 ISO (missing maps/h100.map).");
        return 0;
    }

    int has_intro    = xdvdfs_find_entry(fp, part_base, maps_sec, maps_sz, "005_intro.map", NULL, NULL, NULL);
    int has_midship  = xdvdfs_find_entry(fp, part_base, maps_sec, maps_sz, "midship.map",   NULL, NULL, NULL);
    int has_armory   = xdvdfs_find_entry(fp, part_base, maps_sec, maps_sz, "armory.map",    NULL, NULL, NULL);
    int has_h100     = xdvdfs_find_entry(fp, part_base, maps_sec, maps_sz, "h100.map",      NULL, NULL, NULL);
    int has_mainmenu = xdvdfs_find_entry(fp, part_base, maps_sec, maps_sz, "mainmenu.map",  NULL, NULL, NULL);
    fclose(fp);

    if (has_intro) {
        if (reason && reason_cap)
            format_wide(reason, reason_cap, L"That disc is Halo 3, not Halo 3: ODST. Select Halo 3: ODST Campaign Disc 1.");
        return 0;
    }
    if (has_midship || has_armory) {
        if (reason && reason_cap)
            format_wide(reason, reason_cap, L"That is ODST Disc 2 (Halo 3 Multiplayer). Select Halo 3: ODST Campaign Disc 1.");
        return 0;
    }
    if (!has_h100) {
        if (reason && reason_cap)
            format_wide(reason, reason_cap, L"Not a valid Halo 3: ODST Campaign Disc 1 ISO (missing maps/h100.map).");
        return 0;
    }
    if (!has_xex || !has_mainmenu) {
        if (reason && reason_cap)
            format_wide(reason, reason_cap, L"Not a valid Halo 3: ODST Campaign Disc 1 ISO (missing default.xex or maps/mainmenu.map).");
        return 0;
    }
    return 1;
}

static int gamertag_ieq(const char *a, const char *b) {
    while (*a && *b) {
        char ca = (*a >= 'A' && *a <= 'Z') ? (char)(*a + 32) : *a;
        char cb = (*b >= 'A' && *b <= 'Z') ? (char)(*b + 32) : *b;
        if (ca != cb) return 0;
        a++; b++;
    }
    return *a == *b;
}

static int gamertag_valid(const char *tag) {
    if (!tag || !((tag[0] >= 'a' && tag[0] <= 'z') || (tag[0] >= 'A' && tag[0] <= 'Z'))) return 0;
    size_t n = 0;
    for (; tag[n]; ++n) {
        char c = tag[n];
        int alnum = (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9');
        if (n >= GAMERTAG_MAX || !(alnum || (c == ' ' && tag[n - 1] != ' '))) return 0;
    }
    return n > 0 && tag[n - 1] != ' ';
}

static void trim_ascii(char *s) {
    size_t n = strlen(s);
    while (n > 0 && (s[n - 1] == '\r' || s[n - 1] == '\n' || s[n - 1] == ' ' || s[n - 1] == '\t')) s[--n] = 0;
}

static void add_profile_unique(const char *tag) {
    if (!tag || !tag[0] || g_cfg.profile_count >= PROFILE_LIST_MAX) return;
    for (int i = 0; i < g_cfg.profile_count; ++i) {
        if (gamertag_ieq(g_cfg.profiles[i], tag)) return;
    }
    snprintf(g_cfg.profiles[g_cfg.profile_count], GAMERTAG_MAX + 1, "%s", tag);
    g_cfg.profile_count++;
}

static void load_launcher_prefs(void) {
    g_cfg.profile_count = 0;
    char saved_profile[GAMERTAG_MAX + 1] = {0};

    wchar_t ini_path[PATH_CAP];
    join_path(ini_path, PATH_CAP, g_cfg.data_dir, L"launcher.ini");
    FILE *f = _wfopen(ini_path, L"rb");
    if (f) {
        char line[PATH_CAP * 4 + 16];
        while (fgets(line, sizeof(line), f)) {
            // Strip only the record terminator. The disc path may end in spaces.
            line[strcspn(line, "\r\n")] = 0;
            if (strncmp(line, "profile=", 8) == 0) {
                snprintf(saved_profile, sizeof(saved_profile), "%s", line + 8);
                trim_ascii(saved_profile);
            } else if (strncmp(line, "skip_launcher=", 14) == 0) {
                g_cfg.skip_launcher = (atoi(line + 14) != 0);
            } else if (strncmp(line, "original_shaders=", 17) == 0) {
                if (!g_cfg.original_shaders_from_cli)
                    g_cfg.original_shaders = (atoi(line + 17) != 0);
            } else if (strncmp(line, "channel=", 8) == 0) {
                g_cfg.channel = strcmp(line + 8, "beta") == 0 ? CHANNEL_BETA :
                                strcmp(line + 8, "release") == 0 ? CHANNEL_RELEASE : CHANNEL_UNSET;
            } else if (strncmp(line, "disc_path=", 10) == 0) {
                wchar_t path[PATH_CAP];
                if (MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, line + 10, -1, path, PATH_CAP))
                    wcscpy(g_cfg.saved_disc_path, path);
            }
        }
        fclose(f);
    }

    wchar_t cat_path[PATH_CAP];
    join_path(cat_path, PATH_CAP, g_cfg.profiles_dir, L"catalog.txt");
    char catalog_tmp[PROFILE_LIST_MAX][GAMERTAG_MAX + 1];
    int catalog_n = 0;
    FILE *cf = _wfopen(cat_path, L"rb");
    if (cf) {
        char line[128];
        if (fgets(line, sizeof(line), cf) && strncmp(line, "H3PROFILES 1", 12) == 0) {
            while (fgets(line, sizeof(line), cf) && catalog_n < PROFILE_LIST_MAX) {
                trim_ascii(line);
                if (strlen(line) >= 18 && line[16] == ' ') {
                    const char *gt = line + 17;
                    if (gamertag_valid(gt)) {
                        snprintf(catalog_tmp[catalog_n++], GAMERTAG_MAX + 1, "%s", gt);
                    }
                }
            }
        }
        fclose(cf);
    }

    if (!g_cfg.profile_from_cli) {
        wchar_t env_w[64] = {0};
        char env_a[64] = {0};
        DWORD length = GetEnvironmentVariableW(L"ODST_PROFILE_NAME", env_w, 64);
        if (!length) length = GetEnvironmentVariableW(L"ODST_GAMERTAG", env_w, 64);
        if (length && length < 64 &&
            WideCharToMultiByte(CP_UTF8, 0, env_w, -1, env_a, sizeof(env_a), NULL, NULL) &&
            gamertag_valid(env_a)) {
            snprintf(g_cfg.profile_name, sizeof(g_cfg.profile_name), "%.*s", GAMERTAG_MAX, env_a);
        } else if (saved_profile[0] && gamertag_valid(saved_profile)) {
            snprintf(g_cfg.profile_name, sizeof(g_cfg.profile_name), "%s", saved_profile);
        } else {
            snprintf(g_cfg.profile_name, sizeof(g_cfg.profile_name), "Player 1");
        }
    }

    add_profile_unique(g_cfg.profile_name);
    add_profile_unique("Player 1");
    for (int i = 0; i < catalog_n; ++i) add_profile_unique(catalog_tmp[i]);

    // 4. Also pick up any Live-linked profiles in <data>\live_account.*.json
    wchar_t live_pat[PATH_CAP];
    join_path(live_pat, PATH_CAP, g_cfg.data_dir, L"live_account.*.json");
    WIN32_FIND_DATAW fd;
    HANDLE fh = FindFirstFileW(live_pat, &fd);
    if (fh != INVALID_HANDLE_VALUE) {
        do {
            if (fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) continue;
            wchar_t jp[PATH_CAP];
            join_path(jp, PATH_CAP, g_cfg.data_dir, fd.cFileName);
            FILE *jf = _wfopen(jp, L"rb");
            if (!jf) continue;
            char jbuf[512];
            size_t jr = fread(jbuf, 1, sizeof(jbuf) - 1, jf);
            fclose(jf);
            jbuf[jr] = 0;
            const char *k = strstr(jbuf, "\"gamertag\"");
            if (!k) continue;
            const char *c = strchr(k + 10, ':');
            if (!c) continue;
            const char *q1 = strchr(c + 1, '"');
            if (!q1) continue;
            const char *q2 = strchr(q1 + 1, '"');
            if (!q2 || q2 <= q1 + 1 || (size_t)(q2 - (q1 + 1)) > GAMERTAG_MAX) continue;
            char gt[GAMERTAG_MAX + 1];
            memcpy(gt, q1 + 1, (size_t)(q2 - (q1 + 1)));
            gt[q2 - (q1 + 1)] = 0;
            if (gamertag_valid(gt)) add_profile_unique(gt);
        } while (FindNextFileW(fh, &fd) && g_cfg.profile_count < PROFILE_LIST_MAX);
        FindClose(fh);
    }
}

static int write_launcher_prefs(const wchar_t *path, const wchar_t *disc) {
    FILE *f = _wfopen(path, L"wb");
    if (!f) return 0;
    int ok = fprintf(f, "profile=%s\nskip_launcher=%d\noriginal_shaders=%d\n",
            g_cfg.profile_name[0] ? g_cfg.profile_name : "Player 1",
            g_cfg.skip_launcher ? 1 : 0,
            g_cfg.original_shaders ? 1 : 0) >= 0;
    if (g_cfg.channel != CHANNEL_UNSET)
        ok = ok && fprintf(f, "channel=%s\n", g_cfg.channel == CHANNEL_BETA ? "beta" : "release") >= 0;
    if (disc[0]) {
        char utf8[PATH_CAP * 4];
        ok = ok && WideCharToMultiByte(CP_UTF8, WC_ERR_INVALID_CHARS, disc, -1,
                                       utf8, sizeof(utf8), NULL, NULL) &&
             fprintf(f, "disc_path=%s\n", utf8) >= 0;
    }
    return fclose(f) == 0 && ok;
}

static void save_launcher_prefs(void) {
    ensure_dir_recursive(g_cfg.data_dir);
    wchar_t ini_path[PATH_CAP], tmp[PATH_CAP];
    if (!join_path(ini_path, PATH_CAP, g_cfg.data_dir, L"launcher.ini") ||
        !format_wide(tmp, PATH_CAP, L"%ls.%lu.tmp", ini_path, GetCurrentProcessId()))
        return;
    if (!write_launcher_prefs(tmp, g_cfg.saved_disc_path) ||
        !MoveFileExW(tmp, ini_path, MOVEFILE_REPLACE_EXISTING))
        DeleteFileW(tmp);
}

static int commit_selected_profile(wchar_t *err_out, size_t err_cap) {
    // What was typed only replaces the saved gamertag once it is known to be a good one.
    char typed[64] = {0};
    snprintf(typed, sizeof(typed), "%s", g_cfg.profile_name);
    if (g_ui.edit_profile) {
        wchar_t wbuf[64] = {0};
        GetWindowTextW(g_ui.edit_profile, wbuf, 63);
        typed[0] = 0;
        WideCharToMultiByte(CP_UTF8, 0, wbuf, -1, typed, sizeof(typed), NULL, NULL);
    }

    char cleaned[GAMERTAG_MAX + 1];
    const char *p = typed;
    while (*p == ' ') p++;
    trim_ascii(typed);
    if (strlen(p) > GAMERTAG_MAX) p = "?";
    snprintf(cleaned, sizeof(cleaned), "%.*s", GAMERTAG_MAX, *p ? p : "Player 1");

    if (!gamertag_valid(cleaned)) {
        if (err_out) format_wide(err_out, err_cap, L"A gamertag starts with a letter and has up to 15 letters, numbers and single spaces.");
        return 0;
    }
    snprintf(g_cfg.profile_name, sizeof(g_cfg.profile_name), "%s", cleaned);
    add_profile_unique(cleaned);
    save_launcher_prefs();

    return 1;
}

static int file_is_newer(const wchar_t *a, const wchar_t *b) {
    WIN32_FILE_ATTRIBUTE_DATA fa, fb;
    if (!GetFileAttributesExW(a, GetFileExInfoStandard, &fa)) return 0;
    if (!GetFileAttributesExW(b, GetFileExInfoStandard, &fb)) return 1;
    return CompareFileTime(&fa.ftLastWriteTime, &fb.ftLastWriteTime) > 0;
}

static void parent_dir(const wchar_t *path, wchar_t *out, size_t cap) {
    wcsncpy(out, path, cap - 1);
    out[cap - 1] = 0;
    wchar_t *slash = wcsrchr(out, L'\\');
    wchar_t *fslash = wcsrchr(out, L'/');
    if (fslash && (!slash || fslash > slash)) slash = fslash;
    if (slash == out || (slash == out + 2 && out[1] == L':')) slash[1] = 0;
    else if (slash) *slash = 0;
    else out[0] = 0;
}

static int validate_odst_disc_dir(wchar_t out[PATH_CAP], const wchar_t *path, wchar_t *reason, size_t reason_cap) {
    if (reason && reason_cap) reason[0] = 0;
    wchar_t candidate[PATH_CAP];
    if (!path || !path[0] || !absolute_path(candidate, path)) {
        if (reason && reason_cap)
            format_wide(reason, reason_cap, L"Select an extracted Halo 3: ODST Campaign Disc 1 folder.");
        return 0;
    }
    size_t len = wcslen(candidate);
    while (len > 3 && (candidate[len - 1] == L'\\' || candidate[len - 1] == L'/')) candidate[--len] = 0;

    if (!is_valid_disc_dir(candidate)) {
        const wchar_t *name = wcsrchr(candidate, L'\\');
        if (name && _wcsicmp(name + 1, L"maps") == 0) {
            wchar_t parent[PATH_CAP], pmaps[PATH_CAP];
            parent_dir(candidate, parent, PATH_CAP);
            if (join_path(pmaps, PATH_CAP, parent, L"maps") && dir_exists(pmaps)) {
                wcscpy(candidate, parent);
            }
        }
    }

    wchar_t intro[PATH_CAP], mid[PATH_CAP], arm[PATH_CAP];
    if (join_path(intro, PATH_CAP, candidate, L"maps\\005_intro.map") && file_exists(intro)) {
        if (reason && reason_cap)
            format_wide(reason, reason_cap, L"That disc is Halo 3, not Halo 3: ODST. Select Halo 3: ODST Campaign Disc 1.");
        return 0;
    }
    if ((join_path(mid, PATH_CAP, candidate, L"maps\\midship.map") && file_exists(mid)) ||
        (join_path(arm, PATH_CAP, candidate, L"maps\\armory.map") && file_exists(arm))) {
        if (reason && reason_cap)
            format_wide(reason, reason_cap, L"That is ODST Disc 2 (Halo 3 Multiplayer). Select Halo 3: ODST Campaign Disc 1.");
        return 0;
    }
    if (!is_valid_disc_dir(candidate)) {
        if (reason && reason_cap)
            format_wide(reason, reason_cap, L"Folder must contain default.xex, maps\\mainmenu.map, and maps\\h100.map.");
        return 0;
    }
    wcscpy(out, candidate);
    return 1;
}

static int normalize_disc_dir(wchar_t out[PATH_CAP], const wchar_t *path) {
    return validate_odst_disc_dir(out, path, NULL, 0);
}

static void write_console_or_stdout(const char *utf8) {
    DWORD len = (DWORD)strlen(utf8);
    HANDLE h = GetStdHandle(STD_OUTPUT_HANDLE);
    if (h && h != INVALID_HANDLE_VALUE) {
        DWORD mode = 0, written = 0;
        if (GetConsoleMode(h, &mode)) {
            WriteConsoleA(h, utf8, len, &written, NULL);
            return;
        }
        if (WriteFile(h, utf8, len, &written, NULL) && written > 0) {
            return;
        }
    }
    if (AttachConsole(ATTACH_PARENT_PROCESS)) {
        h = GetStdHandle(STD_OUTPUT_HANDLE);
        if (h && h != INVALID_HANDLE_VALUE) {
            DWORD written = 0;
            WriteFile(h, utf8, len, &written, NULL);
        }
    }
}

static void print_version(void) {
    char ver[128], abi[64], buf[512];
    WideCharToMultiByte(CP_UTF8, 0, g_cfg.local_version, -1, ver, sizeof(ver), NULL, NULL);
    WideCharToMultiByte(CP_UTF8, 0, g_cfg.shader_abi, -1, abi, sizeof(abi), NULL, NULL);
    snprintf(buf, sizeof(buf), "ODST Reloaded %s (Windows, shader ABI %s)\r\n",
             ver[0] ? ver : "unknown", abi[0] ? abi : "unknown");
    write_console_or_stdout(buf);
}

static void print_help(void) {
    static const char *help =
        "ODST Reloaded - native 64-bit PC port of Halo 3: ODST (Windows)\r\n"
        "\r\n"
        "Usage:\r\n"
        "  Halo3ODST.exe [C:\\path\\to\\Halo3ODST.iso | C:\\path\\to\\odst-disc] [options]\r\n"
        "\r\n"
        "Double-click Halo3ODST.exe for guided first-time setup (select your retail Halo 3: ODST\r\n"
        "Disc 1 image and play). Hold Shift while launching or pass --setup to reopen Setup.\r\n"
        "\r\n"
        "Disc & Setup:\r\n"
        "  --prepare               Prepare --disc DIR without a window, then exit\r\n"
        "  --play                  Start the prepared game directly\r\n"
        "  --setup                 Open the Setup & Maintenance window\r\n"
        "  --iso PATH              Retail Halo 3: ODST Disc 1 image (XGD2/Redump/raw XISO)\r\n"
        "  --disc PATH             Extracted ODST Disc 1 directory\r\n"
        "  --dlc PATH              DLC map packs directory (STFS LIVE/PIRS/CON)\r\n"
        "  --data PATH             Save/cache directory (default: %LOCALAPPDATA%\\halo3-odst)\r\n"
        "  --config PATH           Path to halo3_odst.ini config file\r\n"
#ifndef ODST_RELEASE_BUILD
        "  --shader-pack PATH      Override Pack v3 shader pack path\r\n"
#endif
        "  --reextract             Re-extract ISO even if cached disc exists\r\n"
        "  --original-shaders      Compile and use optional Xbox 360 Shaders\r\n"
        "  --rebuild-shaders       Re-translate optional Xbox 360 shaders\r\n"
        "  -j, --jobs N            Shader translation threads\r\n"
        "\r\n"
        "Graphics, Input & Multiplayer:\r\n"
        "  --res WxH               Window resolution (e.g. 1920x1080, 3840x2160)\r\n"
        "  --window-mode MODE      windowed, borderless, fullscreen\r\n"
        "  --renderer NAME         auto, vulkan\r\n"
#ifndef ODST_RELEASE_BUILD
        "  --scale 1|2|3           Internal render scale (1=720p, 2=1440p, 3=4K)\r\n"
#endif
        "  --fps N                 Target frame rate (30, 60, 120, 240, or 0 uncapped)\r\n"
#ifndef ODST_RELEASE_BUILD
        "  --interpolate 0|1       Toggle high-Hz frame interpolation\r\n"
        "  --no-interpolate        Shorthand for --interpolate 0\r\n"
#endif
        "  --vsync 0|1             Toggle VSync\r\n"
#ifndef ODST_RELEASE_BUILD
        "  --gamma N               Display gamma curve (0..3)\r\n"
        "  --gpu N                 Select Vulkan GPU index\r\n"
        "  --hd-text MODE          HD UI text mode (0=off, 1=native-resolution font, sdf=Guide SDF)\r\n"
        "  --raw-mouse             Enable raw mouse-look\r\n"
        "  --mouse-capture         Capture cursor to window\r\n"
#else
        "  --hd-text 0|1           Enable or disable HD UI text (default: 1)\r\n"
#endif
        "  --mouse-sens FLOAT      Mouse sensitivity multiplier\r\n"
#ifndef ODST_RELEASE_BUILD
        "  --players 1..4          Local split-screen players\r\n"
        "  --guests 0..3           Local guest players\r\n"
        "  --coop-4p               Allow 4-player local Campaign co-op\r\n"
#endif
        "  --gamertag NAME         Local profile / Halo 3 Online gamertag\r\n"
#ifndef ODST_RELEASE_BUILD
        "  --audio-backend NAME    Audio backend\r\n"
        "  --audio-channels 2|6    Audio channels\r\n"
        "  --no-audio              Disable audio output\r\n"
#endif
        "  --voice / --no-voice    Enable or disable microphone voice chat\r\n"
#ifndef ODST_RELEASE_BUILD
        "  --lan                   Enable System Link LAN over UDP\r\n"
        "  --lan-port PORT         System Link UDP port\r\n"
        "  --lan-addr IP           System Link bind address\r\n"
        "  --lan-slots N           Multi-instance LAN slot count\r\n"
        "  --lan-peer IP[:PORT]    Additional LAN peer\r\n"
#endif
        "  --live URL              Live server URL (default: Halo 3 Online)\r\n"
#ifndef ODST_RELEASE_BUILD
        "  --live-account PATH     Xbox Live account token JSON path\r\n"
        "  --map NAME              Quick-boot directly into a map\r\n"
        "  --frame-stats N         Print frame timing stats every N frames\r\n"
#endif
        "  --update / --no-update  Force or skip automatic update check\r\n"
        "  --version               Print bundled version and exit\r\n";
    write_console_or_stdout(help);
}

static int valid_pe(const wchar_t *path) {
    if (!file_exists(path)) return 0;
    FILE *f = _wfopen(path, L"rb");
    if (!f) return 0;
    uint8_t header[64], signature[4];
    int valid = 0;
    if (fread(header, 1, sizeof(header), f) == sizeof(header) && header[0] == 'M' && header[1] == 'Z') {
        uint32_t offset = (uint32_t)header[60] | ((uint32_t)header[61] << 8) |
                          ((uint32_t)header[62] << 16) | ((uint32_t)header[63] << 24);
        valid = _fseeki64(f, offset, SEEK_SET) == 0 &&
                fread(signature, 1, sizeof(signature), f) == sizeof(signature) &&
                memcmp(signature, "PE\0\0", sizeof(signature)) == 0;
    }
    fclose(f);
    return valid;
}

// Check the pack header, file length and table checksum before offering Play.
static int shader_pack_abi(const wchar_t *path) {
    if (!file_exists(path)) return 0;
    FILE *f = _wfopen(path, L"rb");
    if (!f) return 0;

    union {
        struct s_shader_pack_file_header v2;
        struct s_shader_pack_file_header_v3 v3;
    } header;
    int abi = 0;
    if (fread(&header, 1, sizeof(header), f) != sizeof(header) ||
        header.v3.magic != SHADER_PACK_MAGIC ||
        _fseeki64(f, 0, SEEK_END) != 0 ||
        _ftelli64(f) != (int64_t)header.v3.file_size)
        goto done;

    uint32_t header_size, blob_offset, table_crc;
    int version_abi;
    if (header.v3.version == SHADER_PACK_VERSION_XENOS && header.v3.module_count && header.v3.xenos_count) {
        version_abi = (int)header.v3.abi_version;
        if (version_abi != XE_ABI_VERSION && version_abi != XE_ABI_VERSION_BINDLESS) goto done;
        header_size = version_abi == XE_ABI_VERSION_BINDLESS ? sizeof(struct s_shader_pack_file_header_v3_abi6)
                                                            : sizeof(header.v3);
        blob_offset = header.v3.blob_offset;
        table_crc = header.v3.table_crc32;
        if (header.v3.blob_size != header.v3.file_size - blob_offset) goto done;
    } else if (header.v2.version == SHADER_PACK_VERSION && header.v2.module_count && header.v2.microcode_count) {
        version_abi = SHADER_PACK_VERSION;
        header_size = sizeof(header.v2);
        blob_offset = header.v2.blob_offset;
        table_crc = header.v2.table_crc32;
        if (header.v2.blob_size != header.v2.file_size - blob_offset) goto done;
    } else {
        goto done;
    }
    if (header.v3.header_size != header_size || blob_offset <= header_size || blob_offset >= header.v3.file_size ||
        _fseeki64(f, header_size, SEEK_SET) != 0)
        goto done;

    uint32_t crc_table[256];
    for (uint32_t i = 0; i < 256; ++i) {
        uint32_t entry = i;
        for (int bit = 0; bit < 8; ++bit)
            entry = (entry >> 1) ^ ((entry & 1u) ? 0xedb88320u : 0);
        crc_table[i] = entry;
    }
    uint32_t crc = 0xffffffffu;
    uint8_t bytes[8192];
    for (uint32_t remaining = blob_offset - header_size; remaining > 0;) {
        size_t n = remaining < sizeof(bytes) ? remaining : sizeof(bytes);
        if (fread(bytes, 1, n, f) != n) goto done;
        for (size_t i = 0; i < n; ++i)
            crc = (crc >> 8) ^ crc_table[(crc ^ bytes[i]) & 0xffu];
        remaining -= (uint32_t)n;
    }
    if ((crc ^ 0xffffffffu) == table_crc) abi = version_abi;

done:
    fclose(f);
    return abi;
}

static int select_setup_disc(void) {
    if (g_cfg.disc_path[0])
        return normalize_disc_dir(g_cfg.disc_path, g_cfg.disc_path);
    if (g_cfg.saved_disc_path[0] && normalize_disc_dir(g_cfg.disc_path, g_cfg.saved_disc_path))
        return 1;
    wchar_t cached[PATH_CAP];
    if (join_path(cached, PATH_CAP, g_cfg.data_dir, L"disc") && normalize_disc_dir(g_cfg.disc_path, cached))
        return 1;
    if (join_path(cached, PATH_CAP, g_cfg.here_dir, L"disc") && normalize_disc_dir(g_cfg.disc_path, cached))
        return 1;
    return 0;
}

static const wchar_t *external_disc_path(const wchar_t *disc) {
    wchar_t cached[PATH_CAP];
    join_path(cached, PATH_CAP, g_cfg.data_dir, L"disc");
    return _wcsicmp(disc, cached) == 0 ? L"" : disc;
}

static int bundled_performance_pack(wchar_t *out, size_t cap) {
    wchar_t p[PATH_CAP];
    if (!join_path(p, PATH_CAP, g_cfg.bin_dir, L"odst_shaders_performance.pack")) return 0;
    if (shader_pack_abi(p) != SHADER_PACK_VERSION) return 0;
    if (out && cap) {
        if (wcslen(p) >= cap) return 0;
        wcscpy(out, p);
    }
    return 1;
}

static int managed_pack_current(void) {
    int abi = shader_pack_abi(g_cfg.shader_pack);
    if (abi != XE_ABI_VERSION && abi != XE_ABI_VERSION_BINDLESS) return 0;
    wchar_t pack_dir[PATH_CAP], sidecar[PATH_CAP], text[64];
    parent_dir(g_cfg.shader_pack, pack_dir, PATH_CAP);
    if (g_cfg.shader_abi[0]) {
        join_path(sidecar, PATH_CAP, pack_dir, L"abi.txt");
        read_small_text_file(sidecar, text, 64);
        if (wcscmp(text, g_cfg.shader_abi) != 0) return 0;
    }
    return 1;
}

static int check_setup_ready(wchar_t *reason_out, size_t reason_cap) {
    if (reason_out && reason_cap) reason_out[0] = 0;
    if (g_cfg.iso_path[0]) {
        if (reason_out) format_wide(reason_out, reason_cap, g_cfg.reextract ?
                                   L"Re-extracting the selected ODST Disc 1 image..." : L"Preparing the selected ODST Disc 1 image...");
        return 0;
    }
    if (!select_setup_disc()) {
        if (reason_out) format_wide(reason_out, reason_cap, L"Select your retail ODST Disc 1 image or extracted disc folder.");
        return 0;
    }
    if (!game_path_supported(g_cfg.disc_path, sizeof("\\maps\\mainmenu.map") - 1)) {
        if (reason_out) format_wide(reason_out, reason_cap, L"The disc path is too long or uses characters the game cannot open.");
        return 0;
    }
    if (g_cfg.custom_shader_pack && !shader_pack_abi(g_cfg.shader_pack)) {
        if (reason_out) format_wide(reason_out, reason_cap, L"The specified Vulkan shader pack is missing, corrupt, or incompatible.");
        return 0;
    }

    wchar_t pe[PATH_CAP], xex[PATH_CAP];
    join_path(pe, PATH_CAP, g_cfg.data_dir, L"default.pe");
    join_path(xex, PATH_CAP, g_cfg.disc_path, L"default.xex");
    if (!valid_pe(pe) || file_is_newer(xex, pe) ||
        _wcsicmp(external_disc_path(g_cfg.disc_path), external_disc_path(g_cfg.saved_disc_path)) != 0) {
        if (reason_out) format_wide(reason_out, reason_cap, L"Updating retail executable data...");
        return 0;
    }
    if (!g_cfg.custom_shader_pack) {
        if (g_cfg.original_shaders) {
            if (g_cfg.rebuild_shaders || !managed_pack_current()) {
                if (reason_out) format_wide(reason_out, reason_cap, L"Xbox 360 Shaders need to be compiled from your ODST disc.");
                return 0;
            }
        } else if (!bundled_performance_pack(NULL, 0) && !managed_pack_current()) {
            if (reason_out) format_wide(reason_out, reason_cap, L"Bundled shaders are missing. Select 'Xbox 360 Shaders' or reinstall.");
            return 0;
        }
    }
    return 1;
}

static void ui_set_status(int pct, int err, const wchar_t *stage, const wchar_t *detail) {
    EnterCriticalSection(&g_ui.lock);
    BOOL changed = (pct >= 0 && pct != g_ui.progress_pct) || err != g_ui.has_error ||
                   (stage && wcsncmp(g_ui.stage_text, stage, 255)) ||
                   (detail && wcsncmp(g_ui.detail_text, detail, 511));
    if (pct >= 0) g_ui.progress_pct = pct;
    g_ui.has_error = err;
    if (stage) {
        wcsncpy(g_ui.stage_text, stage, 255);
        g_ui.stage_text[255] = 0;
    }
    if (detail) {
        wcsncpy(g_ui.detail_text, detail, 511);
        g_ui.detail_text[511] = 0;
    }
    if (changed && g_ui.hwnd && !g_ui.progress_pending)
        g_ui.progress_pending = PostMessageW(g_ui.hwnd, WM_APP_PROGRESS, 0, 0);
    LeaveCriticalSection(&g_ui.lock);
    if (prepare_only && stage && !err && pct >= 0) {
        char utf8[256] = {0};
        WideCharToMultiByte(CP_UTF8, 0, stage, -1, utf8, sizeof(utf8), NULL, NULL);
        printf("progress %.2g %s\n", pct / 100.0, utf8);
        fflush(stdout);
    }
}

// Encode arguments using the Windows CRT backslash and quote rules.
static int build_command_line(wchar_t *out, size_t cap, const wchar_t *const argv[]) {
    if (!cap) return 0;
    out[0] = 0;
    size_t used = 0;
    for (size_t arg = 0; argv[arg]; ++arg) {
        if (cap - used < (arg ? 4u : 3u)) return 0;
        if (arg) out[used++] = L' ';
        out[used++] = L'"';
        const wchar_t *p = argv[arg];
        for (;;) {
            size_t slashes = 0;
            while (*p == L'\\') {
                ++slashes;
                ++p;
            }
            if (*p == L'"' || !*p) slashes *= 2;
            if (*p == L'"') ++slashes;
            if (slashes + (*p ? 3u : 2u) > cap - used) return 0;
            while (slashes > 0) {
                out[used++] = L'\\';
                --slashes;
            }
            if (!*p) break;
            out[used++] = *p++;
        }
        out[used++] = L'"';
    }
    out[used] = 0;
    return 1;
}

// Run a windowless child, parsing the setup or prewarm progress protocol.
#include "launcher_prewarm.h"

static int run_tool_with_progress(const wchar_t *const argv[], HANDLE log_file,
                                  int pct_start, int pct_end, const wchar_t *stage_label,
                                  wchar_t *last_err, size_t last_err_cap) {
    if (InterlockedCompareExchange(&g_ui.cancel_requested, 0, 0)) return -2;

    wchar_t cmd[CMD_CAP];
    if (!build_command_line(cmd, CMD_CAP, argv)) {
        format_wide(last_err, last_err_cap, L"The helper command line is too long.");
        return -1;
    }

    SECURITY_ATTRIBUTES sa = { sizeof(sa), NULL, TRUE };
    HANDLE read_pipe = NULL, write_pipe = NULL;
    if (!CreatePipe(&read_pipe, &write_pipe, &sa, 0)) return -1;
    SetHandleInformation(read_pipe, HANDLE_FLAG_INHERIT, 0);

    STARTUPINFOW si;
    ZeroMemory(&si, sizeof(si));
    si.cb = sizeof(si);
    si.dwFlags = STARTF_USESTDHANDLES | STARTF_USESHOWWINDOW;
    si.wShowWindow = SW_HIDE;
    si.hStdOutput = write_pipe;
    si.hStdError = write_pipe;
    si.hStdInput = GetStdHandle(STD_INPUT_HANDLE);

    PROCESS_INFORMATION pi;
    ZeroMemory(&pi, sizeof(pi));
    // A detached console program still writes to the inherited pipe. This
    // avoids starting a hidden console host just to check a warm stamp.
    DWORD flags = stage_label ? CREATE_NO_WINDOW : DETACHED_PROCESS;
    const wchar_t *cwd = stage_label ? g_cfg.data_dir : g_cfg.here_dir;
    if (!CreateProcessW(argv[0], cmd, NULL, NULL, TRUE, flags, NULL, cwd, &si, &pi)) {
        DWORD error = GetLastError();
        CloseHandle(read_pipe);
        CloseHandle(write_pipe);
        format_wide(last_err, last_err_cap, L"Failed to launch helper tool (error %lu).", error);
        return -1;
    }
    CloseHandle(write_pipe);
    CloseHandle(pi.hThread);

    EnterCriticalSection(&g_ui.lock);
    g_ui.active_child = pi.hProcess;
    if (InterlockedCompareExchange(&g_ui.cancel_requested, 0, 0)) TerminateProcess(pi.hProcess, 1);
    LeaveCriticalSection(&g_ui.lock);

    char chunk[1024];
    char line[1024];
    size_t line_len = 0;
    DWORD nread = 0;
    while (ReadFile(read_pipe, chunk, sizeof(chunk), &nread, NULL) && nread > 0) {
        if (log_file && log_file != INVALID_HANDLE_VALUE) {
            DWORD written = 0;
            WriteFile(log_file, chunk, nread, &written, NULL);
        }
        if (g_cfg.headless) {
            HANDLE hOut = GetStdHandle(STD_OUTPUT_HANDLE);
            if (hOut && hOut != INVALID_HANDLE_VALUE) {
                DWORD w = 0;
                WriteFile(hOut, chunk, nread, &w, NULL);
            }
        }
        for (DWORD i = 0; i < nread; ++i) {
            char c = chunk[i];
            if (c == '\r') continue;
            if (c == '\n') {
                line[line_len] = 0;
                if (!stage_label) {
                    prewarm_progress(line);
                } else if (strncmp(line, "PROGRESS ", 9) == 0) {
                    char *endp = NULL;
                    long p = strtol(line + 9, &endp, 10);
                    if (p < 0) p = 0;
                    if (p > 100) p = 100;
                    const char *msg = (endp && *endp == ' ') ? (endp + 1) : "";
                    int mapped = pct_start + (int)((p * (pct_end - pct_start)) / 100);
                    wchar_t wmsg[512] = {0};
                    MultiByteToWideChar(CP_UTF8, 0, msg, -1, wmsg, 511);
                    ui_set_status(mapped, 0, stage_label, wmsg);
                } else if (line[0] == '[') {
                    int cur = 0, tot = 0;
                    if (sscanf(line, "[%d/%d]", &cur, &tot) == 2 && tot > 0) {
                        int p = (cur * 92) / tot;
                        int mapped = pct_start + (p * (pct_end - pct_start)) / 100;
                        wchar_t wline[512] = {0};
                        MultiByteToWideChar(CP_UTF8, 0, line, -1, wline, 511);
                        ui_set_status(mapped, 0, stage_label, wline);
                    } else if (strncmp(line, "[ SPA ]", 7) == 0) {
                        int mapped = pct_start + (96 * (pct_end - pct_start)) / 100;
                        ui_set_status(mapped, 0, stage_label, L"Extracting achievement data and icons...");
                    }
                } else if (line_len > 0) {
                    wchar_t wline[512] = {0};
                    MultiByteToWideChar(CP_UTF8, 0, line, -1, wline, 511);
                    wcsncpy(last_err, wline, last_err_cap - 1);
                    last_err[last_err_cap - 1] = 0;
                }
                line_len = 0;
            } else if (line_len < sizeof(line) - 1) {
                line[line_len++] = c;
            }
        }
    }
    CloseHandle(read_pipe);

    WaitForSingleObject(pi.hProcess, INFINITE);
    DWORD exit_code = 1;
    GetExitCodeProcess(pi.hProcess, &exit_code);

    EnterCriticalSection(&g_ui.lock);
    g_ui.active_child = NULL;
    LeaveCriticalSection(&g_ui.lock);
    CloseHandle(pi.hProcess);

    if (InterlockedCompareExchange(&g_ui.cancel_requested, 0, 0)) return -2;
    return (int)exit_code;
}

typedef struct {
    wchar_t path[PATH_CAP];
    wchar_t tmp[PATH_CAP];
    wchar_t backup[PATH_CAP];
    int had_previous;
} SetupFile;

static int remove_setup_file(const wchar_t *path) {
    if (DeleteFileW(path)) return 1;
    DWORD error = GetLastError();
    return error == ERROR_FILE_NOT_FOUND || error == ERROR_PATH_NOT_FOUND;
}

static int prepare_setup_file(SetupFile *file, const wchar_t *dir, const wchar_t *name) {
    if (!join_path(file->path, PATH_CAP, dir, name)) return 0;
    if (!format_wide(file->tmp, PATH_CAP, L"%ls.tmp", file->path) ||
        !format_wide(file->backup, PATH_CAP, L"%ls.bak", file->path)) {
        file->tmp[0] = 0;
        return 0;
    }
    if ((prepare_only || (repair_mode && wcscmp(name, L"launcher.ini"))) &&
        file_exists(file->path) && !remove_setup_file(file->backup)) return 0;
    return remove_setup_file(file->tmp);
}

static int move_setup_path(const wchar_t *from, const wchar_t *to) {
    return MoveFileExW(from, to, MOVEFILE_REPLACE_EXISTING);
}

static int sync_setup_file(const wchar_t *path) {
    HANDLE file = CreateFileW(path, GENERIC_WRITE, FILE_SHARE_READ, NULL, OPEN_EXISTING,
                              FILE_ATTRIBUTE_NORMAL, NULL);
    if (file == INVALID_HANDLE_VALUE) return 0;
    BOOL ok = FlushFileBuffers(file);
    return CloseHandle(file) && ok;
}

// Only used on extracted staging trees and retired caches. Never traverse links.
static void remove_disc_tree(const wchar_t *path, unsigned depth) {
    if (depth == 0) return;
    DWORD attr = GetFileAttributesW(path);
    if (attr == INVALID_FILE_ATTRIBUTES) return;
    if (!(attr & FILE_ATTRIBUTE_DIRECTORY)) {
        DeleteFileW(path);
        return;
    }
    if (!(attr & FILE_ATTRIBUTE_REPARSE_POINT)) {
        wchar_t child[PATH_CAP];
        WIN32_FIND_DATAW entry;
        if (!join_path(child, PATH_CAP, path, L"*")) return;
        HANDLE find = FindFirstFileW(child, &entry);
        if (find != INVALID_HANDLE_VALUE) {
            do {
                if (wcscmp(entry.cFileName, L".") == 0 || wcscmp(entry.cFileName, L"..") == 0) continue;
                if (join_path(child, PATH_CAP, path, entry.cFileName)) remove_disc_tree(child, depth - 1);
            } while (FindNextFileW(find, &entry));
            FindClose(find);
        }
    }
    RemoveDirectoryW(path);
}

static int setup_cancelled(void) {
    return InterlockedCompareExchange(&g_ui.cancel_requested, 0, 0) != 0;
}

static int start_publishing(void) {
    EnterCriticalSection(&g_ui.lock);
    int publish = !setup_cancelled();
    g_ui.publishing = publish;
    LeaveCriticalSection(&g_ui.lock);
    return publish;
}

// Keep backups until every replacement has been published.
static int publish_setup(SetupFile files[], size_t count, const wchar_t *disc, const wchar_t *staged_disc,
                         const wchar_t *disc_backup) {
    size_t published = 0;
    int saved_disc = 0, moved_disc = 0, ok = 0;
    for (size_t i = 0; i < count; ++i) {
        SetupFile *file = &files[i];
        if (!sync_setup_file(file->tmp)) goto finish;
        DWORD attr = GetFileAttributesW(file->path);
        if (attr == INVALID_FILE_ATTRIBUTES) {
            DWORD error = GetLastError();
            if (error != ERROR_FILE_NOT_FOUND && error != ERROR_PATH_NOT_FOUND) goto finish;
            continue;
        }
        if (!CreateHardLinkW(file->backup, file->path, NULL) && !CopyFileW(file->path, file->backup, TRUE)) {
            DWORD error = GetLastError();
            if (error != ERROR_FILE_EXISTS && error != ERROR_ALREADY_EXISTS) remove_setup_file(file->backup);
            goto finish;
        }
        file->had_previous = 1;
    }
    if (!start_publishing()) goto finish;
    if (staged_disc[0]) {
        if (GetFileAttributesW(disc_backup) != INVALID_FILE_ATTRIBUTES) goto finish;
        if (GetFileAttributesW(disc) != INVALID_FILE_ATTRIBUTES) {
            if (!MoveFileW(disc, disc_backup)) goto finish;
            saved_disc = 1;
        }
        if (!MoveFileW(staged_disc, disc)) goto finish;
        moved_disc = 1;
    }
    for (; published < count; ++published) {
        if (!move_setup_path(files[published].tmp, files[published].path)) goto finish;
    }
    ok = 1;

finish:
    if (!ok) {
        for (size_t i = 0; i < published; ++i) {
            if (files[i].had_previous) {
                move_setup_path(files[i].backup, files[i].path);
                files[i].had_previous = 0;
            } else {
                remove_setup_file(files[i].path);
            }
        }
        if (moved_disc) move_setup_path(disc, staged_disc);
        if (saved_disc) move_setup_path(disc_backup, disc);
    } else if (saved_disc) {
        remove_disc_tree(disc_backup, 32);
    }
    for (size_t i = 0; i < count; ++i) {
        if (files[i].had_previous) remove_setup_file(files[i].backup);
    }
    return ok;
}

#include "launcher_prepare.h"
#include "launcher_repair.h"

static DWORD WINAPI setup_worker_proc(LPVOID param) {
    (void)param;
    SetupFile files[6] = {0};
    size_t count = 0;
    wchar_t cached_disc[PATH_CAP], staged_disc[PATH_CAP] = {0}, disc_backup[PATH_CAP] = {0};
    wchar_t pack_manifest[PATH_CAP] = {0}, last_err[512] = {0};
    int ok = 0, rc = 0;
    HANDLE lock = INVALID_HANDLE_VALUE, log_file = INVALID_HANDLE_VALUE;

    ensure_dir_recursive(g_cfg.data_dir);
    wchar_t lock_path[PATH_CAP], log_path[PATH_CAP];
    if (!join_path(lock_path, PATH_CAP, g_cfg.data_dir, L".setup.lock") ||
        !join_path(log_path, PATH_CAP, g_cfg.data_dir, L"setup.log") ||
        !join_path(cached_disc, PATH_CAP, g_cfg.data_dir, L"disc"))
        goto staging_failed;
    lock = CreateFileW(lock_path, GENERIC_WRITE, 0, NULL, OPEN_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL);
    if (lock == INVALID_HANDLE_VALUE) {
        DWORD error = GetLastError();
        if (error != ERROR_SHARING_VIOLATION) goto staging_failed;
        ui_set_status(0, 1, L"Halo 3: ODST Setup Is Busy", L"Another launcher is preparing this data folder.");
        goto finish;
    }
    log_file = CreateFileW(log_path, GENERIC_WRITE, FILE_SHARE_READ, NULL,
                          CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL);

    if (g_cfg.custom_shader_pack && !shader_pack_abi(g_cfg.shader_pack)) {
        ui_set_status(0, 1, L"Invalid Vulkan Shader Pack",
                      L"The specified pack is missing, corrupt, or incompatible. Provide a valid pack or remove the override.");
        goto finish;
    }

    if (repair_mode == REPAIR_SCAN && !repair_recover_disc(cached_disc)) goto staging_failed;
    int has_base = select_setup_disc();
    int need_extract = g_cfg.iso_path[0] != 0;
    if (has_base && !need_extract && !game_path_supported(g_cfg.disc_path, sizeof("\\maps\\mainmenu.map") - 1)) {
        ui_set_status(0, 1, L"ODST Disc Path Error",
                      L"Choose a shorter disc path with characters supported by the Windows system code page.");
        goto finish;
    }
    wchar_t dlc_root[PATH_CAP] = {0};
    DWORD dlc_len = GetEnvironmentVariableW(L"ODST_DLC", dlc_root, PATH_CAP);
    if (dlc_len >= PATH_CAP) goto staging_failed;
    if (!dlc_len && !join_path(dlc_root, PATH_CAP, g_cfg.data_dir, L"dlc")) goto staging_failed;

    int want_original = !g_cfg.custom_shader_pack && (g_cfg.original_shaders || !bundled_performance_pack(NULL, 0) ||
                         (repair_mode && file_exists(g_cfg.shader_pack)));
    if (prepare_only) {
        wchar_t h100[PATH_CAP];
        if (need_extract || !has_base || !join_path(h100, PATH_CAP, g_cfg.disc_path, L"maps\\h100.map") ||
            !file_exists(h100)) {
            ui_set_status(0, 1, L"Invalid Halo 3: ODST Disc",
                          L"Choose the extracted retail Halo 3: ODST Disc 1 folder with default.xex and maps\\h100.map.");
            goto finish;
        }
        if (prepared_version_current() && check_setup_ready(NULL, 0)) {
            ui_set_status(100, 0, L"Already built", NULL);
            ok = 1;
            goto finish;
        }
        wchar_t marker[PATH_CAP];
        if (!join_path(marker, PATH_CAP, g_cfg.data_dir, L"setup.ready") || !remove_setup_file(marker))
            goto staging_failed;
        if (want_original && !managed_pack_current()) g_cfg.rebuild_shaders = 1;
    }
    const wchar_t *disc = g_cfg.disc_path;
    if (need_extract) {
        if (!validate_odst_iso(g_cfg.iso_path, last_err, 512)) {
            ui_set_status(0, 1, L"Invalid ODST Disc Image", last_err);
            goto finish;
        }
        wchar_t xiso[PATH_CAP], disc_tmp[PATH_CAP];
        if (!join_path(xiso, PATH_CAP, g_cfg.bin_dir, L"xiso.exe") ||
            !join_path(disc_tmp, PATH_CAP, g_cfg.data_dir, L"disc.tmp") ||
            !join_path(disc_backup, PATH_CAP, g_cfg.data_dir, L"disc.bak"))
            goto staging_failed;
        remove_disc_tree(disc_tmp, 32);
        if (!CreateDirectoryW(disc_tmp, NULL)) goto staging_failed;
        wcscpy(staged_disc, disc_tmp);
        disc = staged_disc;
        const wchar_t *label = want_original ? L"Step 1 of 2 - Extracting ODST Disc 1 image"
                                             : L"Extracting ODST Disc 1 image";
        ui_set_status(1, 0, label, L"Scanning Xbox 360 disc image...");
        const wchar_t *argv[] = { xiso, L"extract", L"--progress", g_cfg.iso_path, disc, NULL };
        last_err[0] = 0;
        rc = run_tool_with_progress(argv, log_file, 0, (want_original || repair_mode) ? 55 : 92, label, last_err, 512);
        if (setup_cancelled()) goto cancelled;
        if (rc != 0 || !is_valid_disc_dir(disc)) {
            ui_set_status(0, 1, L"ISO Extraction Failed",
                          rc != 0 && last_err[0] ? last_err :
                          L"Select a retail Halo 3: ODST Campaign Disc 1 ISO with default.xex, maps\\mainmenu.map, and maps\\h100.map.");
            goto finish;
        }
    } else if (!has_base && !repair_mode) {
        wchar_t folder_reason[256] = {0};
        if (g_cfg.disc_path[0])
            validate_odst_disc_dir(g_cfg.disc_path, g_cfg.disc_path, folder_reason, 256);
        ui_set_status(0, 1, L"Invalid ODST Disc Folder",
                      folder_reason[0] ? folder_reason :
                      L"Select an extracted disc folder with default.xex, maps\\mainmenu.map, and maps\\h100.map.");
        goto finish;
    }

    if (repair_mode && ((!need_extract && !has_base) || !repair_check_disc(disc, need_extract))) {
        if (setup_cancelled()) goto cancelled;
        repair_media_error();
        goto finish;
    }

    const wchar_t *external = need_extract ? L"" : external_disc_path(disc);
    int disc_changed = _wcsicmp(external, g_cfg.saved_disc_path) != 0;
    wchar_t xex[PATH_CAP], active_pe[PATH_CAP];
    if (!join_path(xex, PATH_CAP, disc, L"default.xex") ||
        !join_path(active_pe, PATH_CAP, g_cfg.data_dir, L"default.pe"))
        goto staging_failed;
    const wchar_t *pe = active_pe;
    int need_pe = need_extract || disc_changed || !valid_pe(pe) || file_is_newer(xex, pe);
    if (repair_mode && !need_pe) {
        ui_set_status(60, 0, L"Checking game files", L"Checking the game program and shaders...");
        need_pe = !repair_fingerprints(pe, want_original ? g_cfg.shader_pack : NULL, NULL);
        if (setup_cancelled()) goto cancelled;
    }
    if (need_pe) {
        wchar_t xex2pe[PATH_CAP];
        SetupFile *output = &files[count++];
        if (!join_path(xex2pe, PATH_CAP, g_cfg.bin_dir, L"xex2pe.exe") ||
            !prepare_setup_file(output, g_cfg.data_dir, L"default.pe"))
            goto staging_failed;
        pe = output->tmp;
        const wchar_t *label = L"Unpacking default.xex";
        int unpack_start = repair_mode ? 61 : need_extract ? (want_original ? 56 : 93) : 2;
        ui_set_status(unpack_start, 0, label, L"Preparing the retail executable...");
        const wchar_t *argv[] = { xex2pe, xex, pe, NULL };
        last_err[0] = 0;
        rc = run_tool_with_progress(argv, log_file, unpack_start, want_original ? unpack_start + 2 : 99, label, last_err, 512);
        if (setup_cancelled()) goto cancelled;
        if (rc != 0 || !valid_pe(pe)) {
            if (repair_mode && file_exists(xex2pe) && rc >= 0) {
                repair_media_error();
                goto finish;
            }

            ui_set_status(0, 1, L"XEX Unpack Failed",
                          rc != 0 && last_err[0] ? last_err : L"Failed to unpack a valid retail executable. See setup.log for details.");
            goto finish;
        }
    }

    int compiled_original = 0;
    if (want_original && (need_pe || g_cfg.rebuild_shaders || !managed_pack_current())) {
        wchar_t pack_dir[PATH_CAP], maps[PATH_CAP], shaderpack[PATH_CAP], jobs[32], abi[8];
        int target_abi = g_cfg.requested_abi;
        if (!target_abi)
            target_abi = shader_pack_abi(g_cfg.shader_pack) == XE_ABI_VERSION_BINDLESS ?
                         XE_ABI_VERSION_BINDLESS : XE_ABI_VERSION;
        parent_dir(g_cfg.shader_pack, pack_dir, PATH_CAP);
        ensure_dir_recursive(pack_dir);
        SetupFile *output = &files[count++];
        if (!join_path(maps, PATH_CAP, disc, L"maps") ||
            !join_path(shaderpack, PATH_CAP, g_cfg.bin_dir, L"shaderpack.exe") ||
            !prepare_setup_file(output, pack_dir, L"odst_shaders.pack") ||
            !format_wide(jobs, 32, L"%d", g_cfg.jobs) ||
            !format_wide(abi, 8, L"%d", target_abi))
            goto staging_failed;
        if (!format_wide(pack_manifest, PATH_CAP, L"%ls.tsv", output->tmp)) {
            pack_manifest[0] = 0;
            goto staging_failed;
        }
        if (!remove_setup_file(pack_manifest)) goto staging_failed;
        const wchar_t *argv[17] = { shaderpack, L"--xenos", L"--xenos-abi", abi, L"--all", L"--progress",
                                 L"--maps-dir", maps, L"--executable", pe, L"--out", output->tmp, L"-j", jobs };
        if (dir_exists(dlc_root)) {
            argv[14] = L"--dlc-dir";
            argv[15] = dlc_root;
        }
        const wchar_t *label = L"Compiling Vulkan Shaders";
        int shader_start = repair_mode ? 64 : need_extract ? 58 : 5;
        ui_set_status(shader_start, 0, label, L"Reading Halo 3: ODST map files...");
        last_err[0] = 0;
        rc = run_tool_with_progress(argv, log_file, shader_start, 99, label, last_err, 512);
        if (setup_cancelled()) goto cancelled;
        if (rc != 0 || shader_pack_abi(output->tmp) != target_abi) {
            ui_set_status(0, 1, L"Shader Compilation Failed",
                          !g_ui.hwnd && rc != 0 && last_err[0] ? last_err :
                          L"Could not build the Original shader pack. See setup.log for details.");
            goto finish;
        }
        if (g_cfg.shader_abi[0]) {
            SetupFile *stamp = &files[count++];
            if (!prepare_setup_file(stamp, pack_dir, L"abi.txt") ||
                !write_small_text_file(stamp->tmp, g_cfg.shader_abi))
                goto staging_failed;
        }
        if (!repair_fingerprints(pe, output->tmp, &files[count++])) goto staging_failed;
        compiled_original = 1;
    } else if (need_pe && !repair_fingerprints(pe, NULL, &files[count++])) {
        goto staging_failed;
    }

    if (disc_changed) {
        SetupFile *prefs = &files[count++];
        if (!prepare_setup_file(prefs, g_cfg.data_dir, L"launcher.ini") ||
            !write_launcher_prefs(prefs->tmp, external))
            goto staging_failed;
    }
    if (prepare_only) {
        SetupFile *marker = &files[count++];
        if (!prepare_setup_file(marker, g_cfg.data_dir, L"setup.ready") ||
            !write_small_text_file(marker->tmp, SETUP_VERSION))
            goto staging_failed;
    }
    if (repair_mode && !count && !staged_disc[0]) {
        if (setup_cancelled()) goto cancelled;
        repair_complete(0);
        ok = 1;
        goto finish;
    }
    if (!publish_setup(files, count, cached_disc, staged_disc, disc_backup)) goto staging_failed;
    if (pack_manifest[0]) {
        wchar_t manifest[PATH_CAP];
        if (format_wide(manifest, PATH_CAP, L"%ls.tsv", g_cfg.shader_pack))
            move_setup_path(pack_manifest, manifest);
    }
    if (need_extract) {
        wcscpy(g_cfg.disc_path, cached_disc);
        g_cfg.iso_path[0] = 0;
        g_cfg.reextract = 0;
    }
    if (disc_changed) wcscpy(g_cfg.saved_disc_path, external);
    g_cfg.rebuild_shaders = 0;
    if (repair_mode) repair_complete(1);
    else ui_set_status(prepare_only ? 100 : 0, 0, L"Ready to play", L"");
    (void)compiled_original;
    ok = 1;
    goto finish;

staging_failed:
    if (!setup_cancelled()) {
        ui_set_status(0, 1, L"Setup Could Not Save Files",
                      L"Check available space, data-folder permissions, and path length, then try again.");
        goto finish;
    }
cancelled:
    if (repair_mode) {
        ui_set_status(0, 0, L"Repair cancelled", L"No game data was replaced.");
    } else if (g_ui.original_compile_job) {
        ui_set_status(0, 0, L"", L"Building the Xbox 360 shaders was cancelled.");
    } else {
        ui_set_status(0, 0, L"", L"Setup was cancelled. Add your ODST disc image or folder to try again.");
    }

finish:
    for (size_t i = 0; i < count; ++i) {
        if (files[i].tmp[0]) remove_setup_file(files[i].tmp);
    }
    if (pack_manifest[0]) remove_setup_file(pack_manifest);
    if (staged_disc[0]) remove_disc_tree(staged_disc, 32);
    if ((g_cfg.headless || prepare_only) && !ok) fwprintf(stderr, L"%ls: %ls\n", g_ui.stage_text, g_ui.detail_text);
    if (log_file != INVALID_HANDLE_VALUE) CloseHandle(log_file);
    if (lock != INVALID_HANDLE_VALUE) CloseHandle(lock);
    if (g_ui.hwnd) PostMessageW(g_ui.hwnd, WM_APP_DONE, (WPARAM)ok, 0);
    return ok ? 0 : 1;
}

static void ui_refresh(void);

static void set_graphics_environment(void) {
    if (g_cfg.data_scoped) SetEnvironmentVariableW(L"ODST_DATA", g_cfg.data_dir);
    SetEnvironmentVariableW(L"ODST_DISC", g_cfg.disc_path);
    // the release version, sent to Halo 3 Online so it can tell which build a player runs
    SetEnvironmentVariableW(L"ODST_RELEASE_VERSION",
        (g_cfg.local_version[0] && wcscmp(g_cfg.local_version, L"unknown") != 0) ? g_cfg.local_version : NULL);
    // ABI 6 lives at the same managed path as ABI 5 after a compatibility rebuild.
    if (g_cfg.custom_shader_pack || ((g_cfg.original_shaders || !bundled_performance_pack(NULL, 0)) &&
                                     shader_pack_abi(g_cfg.shader_pack) == XE_ABI_VERSION_BINDLESS)) {
        SetEnvironmentVariableW(L"ODST_SHADER_PACK", g_cfg.shader_pack);
    } else if (!g_cfg.original_shaders) {
        wchar_t perf[PATH_CAP];
        if (bundled_performance_pack(perf, PATH_CAP))
            SetEnvironmentVariableW(L"ODST_SHADER_PACK", perf);
        else
            SetEnvironmentVariableW(L"ODST_SHADER_PACK", NULL);
    } else {
        SetEnvironmentVariableW(L"ODST_SHADER_PACK", NULL);
    }
    wchar_t tmp[64];
    if (!GetEnvironmentVariableW(L"ODST_VULKAN", tmp, 64))
        SetEnvironmentVariableW(L"ODST_VULKAN", L"1");
}

static DWORD WINAPI prewarm_worker(LPVOID unused) {
    (void)unused;
    wchar_t exe[PATH_CAP], error[128];
    const wchar_t *argv[] = {exe, NULL};
    if (join_path(exe, PATH_CAP, g_cfg.bin_dir, L"halo3-odst.exe"))
        run_tool_with_progress(argv, NULL, 0, 100, NULL, error, 128);
    EnterCriticalSection(&g_ui.lock);
    g_ui.prewarm_finished = 1;
    if (g_ui.hwnd) PostMessageW(g_ui.hwnd, WM_APP_DONE, 0, 0);
    LeaveCriticalSection(&g_ui.lock);
    return 0;
}

static void start_prewarm(void) {
    set_graphics_environment();
    g_ui.prewarming = g_ui.busy = 1;
    g_ui.publishing = 0;
    InterlockedExchange(&g_ui.cancel_requested, 0);
    g_ui.prewarm_progress = CreateEventW(NULL, TRUE, FALSE, NULL);
    if (SetEnvironmentVariableW(L"ODST_PREWARM_ONLY", L"1"))
        g_ui.worker_thread = CreateThread(NULL, 0, prewarm_worker, NULL, 0, NULL);
    if (g_ui.hwnd && !g_ui.worker_thread) PostMessageW(g_ui.hwnd, WM_APP_DONE, 0, 0);
}

static void start_setup_worker(void) {
    if (g_ui.busy) return;
    InterlockedExchange(&g_ui.cancel_requested, 0);
    g_ui.publishing = 0;
    g_ui.ready_to_play = 0;
    g_ui.busy = 1;
    g_ui.has_error = 0;
    g_ui.progress_pct = 0;
    g_ui.profile_err[0] = 0;
    ui_set_status(0, 0, L"Getting ready", L"");
    ui_refresh();
    g_ui.worker_thread = CreateThread(NULL, 0, setup_worker_proc, NULL, 0, NULL);
    if (!g_ui.worker_thread) {
        g_ui.busy = repair_mode = 0;
        ui_set_status(0, 1, L"Setup could not start", L"Try adding your ODST disc image again.");
        ui_refresh();
    }
}

static void pick_iso_file(HWND hwnd) {
    wchar_t path[PATH_CAP] = {0};
    OPENFILENAMEW ofn;
    ZeroMemory(&ofn, sizeof(ofn));
    ofn.lStructSize = sizeof(ofn);
    ofn.hwndOwner = hwnd;
    ofn.lpstrFilter = L"Xbox 360 ISO Images (*.iso)\0*.iso\0All Files (*.*)\0*.*\0";
    ofn.lpstrFile = path;
    ofn.nMaxFile = PATH_CAP;
    ofn.lpstrTitle = L"Select your retail Halo 3: ODST Disc 1 ISO";
    ofn.Flags = OFN_FILEMUSTEXIST | OFN_PATHMUSTEXIST | OFN_HIDEREADONLY | OFN_NOCHANGEDIR;
    if (GetOpenFileNameW(&ofn)) {
        wchar_t reason[256] = {0};
        if (validate_odst_iso(path, reason, 256)) {
            wcsncpy(g_cfg.iso_path, path, PATH_CAP - 1);
            g_cfg.disc_path[0] = 0;
            g_cfg.reextract = 1;
            start_setup_worker();
        } else {
            ui_set_status(0, 1, L"That file is not a Halo 3: ODST disc", reason);
            ui_refresh();
        }
    }
}

static void pick_disc_folder(HWND hwnd) {
    BROWSEINFOW bi;
    ZeroMemory(&bi, sizeof(bi));
    bi.hwndOwner = hwnd;
    bi.lpszTitle = L"Select your extracted retail ODST Disc 1 folder (containing default.xex and maps\\)";
    bi.ulFlags = BIF_RETURNONLYFSDIRS | BIF_NEWDIALOGSTYLE | BIF_NONEWFOLDERBUTTON;
    PIDLIST_ABSOLUTE pidl = SHBrowseForFolderW(&bi);
    if (pidl) {
        wchar_t path[PATH_CAP] = {0};
        if (SHGetPathFromIDListW(pidl, path)) {
            wchar_t reason[256] = {0};
            if (!validate_odst_disc_dir(g_cfg.disc_path, path, reason, 256)) {
                ui_set_status(0, 1, L"That is not a Halo 3: ODST disc folder", reason);
                ui_refresh();
            } else {
                g_cfg.iso_path[0] = 0;
                g_cfg.reextract = 0;
                start_setup_worker();
            }
        }
        CoTaskMemFree(pidl);
    }
}

// The updater is a script beside the game. It is absent from copies that something else keeps up to date.
static int externally_managed(void) {
    wchar_t managed[2];
    return GetEnvironmentVariableW(L"RECOMPLAUNCHER", managed, 2) == 1 && managed[0] == L'1';
}

static int game_binary_present(void) {
    wchar_t path[PATH_CAP];
    return join_path(path, PATH_CAP, g_cfg.bin_dir, L"halo3-odst.exe") && file_exists(path);
}

static int updater_path(wchar_t ps1[PATH_CAP]) {
    return !externally_managed() && join_path(ps1, PATH_CAP, g_cfg.bin_dir, L"update.ps1") && file_exists(ps1);
}

// Release launchers carry their own repair script and tag. Even a missing bin
// directory or VERSION can be repaired without trusting the damaged copy.
static const void *repair_resource(int id, DWORD *size) {
    HRSRC resource = FindResourceW(NULL, MAKEINTRESOURCEW(id), RT_RCDATA);
    if (!resource || !(*size = SizeofResource(NULL, resource))) return NULL;
    HGLOBAL data = LoadResource(NULL, resource);
    return data ? LockResource(data) : NULL;
}

static int write_repair_script(wchar_t path[PATH_CAP], wchar_t version[128]) {
    DWORD size, written;
    const char *tag = repair_resource(103, &size);
    if (!tag || size >= 128 || !MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, tag, (int)size, version, 127))
        return 0;
    const void *script = repair_resource(102, &size);
    if (!script || !format_wide(path, PATH_CAP, L"%ls\\.odst-repair-%lu.ps1", g_cfg.here_dir, GetCurrentProcessId()))
        return 0;
    HANDLE file = CreateFileW(path, GENERIC_WRITE, 0, NULL, CREATE_NEW, FILE_ATTRIBUTE_TEMPORARY, NULL);
    if (file == INVALID_HANDLE_VALUE) return 0;
    int ok = WriteFile(file, script, size, &written, NULL) && written == size;
    CloseHandle(file);
    if (!ok) DeleteFileW(path);
    return ok;
}

// Whether this copy follows the beta.
static int follows_beta(void) {
    if (g_cfg.channel != CHANNEL_UNSET) return g_cfg.channel == CHANNEL_BETA;
    return wcsstr(g_cfg.local_version, L"-beta.") != NULL;
}

// What a look for a newer release found: its version and, in plain text, what its release notes say.
typedef struct {
    wchar_t version[64];
    wchar_t *notes;  // from malloc, or NULL
} UpdateFound;

// One line the updater printed while only looking (see update-windows.ps1). The notes arrive as base64.
static void update_check_said(const char *line, void *ctx) {
    UpdateFound *found = ctx;
    if (strncmp(line, "LATEST ", 7) == 0) {
        MultiByteToWideChar(CP_UTF8, 0, line + 7, -1, found->version, 63);
    } else if (strncmp(line, "NOTES ", 6) == 0 && !found->notes) {
        static const char digits[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
        const char *in = line + 6;
        char *bytes = malloc(strlen(in) * 3 / 4 + 4);
        size_t n = 0;
        unsigned acc = 0;
        int bits = 0;
        for (; bytes && *in; ++in) {
            const char *at = strchr(digits, *in);
            if (!at) continue;
            acc = (acc << 6) | (unsigned)(at - digits);
            bits += 6;
            if (bits >= 8) {
                bits -= 8;
                bytes[n++] = (char)((acc >> bits) & 0xFF);
            }
        }
        int wide = bytes && n ? MultiByteToWideChar(CP_UTF8, 0, bytes, (int)n, NULL, 0) : 0;
        if (wide > 0) found->notes = malloc(((size_t)wide + 1) * sizeof(wchar_t));
        if (found->notes) {
            MultiByteToWideChar(CP_UTF8, 0, bytes, (int)n, found->notes, wide);
            found->notes[wide] = 0;
        }
        free(bytes);
    }
}

// One line the updater printed while the window waits on it to download and install.
static void update_install_said(const char *line, void *ctx) {
    (void)ctx;
    if (strncmp(line, "LATEST ", 7) == 0) {
        g_ui.updating = UPDATE_DOWNLOADING;
        if (g_ui.hwnd) PostMessageW(g_ui.hwnd, WM_APP_LAYOUT, 0, 0);
    } else if (strncmp(line, "PROGRESS ", 9) == 0) {
        char *end = NULL;
        long pct = strtol(line + 9, &end, 10);
        wchar_t text[256] = {0};
        MultiByteToWideChar(CP_UTF8, 0, end && *end == ' ' ? end + 1 : "", -1, text, 255);
        ui_set_status(pct < 0 ? 0 : pct > 100 ? 100 : (int)pct, 0, NULL, text);
    } else if (strcmp(line, "INSTALLING") == 0) {
        g_ui.updating = UPDATE_INSTALLING;
        if (g_ui.hwnd) PostMessageW(g_ui.hwnd, WM_APP_LAYOUT, 0, 0);
    }
}

// Runs the updater script and waits until it is over. Returns the script's answer: 10 = a newer version
// was installed, 0 = nothing to do. With `report` the script tells more apart: 11 = the release list could
// not be read, 12 = a newer version exists but could not be installed, 13 = this copy is a test build,
// which is never updated, 14 = cancelled; and with `check_only` it installs nothing and answers 20 when a
// newer version is there to install. `said` is given each line the script prints. `cancel_event` names the
// event that asks the script to stop, or is NULL.
#define UPDATE_LINE_CAP (64 * 1024)
static int run_update_script(int force, int report, int check_only, const wchar_t *repair_script,
                             const wchar_t *version, const wchar_t *cancel_event,
                             void (*said)(const char *line, void *ctx), void *ctx) {
    int failed = report ? 11 : 0;
    wchar_t ps1[PATH_CAP];
    if (!repair_script && !updater_path(ps1)) return failed;

    wchar_t system_dir[PATH_CAP], powershell[PATH_CAP];
    UINT system_len = GetSystemDirectoryW(system_dir, PATH_CAP);
    if (!system_len || system_len >= PATH_CAP ||
        !join_path(powershell, PATH_CAP, system_dir, L"WindowsPowerShell\\v1.0\\powershell.exe")) return failed;

    wchar_t cmd[CMD_CAP];
    const wchar_t *argv[32];
    int n = 0;
    argv[n++] = powershell;
    argv[n++] = L"-NoProfile";
    argv[n++] = L"-NonInteractive";
    argv[n++] = L"-WindowStyle";
    argv[n++] = L"Hidden";
    argv[n++] = L"-ExecutionPolicy";
    argv[n++] = L"Bypass";
    argv[n++] = L"-File";
    argv[n++] = repair_script ? repair_script : ps1;
    argv[n++] = L"-InstallDir";
    argv[n++] = g_cfg.here_dir;
    argv[n++] = L"-CurrentVersion";
    argv[n++] = version;
    if (force) argv[n++] = L"-Force";
    if (report) argv[n++] = L"-Report";
    if (check_only) argv[n++] = L"-CheckOnly";
    if (report && !check_only && !repair_script && g_ui.upgrade_reloaded) {
        argv[n++] = L"-UpgradeReloaded";
        argv[n++] = L"-GameData";
        argv[n++] = g_cfg.data_dir;
        argv[n++] = L"-GameProfiles";
        argv[n++] = g_cfg.profiles_dir;
    }
    if (repair_script) argv[n++] = L"-Repair";
    if (follows_beta()) {
        argv[n++] = L"-Channel";
        argv[n++] = L"beta";
    }
    if (cancel_event) {
        argv[n++] = L"-CancelEvent";
        argv[n++] = cancel_event;
    }
    argv[n] = NULL;
    if (!build_command_line(cmd, CMD_CAP, argv)) return failed;

    // What the script prints comes back through a pipe, when someone is listening.
    HANDLE read_pipe = NULL, write_pipe = NULL;
    SECURITY_ATTRIBUTES sa = { sizeof(sa), NULL, TRUE };
    char *line = said ? malloc(UPDATE_LINE_CAP) : NULL;
    if (said) {
        if (!line || !CreatePipe(&read_pipe, &write_pipe, &sa, 0)) {
            free(line);
            return failed;
        }
        SetHandleInformation(read_pipe, HANDLE_FLAG_INHERIT, 0);
    }

    STARTUPINFOW si;
    ZeroMemory(&si, sizeof(si));
    si.cb = sizeof(si);
    si.dwFlags = STARTF_USESHOWWINDOW | (said ? STARTF_USESTDHANDLES : 0);
    si.wShowWindow = SW_HIDE;
    si.hStdOutput = write_pipe;
    si.hStdError = write_pipe;
    PROCESS_INFORMATION pi;
    ZeroMemory(&pi, sizeof(pi));
    BOOL started = CreateProcessW(powershell, cmd, NULL, NULL, said ? TRUE : FALSE, CREATE_NO_WINDOW, NULL,
                                  g_cfg.here_dir, &si, &pi);
    if (!started) {
        if (said) {
            CloseHandle(read_pipe);
            CloseHandle(write_pipe);
            free(line);
        }
        return failed;
    }
    if (said) {
        CloseHandle(write_pipe);
        char chunk[4096];
        size_t len = 0;
        DWORD got = 0;
        while (ReadFile(read_pipe, chunk, sizeof(chunk), &got, NULL) && got > 0) {
            for (DWORD i = 0; i < got; ++i) {
                if (chunk[i] == '\r') continue;
                if (chunk[i] == '\n') {
                    line[len] = 0;
                    said(line, ctx);
                    len = 0;
                } else if (len < UPDATE_LINE_CAP - 1) {
                    line[len++] = chunk[i];
                }
            }
        }
        CloseHandle(read_pipe);
        free(line);
    }
    // The script bounds the release check. Wait for any file replacement to finish.
    DWORD code = (DWORD)failed;
    if (WaitForSingleObject(pi.hProcess, INFINITE) == WAIT_OBJECT_0)
        GetExitCodeProcess(pi.hProcess, &code);
    CloseHandle(pi.hProcess);
    CloseHandle(pi.hThread);
    return (int)code;
}

// Starts the launcher that an update just installed, and ends this one. `extra` is added to the options
// this launcher was started with. Returns only if the new launcher could not be started.
static void relaunch_after_update(const wchar_t *extra) {
    wchar_t self[PATH_CAP];
    if (!join_path(self, PATH_CAP, g_cfg.here_dir, L"Halo3ODST.exe")) return;

    // Preserve quoting, relative paths, and every original CLI option.
    const wchar_t *original = GetCommandLineW();
    size_t chars = wcslen(original) + (extra ? wcslen(extra) + 1 : 0) + 1;
    wchar_t *relaunch = malloc(chars * sizeof(*relaunch));
    if (!relaunch) return;
    wcscpy(relaunch, original);
    if (extra) {
        wcscat(relaunch, L" ");
        wcscat(relaunch, extra);
    }
    STARTUPINFOW rsi;
    ZeroMemory(&rsi, sizeof(rsi));
    rsi.cb = sizeof(rsi);
    PROCESS_INFORMATION rpi;
    ZeroMemory(&rpi, sizeof(rpi));
    BOOL started = FALSE;
    if (SetEnvironmentVariableW(L"ODST_UPDATE_RELAUNCHED", L"1")) {
        started = CreateProcessW(self, relaunch, NULL, NULL, FALSE, 0, NULL, NULL, &rsi, &rpi);
        SetEnvironmentVariableW(L"ODST_UPDATE_RELAUNCHED", NULL);
    }
    free(relaunch);
    if (started) {
        CloseHandle(rpi.hProcess);
        CloseHandle(rpi.hThread);
        ExitProcess(0);
    }
}

// With the launcher's window about to open, a newer version is offered there ("Update available").
// Without the window it is installed quietly before the game starts.
static void maybe_auto_update(int window_will_open) {
    wchar_t relaunched[2];
    if (GetEnvironmentVariableW(L"ODST_UPDATE_RELAUNCHED", relaunched, 2) == 1 && relaunched[0] == L'1') {
        SetEnvironmentVariableW(L"ODST_UPDATE_RELAUNCHED", NULL);
        g_cfg.just_updated = 1;
        return;
    }
    if (g_cfg.do_update < 0) return;
    wchar_t env_buf[32] = {0};
    if (g_cfg.do_update == 0 && GetEnvironmentVariableW(L"ODST_NO_UPDATE", env_buf, 32) > 0 && wcscmp(env_buf, L"1") == 0) {
        return;
    }
    if (g_cfg.headless && g_cfg.do_update == 0) return;
    if (window_will_open && g_cfg.do_update == 0) {
        g_cfg.offer_update = 1;
        return;
    }
    if (run_update_script(g_cfg.do_update > 0, 0, 0, NULL, g_cfg.local_version, NULL, NULL, NULL) == 10)
        relaunch_after_update(NULL);
}

#include "launcher_windows_ui.h"

static int launch_game_once(int managed_abi) {
    ensure_dir_recursive(g_cfg.data_dir);

    set_graphics_environment();
    SetEnvironmentVariableW(L"ODST_MANAGED_SHADER_ABI", !managed_abi || g_cfg.requested_abi ? NULL :
                            managed_abi == XE_ABI_VERSION_BINDLESS ? L"6" : L"5");
    wchar_t wprof[64] = {0};
    MultiByteToWideChar(CP_UTF8, 0, g_cfg.profile_name, -1, wprof, 63);
    SetEnvironmentVariableW(L"ODST_PROFILE_NAME", NULL);
    SetEnvironmentVariableW(L"ODST_STARTUP_PROFILE", wprof);
    if (g_cfg.profile_name[0] && !gamertag_ieq(g_cfg.profile_name, "Player 1")) {
        SetEnvironmentVariableW(L"ODST_GAMERTAG", wprof);
    } else if (!g_cfg.profile_from_cli) {
        SetEnvironmentVariableW(L"ODST_GAMERTAG", NULL);
    }

    wchar_t tmp[64];
    if (GetEnvironmentVariableW(L"PORT_STUB_CONTINUE", tmp, 64) == 0)
        SetEnvironmentVariableW(L"PORT_STUB_CONTINUE", L"1");
    wchar_t game_exe[PATH_CAP];
    join_path(game_exe, PATH_CAP, g_cfg.bin_dir, L"halo3-odst.exe");
    if (!file_exists(game_exe)) {
        launcher_error(L"bin\\halo3-odst.exe was not found next to Halo3ODST.exe.", L"Halo 3: ODST - Missing Binary");
        return 1;
    }

    if (!g_ui.prewarming) {
        start_prewarm();
        HANDLE events[] = {g_ui.worker_thread, g_ui.prewarm_progress};
        if (g_ui.worker_thread && g_ui.prewarm_progress && !g_cfg.headless && !direct_play &&
            WaitForMultipleObjects(2, events, FALSE, INFINITE) == WAIT_OBJECT_0 + 1)
            run_setup_gui(GetModuleHandleW(NULL), 0);
        if (g_ui.worker_thread) {
            WaitForSingleObject(g_ui.worker_thread, INFINITE);
            CloseHandle(g_ui.worker_thread);
            g_ui.worker_thread = NULL;
        }
    }
    if (g_ui.prewarm_progress) CloseHandle(g_ui.prewarm_progress);
    if (g_ui.cancel_requested) return 0;
    SetEnvironmentVariableW(L"ODST_PREWARM_ONLY", NULL);

    wchar_t cmd[CMD_CAP];
    const wchar_t *argv[] = { game_exe, NULL };
    if (!build_command_line(cmd, CMD_CAP, argv)) return 1;

    STARTUPINFOW si;
    ZeroMemory(&si, sizeof(si));
    si.cb = sizeof(si);
    HANDLE log_file = INVALID_HANDLE_VALUE;
    DWORD flags = 0;

    if (!g_cfg.headless) {
        wchar_t log_path[PATH_CAP];
        join_path(log_path, PATH_CAP, g_cfg.data_dir, L"halo3-odst.log");
        // The last five sessions' logs are kept, newest first, as halo3-odst.1.log to halo3-odst.5.log, so a
        // player can still send the log of a game that went wrong after playing again.
        for (int i = 5; i >= 1; --i) {
            wchar_t from[PATH_CAP], to[PATH_CAP], name[32];
            format_wide(name, 32, L"halo3-odst.%d.log", i);
            if (!join_path(to, PATH_CAP, g_cfg.data_dir, name)) continue;
            if (i == 1) {
                wcscpy(from, log_path);
            } else {
                format_wide(name, 32, L"halo3-odst.%d.log", i - 1);
                if (!join_path(from, PATH_CAP, g_cfg.data_dir, name)) continue;
            }
            if (from[0] && file_exists(from)) MoveFileExW(from, to, MOVEFILE_REPLACE_EXISTING);
        }
        SECURITY_ATTRIBUTES sa = { sizeof(sa), NULL, TRUE };
        log_file = CreateFileW(log_path, GENERIC_WRITE, FILE_SHARE_READ | FILE_SHARE_WRITE, &sa,
                               CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL);
        if (log_file != INVALID_HANDLE_VALUE) {
            // No STARTF_USESHOWWINDOW: Windows would apply its wShowWindow to the game's first ShowWindow call
            // and hide the game window. CREATE_NO_WINDOW alone keeps a console from appearing.
            si.dwFlags = STARTF_USESTDHANDLES;
            si.hStdOutput = log_file;
            si.hStdError = log_file;
            si.hStdInput = GetStdHandle(STD_INPUT_HANDLE);
        }
        flags = CREATE_NO_WINDOW;
    }

    ULONGLONG t0 = GetTickCount64();
    PROCESS_INFORMATION pi;
    ZeroMemory(&pi, sizeof(pi));
    if (!CreateProcessW(game_exe, cmd, NULL, NULL, (log_file != INVALID_HANDLE_VALUE),
                        flags, NULL, g_cfg.here_dir, &si, &pi)) {
        DWORD err = GetLastError();
        if (log_file != INVALID_HANDLE_VALUE) CloseHandle(log_file);
        wchar_t msg[512];
        format_wide(msg, 512, L"Failed to start Halo 3: ODST (Windows error %lu).", err);
        launcher_error(msg, L"Halo 3: ODST - Launch Failed");
        return 1;
    }

    WaitForSingleObject(pi.hProcess, INFINITE);
    DWORD exit_code = 0;
    GetExitCodeProcess(pi.hProcess, &exit_code);
    CloseHandle(pi.hProcess);
    CloseHandle(pi.hThread);
    if (log_file != INVALID_HANDLE_VALUE) CloseHandle(log_file);

    ULONGLONG elapsed = GetTickCount64() - t0;
    if (odst_shader_retry((int)exit_code, managed_abi, g_cfg.requested_abi)) return (int)exit_code;
    if (!g_cfg.headless && exit_code != 0 && elapsed < 5000) {
        wchar_t msg[PATH_CAP + 256];
        format_wide(msg, PATH_CAP + 256,
                   L"Halo 3: ODST exited immediately (code %lu).\n\n"
                   L"If this is your first launch, ensure your GPU drivers support Vulkan 1.3.\n\n"
                   L"Log file:\n%ls\\halo3-odst.log",
                   exit_code, g_cfg.data_dir);
        launcher_error(msg, L"Halo 3: ODST - Launch Error");
    }
    return (int)exit_code;
}

static int launch_game(void) {
    int abi = g_cfg.custom_shader_pack || (!g_cfg.original_shaders && bundled_performance_pack(NULL, 0)) ?
              0 : shader_pack_abi(g_cfg.shader_pack);
    int code = launch_game_once(abi);
    int target = odst_shader_retry(code, abi, g_cfg.requested_abi);
    if (!target) return code;

    // Reuse staged setup and retry exactly once. Keep custom packs and disc data intact.
    g_cfg.requested_abi = target;
    g_cfg.rebuild_shaders = 1;
    g_cfg.jobs = 1;
    g_cfg.iso_path[0] = 0;
    g_ui.cancel_requested = 0;
    fprintf(stderr, "ODST: preparing compatible shaders (ABI %d)...\n", target);
    g_ui.hwnd = NULL;
    if (setup_worker_proc(NULL)) {
        if (!g_cfg.headless) launcher_error(g_ui.detail_text, g_ui.stage_text);
        return 1;
    }
    return launch_game_once(target);
}


static int portable_folder(const wchar_t *folder) {
    static const wchar_t *const markers[] = { L"portable.txt", L"halo3_odst.ini" };
    wchar_t path[PATH_CAP], h100[PATH_CAP];
    for (size_t i = 0; i < sizeof(markers) / sizeof(markers[0]); ++i)
        if (join_path(path, PATH_CAP, folder, markers[i]) && file_exists(path)) return 1;
    return join_path(path, PATH_CAP, folder, L"maps\\mainmenu.map") && file_exists(path) &&
           join_path(h100, PATH_CAP, folder, L"maps\\h100.map") && file_exists(h100);
}

static DWORD user_data_directory(wchar_t path[PATH_CAP]) {
    DWORD len = GetEnvironmentVariableW(L"LOCALAPPDATA", path, PATH_CAP);
    return len ? len : GetEnvironmentVariableW(L"APPDATA", path, PATH_CAP);
}

static int init_defaults(void) {
    ZeroMemory(&g_cfg, sizeof(g_cfg));
    wchar_t self[PATH_CAP];
    DWORD len = GetModuleFileNameW(NULL, self, PATH_CAP);
    if (!len || len >= PATH_CAP) return 0;
    parent_dir(self, g_cfg.here_dir, PATH_CAP);
    if (!join_path(g_cfg.bin_dir, PATH_CAP, g_cfg.here_dir, L"bin")) return 0;

    wchar_t f[PATH_CAP];
    join_path(f, PATH_CAP, g_cfg.here_dir, L"VERSION");
    read_small_text_file(f, g_cfg.local_version, 128);
    if (!g_cfg.local_version[0]) wcscpy(g_cfg.local_version, L"unknown");

    join_path(f, PATH_CAP, g_cfg.here_dir, L"SHADER_ABI");
    read_small_text_file(f, g_cfg.shader_abi, 64);

    g_cfg.portable_mode = portable_folder(g_cfg.here_dir);

    len = GetEnvironmentVariableW(L"RECOMPLAUNCHER_DATA", g_cfg.data_dir, PATH_CAP);
    if (!len) len = GetEnvironmentVariableW(L"ODST_DATA", g_cfg.data_dir, PATH_CAP);
    if (len >= PATH_CAP) return 0;
    g_cfg.data_scoped = len != 0 || g_cfg.portable_mode;
    if (!len) {
        wchar_t local_app[PATH_CAP];
        len = g_cfg.portable_mode ? 0 : user_data_directory(local_app);
        const wchar_t *fallback = g_cfg.portable_mode ? g_cfg.here_dir : g_cfg.bin_dir;
        if (len >= PATH_CAP ||
            !join_path(g_cfg.data_dir, PATH_CAP, len ? local_app : fallback, len ? L"halo3-odst" : L"userdata"))
            return 0;
    }

    if (GetEnvironmentVariableW(L"ODST_DISC", g_cfg.disc_path, PATH_CAP) >= PATH_CAP) return 0;
    len = GetEnvironmentVariableW(L"ODST_SHADER_PACK", g_cfg.shader_pack, PATH_CAP);
    if (len >= PATH_CAP) return 0;
    g_cfg.custom_shader_pack = len != 0;

    wchar_t win_env[16] = {0};
    if (GetEnvironmentVariableW(L"ODST_WINDOW", win_env, 16) > 0 && wcscmp(win_env, L"0") == 0) {
        g_cfg.headless = 1;
    }

    SYSTEM_INFO si;
    GetSystemInfo(&si);
    g_cfg.jobs = (int)(si.dwNumberOfProcessors ? si.dwNumberOfProcessors : 8);
    return 1;
}

static int parse_args(int argc, wchar_t **argv) {
    for (int i = 1; i < argc; ++i) {
        const wchar_t *a = argv[i];
        const wchar_t *v = (i + 1 < argc) ? argv[i + 1] : NULL;
        if (_wcsicmp(a, L"--help") == 0 || _wcsicmp(a, L"-h") == 0) {
            print_help();
            return 100;
        } else if (_wcsicmp(a, L"--version") == 0) {
            print_version();
            return 100;
        } else if (_wcsicmp(a, L"--prepare") == 0) {
            prepare_only = 1;
        } else if (_wcsicmp(a, L"--play") == 0) {
            direct_play = 1;
        } else if (_wcsicmp(a, L"--setup") == 0) {
            g_cfg.force_setup = 1;
        } else if (_wcsicmp(a, L"--iso") == 0 && v) {
            if (!absolute_path(g_cfg.iso_path, v)) goto path_error;
            i++;
        } else if (_wcsicmp(a, L"--disc") == 0 && v) {
            if (!absolute_path(g_cfg.disc_path, v)) goto path_error;
            i++;
        } else if (_wcsicmp(a, L"--data") == 0 && v) {
            if (!absolute_path(g_cfg.data_dir, v)) goto path_error;
            g_cfg.data_scoped = 1;
            i++;
#ifndef ODST_RELEASE_BUILD
        } else if (_wcsicmp(a, L"--shader-pack") == 0 && v) {
            if (!absolute_path(g_cfg.shader_pack, v)) goto path_error;
            g_cfg.custom_shader_pack = 1;
            i++;
#endif
        } else if (_wcsicmp(a, L"--dlc") == 0 && v) {
            if (!SetEnvironmentVariableW(L"ODST_DLC", v)) goto path_error;
            i++;
        } else if (_wcsicmp(a, L"--config") == 0 && v) {
            if (!SetEnvironmentVariableW(L"ODST_CONFIG", v)) goto path_error;
            i++;
        } else if (_wcsicmp(a, L"--res") == 0 && v) { SetEnvironmentVariableW(L"ODST_RES", v); i++;
        } else if (_wcsicmp(a, L"--window-mode") == 0 && v) { SetEnvironmentVariableW(L"ODST_WINDOW_MODE", v); i++;
        } else if (_wcsicmp(a, L"--renderer") == 0 && v) { SetEnvironmentVariableW(L"ODST_RENDERER", v); i++;
#ifndef ODST_RELEASE_BUILD
        } else if (_wcsicmp(a, L"--scale") == 0 && v) { SetEnvironmentVariableW(L"ODST_RES_SCALE", v); i++;
#endif
        } else if (_wcsicmp(a, L"--fps") == 0 && v) { SetEnvironmentVariableW(L"ODST_FPS", v); i++;
#ifndef ODST_RELEASE_BUILD
        } else if (_wcsicmp(a, L"--interpolate") == 0 && v) { SetEnvironmentVariableW(L"ODST_INTERPOLATE", v); i++;
        } else if (_wcsicmp(a, L"--no-interpolate") == 0) { SetEnvironmentVariableW(L"ODST_INTERPOLATE", L"0");
#endif
        } else if (_wcsicmp(a, L"--vsync") == 0 && v) { SetEnvironmentVariableW(L"ODST_VSYNC", v); i++;
#ifndef ODST_RELEASE_BUILD
        } else if (_wcsicmp(a, L"--gamma") == 0 && v) { SetEnvironmentVariableW(L"ODST_DISPLAY_GAMMA", v); i++;
        } else if (_wcsicmp(a, L"--gpu") == 0 && v) { SetEnvironmentVariableW(L"ODST_VULKAN_DEVICE", v); i++;
#endif
        } else if (_wcsicmp(a, L"--hd-text") == 0 && v) {
#ifndef ODST_RELEASE_BUILD
            if (_wcsicmp(v, L"sdf") == 0) {
                SetEnvironmentVariableW(L"ODST_GUIDE_HD_TEXT", L"sdf");
            } else
#endif
            {
                SetEnvironmentVariableW(L"ODST_HD_TEXT", v);
                SetEnvironmentVariableW(L"ODST_GUIDE_HD_TEXT", v);
            }
            i++;
#ifndef ODST_RELEASE_BUILD
        } else if (_wcsicmp(a, L"--raw-mouse") == 0) { SetEnvironmentVariableW(L"ODST_RAW_MOUSE", L"1");
        } else if (_wcsicmp(a, L"--mouse-capture") == 0) { SetEnvironmentVariableW(L"ODST_MOUSE_CAPTURE", L"1");
#endif
        } else if (_wcsicmp(a, L"--mouse-sens") == 0 && v) { SetEnvironmentVariableW(L"ODST_MOUSE_SENS", v); i++;
#ifndef ODST_RELEASE_BUILD
        } else if (_wcsicmp(a, L"--players") == 0 && v) { SetEnvironmentVariableW(L"ODST_LOCAL_PLAYERS", v); i++;
        } else if (_wcsicmp(a, L"--guests") == 0 && v) { SetEnvironmentVariableW(L"ODST_LOCAL_GUESTS", v); i++;
        } else if (_wcsicmp(a, L"--coop-4p") == 0) { SetEnvironmentVariableW(L"ODST_COOP_4P", L"1");
#endif
        } else if ((_wcsicmp(a, L"--gamertag") == 0 || _wcsicmp(a, L"--profile") == 0) && v) {
            SetEnvironmentVariableW(L"ODST_PROFILE_NAME", v);
            SetEnvironmentVariableW(L"ODST_GAMERTAG", v);
            WideCharToMultiByte(CP_UTF8, 0, v, -1, g_cfg.profile_name, sizeof(g_cfg.profile_name), NULL, NULL);
            g_cfg.profile_from_cli = 1;
            i++;
#ifndef ODST_RELEASE_BUILD
        } else if (_wcsicmp(a, L"--guide") == 0 && v) { SetEnvironmentVariableW(L"ODST_GUIDE", v); i++;
        } else if (_wcsicmp(a, L"--guide-render") == 0 && v) { SetEnvironmentVariableW(L"ODST_GUIDE_RENDER", v); i++;
        } else if (_wcsicmp(a, L"--audio-backend") == 0 && v) { SetEnvironmentVariableW(L"ODST_AUDIO_BACKEND", v); i++;
        } else if (_wcsicmp(a, L"--audio-channels") == 0 && v) { SetEnvironmentVariableW(L"ODST_AUDIO_CHANNELS", v); i++;
        } else if (_wcsicmp(a, L"--no-audio") == 0) { SetEnvironmentVariableW(L"ODST_NO_AUDIO", L"1");
#endif
        } else if (_wcsicmp(a, L"--voice") == 0) { SetEnvironmentVariableW(L"ODST_VOICE", L"1");
        } else if (_wcsicmp(a, L"--no-voice") == 0) { SetEnvironmentVariableW(L"ODST_VOICE", L"0");
#ifndef ODST_RELEASE_BUILD
        } else if (_wcsicmp(a, L"--lan") == 0) { SetEnvironmentVariableW(L"ODST_LAN", L"1");
        } else if (_wcsicmp(a, L"--lan-port") == 0 && v) { SetEnvironmentVariableW(L"ODST_LAN_PORT", v); i++;
        } else if (_wcsicmp(a, L"--lan-addr") == 0 && v) { SetEnvironmentVariableW(L"ODST_LAN_ADDRESS", v); i++;
        } else if (_wcsicmp(a, L"--lan-slots") == 0 && v) { SetEnvironmentVariableW(L"ODST_LAN_SLOTS", v); i++;
        } else if (_wcsicmp(a, L"--lan-peer") == 0 && v) { SetEnvironmentVariableW(L"ODST_LAN_PEER", v); i++;
#endif
        } else if (_wcsicmp(a, L"--live") == 0 && v) { SetEnvironmentVariableW(L"ODST_LIVE_SERVER", v); i++;
#ifndef ODST_RELEASE_BUILD
        } else if (_wcsicmp(a, L"--live-account") == 0 && v) { SetEnvironmentVariableW(L"ODST_LIVE_ACCOUNT", v); i++;
        } else if (_wcsicmp(a, L"--map") == 0 && v) { SetEnvironmentVariableW(L"ODST_PROBE_MAP", v); i++;
        } else if (_wcsicmp(a, L"--frame-stats") == 0 && v) { SetEnvironmentVariableW(L"ODST_FRAME_STATS", v); i++;
#endif
        } else if (_wcsicmp(a, L"--reextract") == 0) { g_cfg.reextract = 1;
        } else if (_wcsicmp(a, L"--original-shaders") == 0) { g_cfg.original_shaders = 1; g_cfg.original_shaders_from_cli = 1;
        } else if (_wcsicmp(a, L"--rebuild-shaders") == 0) { g_cfg.original_shaders = 1; g_cfg.original_shaders_from_cli = 1; g_cfg.rebuild_shaders = 1;
        } else if (_wcsicmp(a, L"--update") == 0) { g_cfg.do_update = 1;
        } else if (_wcsicmp(a, L"--no-update") == 0) { g_cfg.do_update = -1;
        } else if ((_wcsicmp(a, L"-j") == 0 || _wcsicmp(a, L"--jobs") == 0) && v) {
            int j = _wtoi(v);
            if (j > 0) g_cfg.jobs = j;
            i++;
        } else if (a[0] != L'-') {
            if (dir_exists(a)) {
                if (!absolute_path(g_cfg.disc_path, a)) goto path_error;
            } else if (file_exists(a)) {
                if (!absolute_path(g_cfg.iso_path, a)) goto path_error;
            } else {
                wchar_t msg[PATH_CAP + 64];
                format_wide(msg, PATH_CAP + 64, L"Path not found:\n%ls", a);
                launcher_error(msg, L"Halo 3: ODST - Path Not Found");
                return 1;
            }
        }
    }

    if (!absolute_path(g_cfg.data_dir, g_cfg.data_dir) ||
        (g_cfg.disc_path[0] && !absolute_path(g_cfg.disc_path, g_cfg.disc_path)))
        goto path_error;
    if (!game_path_supported(g_cfg.data_dir, sizeof("\\shaders\\odst_shaders.abi6.pack") - 1))
        goto game_path_error;
    if (prepare_only || direct_play) g_cfg.custom_shader_pack = 0;
    if (g_cfg.custom_shader_pack) {
        if (!absolute_path(g_cfg.shader_pack, g_cfg.shader_pack)) goto path_error;
        if (!game_path_supported(g_cfg.shader_pack, 0)) goto game_path_error;
    } else if (!join_path(g_cfg.shader_pack, PATH_CAP, g_cfg.data_dir, L"shaders\\odst_shaders.pack")) {
        goto path_error;
    }
    if ((g_cfg.portable_mode || GetEnvironmentVariableW(L"RECOMPLAUNCHER_DATA", NULL, 0)) &&
        GetEnvironmentVariableW(L"ODST_CONFIG", NULL, 0) == 0) {
        wchar_t portable_cfg[PATH_CAP];
        const wchar_t *cfg_root = GetEnvironmentVariableW(L"RECOMPLAUNCHER_DATA", NULL, 0) ? g_cfg.data_dir : g_cfg.here_dir;
        if (!join_path(portable_cfg, PATH_CAP, cfg_root, L"halo3_odst.ini") ||
            !SetEnvironmentVariableW(L"ODST_CONFIG", portable_cfg))
            goto path_error;
    }
    const wchar_t *relative_vars[] = { L"ODST_DLC", L"ODST_CONFIG", L"ODST_PROFILES" };
    for (size_t i = 0; i < sizeof(relative_vars) / sizeof(relative_vars[0]); ++i) {
        wchar_t path[PATH_CAP];
        DWORD len = GetEnvironmentVariableW(relative_vars[i], path, PATH_CAP);
        if (len >= PATH_CAP) goto path_error;
        if (len && !(i == 1 && wcscmp(path, L"0") == 0) &&
            (!absolute_path(path, path) || !SetEnvironmentVariableW(relative_vars[i], path)))
            goto path_error;
    }
    DWORD profile_len = GetEnvironmentVariableW(L"ODST_PROFILES", g_cfg.profiles_dir, PATH_CAP);
    if (profile_len >= PATH_CAP) goto path_error;
    if (!profile_len) {
        wchar_t local_app[PATH_CAP];
        DWORD len = g_cfg.data_scoped ? 0 : user_data_directory(local_app);
        if (len >= PATH_CAP ||
            !join_path(g_cfg.profiles_dir, PATH_CAP, len ? local_app : g_cfg.data_dir, len ? L"halo-profiles" : L"profiles"))
            goto path_error;
    }
    return 0;

path_error:
    launcher_error(L"An ODST path could not be resolved within the launcher’s path limit.", L"Halo 3: ODST - Path Error");
    return 1;

game_path_error:
    launcher_error(L"The game data or shader pack path is too long or uses characters outside the Windows system code page.",
                   L"Halo 3: ODST - Path Error");
    return 1;
}

#define RELOADED_ODST
#include "launcher_reloaded.h"

int WINAPI WinMain(HINSTANCE hInst, HINSTANCE hPrev, LPSTR lpCmdLine, int nCmdShow) {
    (void)hPrev; (void)lpCmdLine; (void)nCmdShow;

    int argc = 0;
    LPWSTR *argv = CommandLineToArgvW(GetCommandLineW(), &argc);
    // Easy Setup passes the mode first. Initialization errors must be windowless too.
    prepare_only = argc > 1 && _wcsicmp(argv[1], L"--prepare") == 0;
    int reloaded = argc == 1 && !(GetAsyncKeyState(VK_SHIFT) & 0x8000) ? reloaded_default_play() : 0;
    if (reloaded < 0) {
        LocalFree(argv);
        launcher_error(L"Open Halo Reloaded to select a profile and finish setting up Halo 3: ODST.", L"Halo Reloaded");
        return 78;
    }
    reloaded_play = reloaded;
    direct_play = reloaded_play || (argc > 1 && _wcsicmp(argv[1], L"--play") == 0);
    if (!init_defaults()) {
        if (argv) LocalFree(argv);
        launcher_error(L"The installation path or an ODST environment path is too long.", L"Halo 3: ODST - Path Error");
        return 1;
    }

    int pr = parse_args(argc, argv);
    if (argv) LocalFree(argv);
    if (pr == 100) return 0;
    if (pr != 0) return pr;

    InitializeCriticalSection(&g_ui.lock);
    load_launcher_prefs();
    if (prepare_only) {
        DWORD rc = setup_worker_proc(NULL);
        DeleteCriticalSection(&g_ui.lock);
        return (int)rc;
    }
    if (direct_play) {
        wchar_t reason[256];
        if (!prepared_version_current()) wcscpy(reason, L"Run Easy Setup to prepare Halo 3: ODST.");
        else if (check_setup_ready(reason, 256)) return launch_game();
        if (reloaded_play)
            wcscpy(reason, L"Open Halo Reloaded to finish setup or repair Halo 3: ODST.");
        launcher_error(reason, L"Halo 3: ODST Setup Required");
        return 78;
    }

    // Hold Shift on launch to reopen launcher even when "Skip launcher" is checked
    if (!g_cfg.headless && ((GetAsyncKeyState(VK_SHIFT) & 0x8000) != 0 || !game_binary_present())) {
        g_cfg.force_setup = 1;
    }

    int ready = check_setup_ready(NULL, 0);
    int window_will_open = !g_cfg.headless && (!ready || g_cfg.force_setup || !g_cfg.skip_launcher);

    maybe_auto_update(window_will_open);

    if (g_cfg.headless) {
        if (!ready) {
            DWORD rc = setup_worker_proc(NULL);
            if (rc != 0) return (int)rc;
        }
        return launch_game();
    }

    if (window_will_open) {
        // Auto-start setup if we already have an ISO or valid disc
        int auto_start = game_binary_present() && !ready && (g_cfg.iso_path[0] || select_setup_disc());
        if (!run_setup_gui(hInst, auto_start)) {
            return 0;
        }
        if (!check_setup_ready(NULL, 0)) {
            return 1;
        }
    }

    return launch_game();
}
