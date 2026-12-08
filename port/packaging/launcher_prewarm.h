// The helper's protocol is ASCII on both platforms. Group counts explicitly
// so a launcher running in the C locale still displays "1,420 / 4,053".
static void grouped_count(unsigned count, char text[16]) {
    char digits[16];
    int n = snprintf(digits, sizeof(digits), "%u", count);
    char *out = text;
    for (int i = 0; i < n; ++i) {
        if (i && (n - i) % 3 == 0) *out++ = ',';
        *out++ = digits[i];
    }
    *out = 0;
}

static void prewarm_progress(const char *line) {
    unsigned done, total;
    char extra, a[16], b[16], detail[128];
    if (sscanf(line, "PREWARM %u %u %c", &done, &total, &extra) != 2 || !total || done > total) return;
    grouped_count(done, a);
    grouped_count(total, b);
    snprintf(detail, sizeof(detail), "Preparing graphics for this device (%s / %s)...", a, b);
    int pct = (int)((uint64_t)done * 100 / total);
#ifdef _WIN32
    wchar_t wide[128];
    MultiByteToWideChar(CP_UTF8, 0, detail, -1, wide, 128);
    ui_set_status(pct, 0, L"Optimizing Shaders", wide);
    SetEvent(g_ui.prewarm_progress);
#else
    ui_set_status(pct, 0, "Optimizing Shaders", detail);
#endif
}
