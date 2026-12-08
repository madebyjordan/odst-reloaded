// Windowless setup helper shared by the Linux and Windows ODST launchers when
// driven by RecompLauncher (`--prepare` / `--play`).
#ifdef _WIN32
typedef wchar_t setup_char;
#define SETUP_TEXT(s) L##s
#define setup_cmp wcscmp
#else
typedef char setup_char;
#define SETUP_TEXT(s) s
#define setup_cmp strcmp
#endif

// Bump when the prepare outputs change independently of the shader ABI.
#define SETUP_VERSION SETUP_TEXT("1")

static int prepared_version_current(void) {
    setup_char path[PATH_CAP], version[16];
    if (!join_path(path, PATH_CAP, g_cfg.data_dir, SETUP_TEXT("setup.ready"))) return 0;
    read_small_text_file(path, version, 16);
    return setup_cmp(version, SETUP_VERSION) == 0;
}
