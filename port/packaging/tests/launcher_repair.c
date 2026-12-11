// Build with the same flags as launcher_linux.c. No retail data or display needed.
#define main launcher_main
#include "../launcher_linux.c"
#undef main
#include <assert.h>

int main(int argc, char **argv) {
    char temp[] = "/tmp/odst-repair-XXXXXX";
    assert(mkdtemp(temp) && chdir(temp) == 0);
    assert(pthread_mutex_init(&g_ui.lock, NULL) == 0);
    g_ui.wake_pipe[0] = g_ui.wake_pipe[1] = -1;
    strcpy(g_cfg.data_dir, temp);
    assert(unsetenv("ODST_DLC") == 0);
    begin_repair(REPAIR_SCAN);

    if (argc == 2) assert(repair_check_disc(argv[1], 0));

    // A synthetic cache header and one payload word.
    unsigned char bytes[0x3004] = {0};
    memcpy(bytes, "head\0\0\0\x0b\0\0\x30\x04", 12);
    memcpy(bytes + 0x2ffc, "foot", 4);
    bytes[0x2c4] = bytes[0x3000] = 7;
    FILE *f = fopen("map-test", "wb");
    assert(f && fwrite(bytes, 1, sizeof(bytes), f) == sizeof(bytes) && !fclose(f));
    assert(repair_map_valid("map-test"));
    g_ui.cancel_requested = 1;
    assert(!repair_map_valid("map-test"));
    g_ui.cancel_requested = 0;
    f = fopen("map-test", "r+b");
    assert(f && !fseek(f, 0x3000, SEEK_SET) && fputc(6, f) == 6 && !fclose(f));
    assert(!repair_map_valid("map-test"));
    assert(!truncate("map-test", 0x3000) && !repair_map_valid("map-test"));

    assert(write_small_text_file("halo3_odst.ini", "keep"));
    assert(write_small_text_file("program", "data"));
    assert(write_small_text_file("shaders-test", "pack"));
    SetupFile stamp = {0};
    assert(!repair_fingerprints("program", "shaders-test", NULL));
    assert(repair_fingerprints("program", "shaders-test", &stamp));
    assert(publish_setup(&stamp, 1, "", "", ""));
    assert(repair_fingerprints("program", "shaders-test", NULL));
    assert(write_small_text_file("shaders-test", "pAck"));
    assert(!repair_fingerprints("program", "shaders-test", NULL));
    assert(write_small_text_file("shaders-test", "pack"));
    assert(write_small_text_file("program", "dAta"));
    assert(!repair_fingerprints("program", "shaders-test", NULL));

    assert(!mkdir("disc.bak", 0700));
    assert(repair_recover_disc("disc") && dir_exists("disc"));
    g_ui.busy = 1;
    assert(setup_worker_proc(NULL) && repair_request == REPAIR_DISC);
    begin_repair(REPAIR_DISC);
    repair_media_error();
    assert(repair_request == REPAIR_NONE);
    // A cancellation after staging must preserve both the old disc and the previous hashes.
    assert(write_small_text_file("disc/old", "keep"));
    assert(!mkdir("disc.tmp", 0700));
    assert(repair_fingerprints("program", NULL, &stamp));
    g_ui.cancel_requested = 1;
    assert(!publish_setup(&stamp, 1, "disc", "disc.tmp", "disc.bak"));
    g_ui.cancel_requested = 0;
    assert(file_exists("disc/old") && !dir_exists("disc.bak"));
    assert(!repair_fingerprints("program", NULL, NULL));

    assert(repair_fingerprints("program", NULL, &stamp));
    assert(publish_setup(&stamp, 1, "", "", ""));
    assert(repair_fingerprints("program", NULL, NULL));
    assert(!repair_fingerprints("program", "shaders-test", NULL));

    char value[16];
    read_small_text_file("halo3_odst.ini", value, sizeof(value));
    assert(!strcmp(value, "keep"));
    assert(chdir("/") == 0);
    remove_disc_tree(temp, 8);
    puts("Launcher repair checks passed.");
    return 0;
}
