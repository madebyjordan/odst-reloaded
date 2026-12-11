// Shared by the two setup workers. Only an explicit repair reads entire maps.
// Never write to a selected disc folder or treat a custom shader pack as managed.
enum { REPAIR_NONE, REPAIR_SCAN, REPAIR_DISC };
static int repair_request;
static int repair_program_restored;

#ifdef _WIN32
#define setup_open _wfopen
#else
#define setup_open fopen
#endif

static void begin_repair(int mode) {
    repair_mode = mode;
    if (mode == REPAIR_NONE) repair_program_restored = 0;
    repair_request = REPAIR_NONE;
    g_cfg.iso_path[0] = 0;
    g_cfg.reextract = 0;
}

static void repair_complete(int changed) {
    if (changed || repair_program_restored)
        ui_set_status(100, 0, SETUP_TEXT("Repair complete"), SETUP_TEXT("Game files repaired. Ready to play."));
    else
        ui_set_status(100, 0, SETUP_TEXT("Check complete"), SETUP_TEXT("Game files verified. No repairs needed."));
}

// Recover an interrupted directory swap while holding the setup lock.
static int repair_recover_disc(const setup_char *disc) {
    setup_char backup[PATH_CAP];
    if (!join_path(backup, PATH_CAP, g_cfg.data_dir, SETUP_TEXT("disc.bak"))) return 0;
    return dir_exists(disc) || !dir_exists(backup) || move_setup_path(backup, disc);
}

static int repair_has_data(const setup_char *path, const char *signature) {
    unsigned char bytes[4];
    FILE *f = setup_open(path, SETUP_TEXT("rb"));
    if (!f) return 0;
    int ok = fread(bytes, 1, sizeof(bytes), f) == sizeof(bytes) &&
             (!signature || memcmp(bytes, signature, sizeof(bytes)) == 0);
    fclose(f);
    return ok;
}

// Same checksum as cache_files_windows_realtime_checksum. The cached checksum at
// 0x2c4 and payload words are both big endian, so compare them in file order.
static int repair_map_valid(const setup_char *path) {
    FILE *f = setup_open(path, SETUP_TEXT("rb"));
    if (!f) return 0;
    unsigned char header[0x3000];
    int ok = 0;
    if (fread(header, 1, sizeof(header), f) != sizeof(header) ||
        memcmp(header, "head\0\0\0\x0b", 8) || memcmp(header + 0x2ffc, "foot", 4)) goto done;
    uint32_t length = ((uint32_t)header[8] << 24) | (header[9] << 16) | (header[10] << 8) | header[11];
    if (length <= sizeof(header) || length % 4) goto done;
    uint32_t expected, sum = 0, words[16384];
    memcpy(&expected, header + 0x2c4, sizeof(expected));
    for (size_t left = length - sizeof(header); left;) {
        size_t n = left < sizeof(words) ? left : sizeof(words);
        if (setup_cancelled() || fread(words, 1, n, f) != n) goto done;
        for (size_t i = 0; i < n / sizeof(*words); ++i) sum ^= words[i];
        left -= n;
    }
    ok = sum == expected && fgetc(f) == EOF && !ferror(f);
done:
    fclose(f);
    return ok;
}

// The Campaign Disc 1 maps also supply the Firefight arenas. No Mythic disc is needed.
static int repair_check_disc(const setup_char *disc, int extracted) {
    static const char *const names[] = {
        "mainmenu", "shared", "campaign", "c100", "c200", "h100", "l200", "l300",
        "sc100", "sc110", "sc120", "sc130", "sc140", "sc150"
    };
    setup_char path[PATH_CAP], name[64];
    if (!join_path(path, PATH_CAP, disc, SETUP_TEXT("default.xex")) || !repair_has_data(path, "XEX2") ||
        !join_path(path, PATH_CAP, disc, SETUP_TEXT("maps/fonts/font_package.bin")) || !repair_has_data(path, NULL) ||
        !join_path(path, PATH_CAP, disc, SETUP_TEXT("maps/info/halo3.campaign")) || !repair_has_data(path, NULL))
        return 0;

    int start = extracted ? 55 : 0;
    int count = sizeof(names) / sizeof(*names);
    for (int i = 0; i < count; ++i) {
#ifdef _WIN32
        format_wide(name, 64, L"maps/%hs.map", names[i]);
#else
        snprintf(name, 64, "maps/%s.map", names[i]);
#endif
        ui_set_status(start + (60 - start) * i / count, 0, SETUP_TEXT("Checking game files"), name);
        if (!join_path(path, PATH_CAP, disc, name) || !repair_map_valid(path)) return 0;
        if (!strcmp(names[i], "shared") || !strcmp(names[i], "campaign")) continue;
#ifdef _WIN32
        format_wide(name, 64, L"maps/info/%hs.mapinfo", names[i]);
#else
        snprintf(name, 64, "maps/info/%s.mapinfo", names[i]);
#endif
        if (!join_path(path, PATH_CAP, disc, name) || !repair_has_data(path, NULL)) return 0;
    }
    return 1;
}

// Fingerprint the complete generated files, including the shader blobs beyond
// the table CRC. Older installs establish a baseline by rebuilding once.
static int repair_hash(const setup_char *path, uint64_t *hash) {
    FILE *f = setup_open(path, SETUP_TEXT("rb"));
    if (!f) return 0;
    uint64_t h = UINT64_C(14695981039346656037);
    unsigned char bytes[32768];
    size_t n;
    while (!setup_cancelled() && (n = fread(bytes, 1, sizeof(bytes), f)) != 0) {
        for (size_t i = 0; i < n; ++i) h = (h ^ bytes[i]) * UINT64_C(1099511628211);
    }
    int ok = feof(f) && !ferror(f);
    fclose(f);
    *hash = h;
    return ok;
}

static int repair_fingerprints(const setup_char *pe, const setup_char *pack, SetupFile *output) {
    setup_char path[PATH_CAP];
    // Bundled performance shaders belong to the application. Only hash a launcher-generated shader pack.
    uint64_t hashes[2] = {0}, saved[2];
    if (!repair_hash(pe, &hashes[0]) || (pack && !repair_hash(pack, &hashes[1]))) return 0;
    if (output) {
        if (!prepare_setup_file(output, g_cfg.data_dir, SETUP_TEXT("setup.hashes"))) return 0;
        FILE *f = setup_open(output->tmp, SETUP_TEXT("wb"));
        if (!f) return 0;
        int ok = fwrite(hashes, 1, sizeof(hashes), f) == sizeof(hashes);
        return fclose(f) == 0 && ok;
    }
    if (!join_path(path, PATH_CAP, g_cfg.data_dir, SETUP_TEXT("setup.hashes"))) return 0;
    FILE *f = setup_open(path, SETUP_TEXT("rb"));
    if (!f) return 0;
    int ok = fread(saved, 1, sizeof(saved), f) == sizeof(saved) && saved[0] == hashes[0] &&
             (!pack || saved[1] == hashes[1]);
    fclose(f);
    return ok;
}

static void repair_media_error(void) {
    if (repair_mode == REPAIR_SCAN) repair_request = REPAIR_DISC;
    ui_set_status(0, 1, SETUP_TEXT("Missing or damaged game files"),
                  SETUP_TEXT("Choose your Halo 3: ODST Disc 1 ISO to restore the game files."));
}
