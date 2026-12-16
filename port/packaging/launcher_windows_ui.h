// ODST Reloaded launcher window (Windows). Included by launcher_windows.c, after the setup worker.
// It is the Halo 3 Reloaded launcher's window in ODST's colours: black into brown, gold lines and text, and
// the game's own Conduit and TV Nord fonts beside Lato.
//
// The launcher draws the whole window itself: a dark gradient, a thin frame of lines, and a few large
// targets. Shapes are drawn with GDI+ (antialiased), text with GDI. The screens:
//   start - no game yet: "Add ODST iso" and "Add disc folder"
//   work  - setup, an update or the first shader warm-up is running: what it is doing, a progress bar, Cancel
//   ready - "Play" with the version under it, what has been added, a row of maintenance links, and the
//           "Xbox 360 shaders" and "Skip launcher" boxes in the bottom corners
//   notes - what is new in a version that is waiting to be installed
// Every screen has the same top row: the gamertag on the left, the title, and "Check for update" on the right,
// with the Version box under it (Release or Beta).
// Positions and sizes below are for a 1280 x 720 window at 100% display scale; ui_px() scales them.

#include <math.h>
#include <wctype.h>

#define UI_W 1280
#define UI_H 720
#define UI_TOP_Y   57    // the middle of the top row
#define UI_SUB_Y   88    // the middle of the small links under it
#define UI_LEFT    88    // where the gamertag starts
#define UI_RIGHT   1245  // where "Check for update" ends
#define UI_LINKS_Y 689   // the middle of the row of links along the bottom
#define UI_PLAY_Y0 451   // the Play button
#define UI_PLAY_Y1 553
#define UI_VER_Y   582   // the middle of the version, under Play
#define NOTES_X0   320   // where the release notes are shown
#define NOTES_Y0   214
#define NOTES_X1   960
#define NOTES_Y1   584

#define COL_TITLE   RGB(210, 193, 121)  // gold: the title, links, labels and outlines
#define COL_BRIGHT  RGB(246, 223, 128)  // brighter gold: "Change", the version
#define COL_TEXT    RGB(255, 255, 255)
#define COL_LABEL   RGB(210, 193, 121)
#define COL_OUTLINE RGB(210, 193, 121)
#define COL_DIM     RGB(120, 108, 66)   // a card or box that cannot be used just now
#define COL_LINE    RGB(54, 46, 30)
#define COL_FIELD   RGB(9, 7, 4)
#define COL_ERR     RGB(255, 138, 128)
#define COL_DONE    RGB(210, 193, 121)
#define COL_AVATAR  RGB(210, 193, 121)
#define COL_AVATAR_TEXT RGB(18, 14, 6)
#define COL_UPDATE      RGB(237, 171, 50)
#define COL_UPDATE_HOT  RGB(248, 194, 88)
#define COL_UPDATE_DOWN RGB(212, 150, 38)
#define COL_UPDATE_TEXT RGB(0, 0, 0)

enum { SCREEN_START, SCREEN_WORK, SCREEN_READY, SCREEN_NOTES };
enum { WIDGET_CARD, WIDGET_LINK, WIDGET_CHECK, WIDGET_EDIT, WIDGET_STATUS, WIDGET_BUTTON, WIDGET_BOX, WIDGET_SELECT };

typedef struct {
    int id, kind;
    double x0, y0, x1, y1;
    const wchar_t *label, *hint;
    int primary, done;
    int passive;  // shown, but not something to click or move to
    HFONT font;   // the text's font; NULL for Lato's small size
} Widget;

static Widget g_widgets[24];
static int g_widget_count;

static const wchar_t k_start_note[] =
    L"You need your own copy of Halo 3: ODST for Xbox 360 (Disc 1, as a disc image or its files). No game files are included here.";

static int ui_px(double v) {
    return (int)floor(v * g_ui.scale + 0.5);
}

// Pressing Play first warms the shaders up. A warm-up that finishes quickly is never shown: the ready screen
// stays, with Play saying it is starting, until the warm-up reports progress.
static int ui_starting(void) {
    return g_ui.busy && g_ui.prewarming && !g_ui.prewarm_visible;
}

static int ui_screen(void) {
    if (ui_starting()) return SCREEN_READY;
    if (g_ui.busy) return SCREEN_WORK;
    if (g_ui.notes_open && g_ui.update_version[0] && g_ui.update_notes) return SCREEN_NOTES;
    return g_ui.ready_to_play ? SCREEN_READY : SCREEN_START;
}

// Whether this copy builds its shaders from the disc (the Xbox 360 shaders): chosen, or because it came
// without the ready-made Performance shaders.
static int ui_original_shaders(void) {
    return g_cfg.original_shaders || !bundled_performance_pack(NULL, 0);
}

// ---------------------------------------------------------------------------------------------------------------
// Shapes. gdiplus.dll is part of Windows; it is loaded by name so the launcher links against nothing new.

typedef struct { float x, y; } UiPoint;
typedef struct { UINT32 version; void *debug_callback; BOOL no_background_thread; BOOL no_codecs; } GdipStartupInput;

static struct {
    HMODULE dll;
    ULONG_PTR token;
    void *gfx;
    HDC dc;
    int (WINAPI *Startup)(ULONG_PTR *, const GdipStartupInput *, void *);
    void (WINAPI *Shutdown)(ULONG_PTR);
    int (WINAPI *CreateFromHDC)(HDC, void **);
    int (WINAPI *DeleteGraphics)(void *);
    int (WINAPI *SetSmoothingMode)(void *, int);
    int (WINAPI *CreatePen1)(UINT32, float, int, void **);
    int (WINAPI *CreatePen2)(void *, float, int, void **);
    int (WINAPI *DeletePen)(void *);
    int (WINAPI *CreateSolidFill)(UINT32, void **);
    int (WINAPI *CreateLineBrush)(const UiPoint *, const UiPoint *, UINT32, UINT32, int, void **);
    int (WINAPI *DeleteBrush)(void *);
    int (WINAPI *DrawLines)(void *, void *, const UiPoint *, int);
    int (WINAPI *DrawPolygon)(void *, void *, const UiPoint *, int);
    int (WINAPI *FillPolygon)(void *, void *, const UiPoint *, int, int);
    int (WINAPI *FillEllipse)(void *, void *, float, float, float, float);
} g_gdip;

static void gdip_load(void) {
    static const char *const names[] = {
        "GdiplusStartup", "GdiplusShutdown", "GdipCreateFromHDC", "GdipDeleteGraphics", "GdipSetSmoothingMode",
        "GdipCreatePen1", "GdipCreatePen2", "GdipDeletePen", "GdipCreateSolidFill", "GdipCreateLineBrush",
        "GdipDeleteBrush", "GdipDrawLines", "GdipDrawPolygon", "GdipFillPolygon", "GdipFillEllipse",
    };
    void *const slots[] = {
        &g_gdip.Startup, &g_gdip.Shutdown, &g_gdip.CreateFromHDC, &g_gdip.DeleteGraphics, &g_gdip.SetSmoothingMode,
        &g_gdip.CreatePen1, &g_gdip.CreatePen2, &g_gdip.DeletePen, &g_gdip.CreateSolidFill, &g_gdip.CreateLineBrush,
        &g_gdip.DeleteBrush, &g_gdip.DrawLines, &g_gdip.DrawPolygon, &g_gdip.FillPolygon, &g_gdip.FillEllipse,
    };
    g_gdip.dll = LoadLibraryW(L"gdiplus.dll");
    if (!g_gdip.dll) return;
    for (size_t i = 0; i < sizeof(names) / sizeof(names[0]); ++i) {
        FARPROC proc = GetProcAddress(g_gdip.dll, names[i]);
        if (!proc) return;
        memcpy(slots[i], &proc, sizeof(proc));
    }
    GdipStartupInput input = { 1, NULL, FALSE, FALSE };
    if (g_gdip.Startup(&g_gdip.token, &input, NULL) != 0) g_gdip.token = 0;
}

static void gdip_unload(void) {
    if (g_gdip.token) g_gdip.Shutdown(g_gdip.token);
    if (g_gdip.dll) FreeLibrary(g_gdip.dll);
    g_gdip.token = 0;
    g_gdip.dll = NULL;
}

static UINT32 ui_argb(COLORREF color, double alpha) {
    int a = (int)(alpha * 255.0 + 0.5);
    if (a < 0) a = 0;
    if (a > 255) a = 255;
    return ((UINT32)a << 24) | ((UINT32)GetRValue(color) << 16) | ((UINT32)GetGValue(color) << 8) | GetBValue(color);
}

// Shapes and text must not be mixed: draw every shape between these two, then the text.
static void shapes_begin(HDC dc) {
    g_gdip.dc = dc;
    g_gdip.gfx = NULL;
    if (g_gdip.token && g_gdip.CreateFromHDC(dc, &g_gdip.gfx) == 0) g_gdip.SetSmoothingMode(g_gdip.gfx, 4);
    else g_gdip.gfx = NULL;
}

static void shapes_end(void) {
    if (g_gdip.gfx) g_gdip.DeleteGraphics(g_gdip.gfx);
    g_gdip.gfx = NULL;
}

// Without GDI+ the shapes are drawn with plain GDI: no smoothing and no transparency, but everything is there.
static void gdi_shape(const UiPoint *pts, int n, int closed, int filled, COLORREF color, double alpha) {
    POINT p[80];
    if (n > 80) n = 80;
    for (int i = 0; i < n; ++i) {
        p[i].x = (LONG)floor(pts[i].x + 0.5);
        p[i].y = (LONG)floor(pts[i].y + 0.5);
    }
    COLORREF mixed = RGB((int)(GetRValue(color) * alpha + 16 * (1 - alpha)), (int)(GetGValue(color) * alpha + 13 * (1 - alpha)),
                         (int)(GetBValue(color) * alpha + 7 * (1 - alpha)));
    HPEN pen = CreatePen(PS_SOLID, 1, mixed);
    HBRUSH brush = filled ? CreateSolidBrush(mixed) : (HBRUSH)GetStockObject(NULL_BRUSH);
    HGDIOBJ old_pen = SelectObject(g_gdip.dc, pen), old_brush = SelectObject(g_gdip.dc, brush);
    if (closed || filled) Polygon(g_gdip.dc, p, n);
    else Polyline(g_gdip.dc, p, n);
    SelectObject(g_gdip.dc, old_pen);
    SelectObject(g_gdip.dc, old_brush);
    DeleteObject(pen);
    if (filled) DeleteObject(brush);
}

static float ui_line_width(void) {
    int w = (int)floor(g_ui.scale + 0.5);
    return (float)(w < 1 ? 1 : w);
}

static void stroke(const UiPoint *pts, int n, int closed, COLORREF color, double alpha, float width) {
    void *pen = NULL;
    if (!g_gdip.gfx || g_gdip.CreatePen1(ui_argb(color, alpha), width, 2, &pen) != 0) {
        gdi_shape(pts, n, closed, 0, color, alpha);
        return;
    }
    if (closed) g_gdip.DrawPolygon(g_gdip.gfx, pen, pts, n);
    else g_gdip.DrawLines(g_gdip.gfx, pen, pts, n);
    g_gdip.DeletePen(pen);
}

static void fill(const UiPoint *pts, int n, COLORREF color, double alpha) {
    void *brush = NULL;
    if (!g_gdip.gfx || g_gdip.CreateSolidFill(ui_argb(color, alpha), &brush) != 0) {
        gdi_shape(pts, n, 1, 1, color, alpha);
        return;
    }
    g_gdip.FillPolygon(g_gdip.gfx, brush, pts, n, 0);
    g_gdip.DeleteBrush(brush);
}

// A line that is clear at x0, strongest at x1, and clear again the same distance beyond x1.
static void stroke_fading(const UiPoint *pts, int n, COLORREF color, double alpha, float x0, float x1) {
    void *brush = NULL, *pen = NULL;
    UiPoint a = { x0, 0 }, b = { x1, 0 };
    if (g_gdip.gfx && g_gdip.CreateLineBrush(&a, &b, ui_argb(color, 0), ui_argb(color, alpha), 1, &brush) == 0 &&
        g_gdip.CreatePen2(brush, ui_line_width(), 2, &pen) == 0) {
        g_gdip.DrawLines(g_gdip.gfx, pen, pts, n);
    } else {
        gdi_shape(pts, n, 0, 0, color, alpha * 0.5);
    }
    if (pen) g_gdip.DeletePen(pen);
    if (brush) g_gdip.DeleteBrush(brush);
}

// A point on a whole pixel, so straight lines stay sharp. Lines of an even width sit between two pixels.
static UiPoint ui_point(double x, double y) {
    float nudge = ((int)ui_line_width() % 2) ? 0.0f : 0.5f;
    UiPoint p = { (float)ui_px(x) + nudge, (float)ui_px(y) + nudge };
    return p;
}

// The launcher's own shape: a box with its top right and bottom left corners cut off.
static int cut_box(UiPoint out[6], double x0, double y0, double x1, double y1, double cut) {
    out[0] = ui_point(x0, y0);
    out[1] = ui_point(x1 - cut, y0);
    out[2] = ui_point(x1, y0 + cut);
    out[3] = ui_point(x1, y1);
    out[4] = ui_point(x0 + cut, y1);
    out[5] = ui_point(x0, y1 - cut);
    return 6;
}

static void tick(double x, double y, double size, COLORREF color) {
    UiPoint p[3] = {
        { (float)(x * g_ui.scale), (float)((y + size * 0.50) * g_ui.scale) },
        { (float)((x + size * 0.36) * g_ui.scale), (float)((y + size * 0.84) * g_ui.scale) },
        { (float)((x + size) * g_ui.scale), (float)((y + size * 0.12) * g_ui.scale) },
    };
    stroke(p, 3, 0, color, 1.0, (float)(1.5 * g_ui.scale));
}

static void disc(double cx, double cy, double r, COLORREF color) {
    void *brush = NULL;
    if (g_gdip.gfx && g_gdip.CreateSolidFill(ui_argb(color, 1.0), &brush) == 0) {
        float d = (float)(2 * r * g_ui.scale);
        g_gdip.FillEllipse(g_gdip.gfx, brush, (float)((cx - r) * g_ui.scale), (float)((cy - r) * g_ui.scale), d, d);
        g_gdip.DeleteBrush(brush);
        return;
    }
    HBRUSH plain = CreateSolidBrush(color);
    HGDIOBJ old_brush = SelectObject(g_gdip.dc, plain), old_pen = SelectObject(g_gdip.dc, GetStockObject(NULL_PEN));
    Ellipse(g_gdip.dc, ui_px(cx - r), ui_px(cy - r), ui_px(cx + r) + 1, ui_px(cy + r) + 1);
    SelectObject(g_gdip.dc, old_brush);
    SelectObject(g_gdip.dc, old_pen);
    DeleteObject(plain);
}

// ---------------------------------------------------------------------------------------------------------------
// Text

// GDI fits TV Nord's letters to the pixel grid, which makes them heavy and uneven at the small sizes used here.
// Its text is drawn four times as large and scaled down instead, which keeps the letters' real shapes.
#define SMOOTH_SS 4
static struct { HFONT original, big; } g_smooth[8];

// The large copy of a TV Nord font, or NULL for any other font. The window's fonts live as long as it does.
static HFONT smooth_font(HFONT font) {
    for (int i = 0; i < 8; i++)
        if (g_smooth[i].original == font) return g_smooth[i].big;
    LOGFONTW lf;
    HFONT big = NULL;
    if (font && GetObjectW(font, sizeof(lf), &lf) && wcscmp(lf.lfFaceName, L"Halo 3 TV Nord") == 0) {
        lf.lfHeight *= SMOOTH_SS;
        lf.lfWidth *= SMOOTH_SS;
        lf.lfQuality = ANTIALIASED_QUALITY;
        big = CreateFontIndirectW(&lf);
    }
    for (int i = 0; i < 8; i++)
        if (!g_smooth[i].original) {
            g_smooth[i].original = font;
            g_smooth[i].big = big;
            break;
        }
    return big;
}

// Size of a line in a large font, in pixels of the window (rounded up).
static SIZE smooth_extent(HFONT big, const wchar_t *text, int len, int extra) {
    SIZE size = { 0, 0 };
    HGDIOBJ old = SelectObject(g_ui.back_dc, big);
    SetTextCharacterExtra(g_ui.back_dc, extra * SMOOTH_SS);
    GetTextExtentPoint32W(g_ui.back_dc, text, len, &size);
    SetTextCharacterExtra(g_ui.back_dc, 0);
    SelectObject(g_ui.back_dc, old);
    size.cx = (size.cx + SMOOTH_SS - 1) / SMOOTH_SS;
    size.cy = (size.cy + SMOOTH_SS - 1) / SMOOTH_SS;
    return size;
}

static HDC smooth_surface(int w, int h, HBITMAP *bitmap, uint32_t **bits) {
    BITMAPINFO info;
    ZeroMemory(&info, sizeof(info));
    info.bmiHeader.biSize = sizeof(info.bmiHeader);
    info.bmiHeader.biWidth = w;
    info.bmiHeader.biHeight = -h;
    info.bmiHeader.biPlanes = 1;
    info.bmiHeader.biBitCount = 32;
    info.bmiHeader.biCompression = BI_RGB;
    HDC dc = CreateCompatibleDC(NULL);
    *bitmap = dc ? CreateDIBSection(dc, &info, DIB_RGB_COLORS, (void **)bits, NULL, 0) : NULL;
    if (!*bitmap) {
        if (dc) DeleteDC(dc);
        return NULL;
    }
    SelectObject(dc, *bitmap);
    return dc;
}

// Draws a line in a large font with its top left corner at (x, y) in window pixels.
static void smooth_out(HDC dc, HFONT big, COLORREF color, const wchar_t *text, int len, int x, int y, int extra) {
    SIZE size = smooth_extent(big, text, len, extra);
    int w = size.cx + 1, h = size.cy + 1;
    HBITMAP big_bitmap, small_bitmap;
    uint32_t *big_bits, *small_bits;
    HDC big_dc = smooth_surface(w * SMOOTH_SS, h * SMOOTH_SS, &big_bitmap, &big_bits);
    HDC small_dc = big_dc ? smooth_surface(w, h, &small_bitmap, &small_bits) : NULL;
    if (small_dc) {
        memset(big_bits, 0, (size_t)w * SMOOTH_SS * h * SMOOTH_SS * 4);
        SelectObject(big_dc, big);
        SetBkMode(big_dc, TRANSPARENT);
        SetTextColor(big_dc, RGB(255, 255, 255));
        SetTextCharacterExtra(big_dc, extra * SMOOTH_SS);
        TextOutW(big_dc, 0, 0, text, len);
        GdiFlush();
        unsigned r = GetRValue(color), g = GetGValue(color), b = GetBValue(color);
        for (int sy = 0; sy < h; sy++)
            for (int sx = 0; sx < w; sx++) {
                unsigned sum = 0;
                for (int j = 0; j < SMOOTH_SS; j++) {
                    const uint32_t *row = big_bits + (size_t)(sy * SMOOTH_SS + j) * w * SMOOTH_SS + sx * SMOOTH_SS;
                    for (int i = 0; i < SMOOTH_SS; i++) sum += (row[i] >> 8) & 0xff;
                }
                unsigned a = sum / (SMOOTH_SS * SMOOTH_SS);
                small_bits[(size_t)sy * w + sx] =
                    (a << 24) | ((r * a / 255) << 16) | ((g * a / 255) << 8) | (b * a / 255);
            }
        BLENDFUNCTION blend = { AC_SRC_OVER, 0, 255, AC_SRC_ALPHA };
        GdiAlphaBlend(dc, x, y, w, h, small_dc, 0, 0, w, h, blend);
    }
    if (small_dc) {
        DeleteDC(small_dc);
        DeleteObject(small_bitmap);
    }
    if (big_dc) {
        DeleteDC(big_dc);
        DeleteObject(big_bitmap);
    }
}

static void draw_text(HDC dc, HFONT font, COLORREF color, const wchar_t *text, double x0, double y0, double x1, double y1,
                      UINT format) {
    RECT rc = { ui_px(x0), ui_px(y0), ui_px(x1), ui_px(y1) };
    HFONT big = smooth_font(font);
    if (big) {
        int len = (int)wcslen(text);
        SIZE size = smooth_extent(big, text, len, 0);
        int x = (format & DT_CENTER) ? (rc.left + rc.right - size.cx) / 2 : (format & DT_RIGHT) ? rc.right - size.cx : rc.left;
        smooth_out(dc, big, color, text, len, x, (rc.top + rc.bottom - size.cy) / 2, 0);
        return;
    }
    HGDIOBJ old = SelectObject(dc, font);
    SetBkMode(dc, TRANSPARENT);
    SetTextColor(dc, color);
    DrawTextW(dc, text, -1, &rc, format | DT_SINGLELINE | DT_VCENTER | DT_NOPREFIX);
    SelectObject(dc, old);
}

// Width of a line of text, in 100%-scale units.
static double text_width(HFONT font, const wchar_t *text) {
    SIZE size = { 0, 0 };
    HFONT big = smooth_font(font);
    if (big) return smooth_extent(big, text, (int)wcslen(text), 0).cx / g_ui.scale;
    HGDIOBJ old = SelectObject(g_ui.back_dc, font);
    GetTextExtentPoint32W(g_ui.back_dc, text, (int)wcslen(text), &size);
    SelectObject(g_ui.back_dc, old);
    return size.cx / g_ui.scale;
}

// Text with its letters moved apart (or together), centred on a point. GDI puts the space after every
// letter, the last one too, and DrawText does not centre such text, so it is measured and placed here.
static void draw_spaced(HDC dc, HFONT font, COLORREF color, const wchar_t *text, double cx, double cy, double spacing) {
    int extra = ui_px(spacing), len = (int)wcslen(text);
    SIZE size = { 0, 0 };
    HFONT big = smooth_font(font);
    if (big) {
        size = smooth_extent(big, text, len, extra);
        smooth_out(dc, big, color, text, len, ui_px(cx) - (size.cx - extra) / 2, ui_px(cy) - size.cy / 2, extra);
        return;
    }
    HGDIOBJ old = SelectObject(dc, font);
    SetTextCharacterExtra(dc, extra);
    SetBkMode(dc, TRANSPARENT);
    SetTextColor(dc, color);
    GetTextExtentPoint32W(dc, text, len, &size);
    TextOutW(dc, ui_px(cx) - (size.cx - extra) / 2, ui_px(cy) - size.cy / 2, text, len);
    SetTextCharacterExtra(dc, 0);
    SelectObject(dc, old);
}

// ---------------------------------------------------------------------------------------------------------------
// The background never changes, so it is drawn once: the gradient, the frame, the title and the version.

static HDC make_surface(HDC like, int w, int h, HBITMAP *bitmap, uint32_t **bits) {
    BITMAPINFO info;
    ZeroMemory(&info, sizeof(info));
    info.bmiHeader.biSize = sizeof(info.bmiHeader);
    info.bmiHeader.biWidth = w;
    info.bmiHeader.biHeight = -h;
    info.bmiHeader.biPlanes = 1;
    info.bmiHeader.biBitCount = 32;
    info.bmiHeader.biCompression = BI_RGB;
    HDC dc = CreateCompatibleDC(like);
    *bitmap = CreateDIBSection(like, &info, DIB_RGB_COLORS, (void **)bits, NULL, 0);
    if (!dc || !*bitmap) return NULL;
    SelectObject(dc, *bitmap);
    return dc;
}

static void build_background(HDC like) {
    int w = g_ui.width, h = g_ui.height;
    uint32_t *bits = NULL;
    g_ui.bg_dc = make_surface(like, w, h, &g_ui.bg_bmp, &bits);
    if (!g_ui.bg_dc) return;

    // Black at the top to a dark brown at the bottom, evenly, and a little noise hides the steps a gradient
    // this dark would otherwise show.
    for (int y = 0; y < h; ++y) {
        double k = (double)y / (h > 1 ? h - 1 : 1);
        double r = 38.0 * k, g = 30.0 * k, b = 17.0 * k;
        for (int x = 0; x < w; ++x) {
            double n = 0.06711056 * x + 0.00583715 * y;
            n = 52.9829189 * (n - floor(n));
            n -= floor(n);
            int ri = (int)(r + n), gi = (int)(g + n), bi = (int)(b + n);
            bits[(size_t)y * w + x] = ((uint32_t)ri << 16) | ((uint32_t)gi << 8) | (uint32_t)bi;
        }
    }

    // The frame: a shallow line across the top with a wing to each side, and an arc along the bottom that
    // steps up into a tab. Both are strongest in the middle and gone by the window's edges.
    UiPoint top[40], bottom[80];
    int nt = 0, nb = 0;
    top[nt++] = ui_point(0, 172);
    top[nt++] = ui_point(211, 146);
    top[nt++] = ui_point(253, 105);
    for (int i = 1; i < 32; ++i) {
        double t = i / 32.0, u = 1.0 - t;
        UiPoint p = { (float)((u * u * 253 + 2 * u * t * 640 + t * t * 1027) * g_ui.scale),
                      (float)((u * u * 105 + 2 * u * t * 122 + t * t * 105) * g_ui.scale) };
        top[nt++] = p;
    }
    top[nt++] = ui_point(1027, 105);
    top[nt++] = ui_point(1069, 146);
    top[nt++] = ui_point(UI_W, 172);

    for (int side = 0; side < 2; ++side) {
        for (int i = 0; i <= 32; ++i) {
            double t = (side ? 32 - i : i) / 32.0, u = 1.0 - t;
            double x = 2 * u * t * 224 + t * t * 441, y = u * u * 520 + 2 * u * t * 620 + t * t * 646;
            UiPoint p = { (float)((side ? UI_W - x : x) * g_ui.scale), (float)(y * g_ui.scale) };
            if (i == (side ? 0 : 32)) p = ui_point(side ? UI_W - 441 : 441, 646);
            bottom[nb++] = p;
        }
        if (!side) {
            bottom[nb++] = ui_point(491, 609);
            bottom[nb++] = ui_point(789, 609);
        }
    }

    shapes_begin(g_ui.bg_dc);
    stroke_fading(top, nt, COL_LINE, 0.92, 0.0f, (float)(UI_W / 2 * g_ui.scale));
    stroke_fading(bottom, nb, COL_LINE, 0.92, 0.0f, (float)(UI_W / 2 * g_ui.scale));
    shapes_end();

    draw_spaced(g_ui.bg_dc, g_ui.font_title, COL_TITLE, L"HALO 3: ODST", UI_W / 2, UI_TOP_Y, 3);
}

// The version, under Play on the ready screen.
static void draw_version(HDC dc) {
    if (g_cfg.local_version[0] && wcscmp(g_cfg.local_version, L"unknown") != 0)
        draw_spaced(dc, g_ui.font_version, COL_BRIGHT, g_cfg.local_version, UI_W / 2, UI_VER_Y, 1.5);
}

// ---------------------------------------------------------------------------------------------------------------
// Layout: which targets the current screen has, and where.

static Widget *add_widget(int id, int kind, double x0, double y0, double x1, double y1, const wchar_t *label,
                          const wchar_t *hint) {
    Widget *w = &g_widgets[g_widget_count++];
    ZeroMemory(w, sizeof(*w));
    w->id = id;
    w->kind = kind;
    w->x0 = x0; w->y0 = y0; w->x1 = x1; w->y1 = y1;
    w->label = label;
    w->hint = hint;
    return w;
}

// A row of small links, centred along the bottom of the window, in TV Nord.
static void add_link_row(const Widget *links, int count) {
    const double gap = 43;
    double total = -gap, x;
    for (int i = 0; i < count; ++i) total += gap + text_width(g_ui.font_label, links[i].label);
    x = (UI_W - total) / 2;
    for (int i = 0; i < count; ++i) {
        double w = text_width(g_ui.font_label, links[i].label);
        add_widget(links[i].id, WIDGET_LINK, x, UI_LINKS_Y - 16, x + w, UI_LINKS_Y + 16, links[i].label, links[i].hint)->font =
            g_ui.font_label;
        x += w + gap;
    }
}

// A box to tick, with its label after it: in the bottom left and bottom right corners of the ready screen.
#define UI_BOX 15
static Widget *add_box(int id, double x0, const wchar_t *label, const wchar_t *hint, int on) {
    double w = UI_BOX + 8 + text_width(g_ui.font_label, label);
    Widget *box = add_widget(id, WIDGET_BOX, x0, UI_LINKS_Y - 16, x0 + w, UI_LINKS_Y + 16, label, hint);
    box->done = on;
    box->font = g_ui.font_label;
    return box;
}

static const Widget *find_widget(int id);

static void ui_layout(void) {
    static wchar_t update_hint[160];
    int screen = ui_screen();
    g_widget_count = 0;

    if (screen == SCREEN_WORK) {
        if (g_ui.updating ? g_ui.updating == UPDATE_DOWNLOADING : !g_ui.publishing) {
            Widget cancel = { IDC_BTN_CANCEL, WIDGET_LINK, 0, 0, 0, 0, L"Cancel", NULL, 0, 0, 0, NULL };
            add_link_row(&cancel, 1);
        }
        return;
    }

    Widget links[4];
    int count = 0;
    if (screen == SCREEN_NOTES) {
        links[count++] = (Widget){ IDC_LNK_NOTES, WIDGET_LINK, 0, 0, 0, 0, L"Back", NULL, 0, 0, 0, NULL };
    } else if (screen == SCREEN_READY) {
        Widget *play = add_widget(IDC_BTN_PLAY, WIDGET_CARD, 510, UI_PLAY_Y0, 770, UI_PLAY_Y1,
                                  ui_starting() ? L"Starting" : L"Play", NULL);
        play->primary = 1;
        play->passive = ui_starting();

        // What has been added, in the tab of the frame's bottom line.
        const double tick_w = 21, y = 648;
        double game_w = text_width(g_ui.font_small, L"Game added") + tick_w, x = (UI_W - game_w) / 2;
        Widget *game = add_widget(IDC_STATUS_GAME, WIDGET_STATUS, x, y - 14, x + game_w, y + 14, L"Game added", NULL);
        game->done = game->passive = 1;

        links[count++] = (Widget){ IDC_BTN_ISO, WIDGET_LINK, 0, 0, 0, 0, L"Change disc image",
            L"Choose a different Halo 3: ODST Disc 1 .iso, or drop it or a folder with its files on this window.", 0, 0, 0, NULL };
        if (ui_original_shaders())
            links[count++] = (Widget){ IDC_BTN_REBUILD, WIDGET_LINK, 0, 0, 0, 0, L"Rebuild shaders",
                L"Try this if the picture looks wrong after a graphics driver update. It takes a few minutes.", 0, 0, 0, NULL };
        links[count++] = (Widget){ IDC_BTN_DATA, WIDGET_LINK, 0, 0, 0, 0, L"Open data folder",
            L"Where your saves, settings and logs are kept.", 0, 0, 0, NULL };
    } else {
        add_widget(IDC_BTN_ISO, WIDGET_CARD, 368, 258, 608, 436, L"Add ODST iso",
                   L"Choose the .iso file of your Halo 3: ODST Disc 1. You can also drop it on this window.");
        add_widget(IDC_BTN_FOLDER, WIDGET_CARD, 672, 258, 912, 436, L"Add disc folder",
                   L"Choose a folder with the files of your Halo 3: ODST Disc 1 (default.xex and maps).");
        if (g_ui.can_finish)
            links[count++] = (Widget){ IDC_BTN_REBUILD, WIDGET_LINK, 0, 0, 0, 0, L"Finish setting up",
                L"Your ODST disc is already here. Carry on preparing the game from it.", 0, 0, 0, NULL };
        if (g_ui.has_error)
            links[count++] = (Widget){ IDC_BTN_DATA, WIDGET_LINK, 0, 0, 0, 0, L"Open data folder",
                L"setup.log in this folder says what went wrong.", 0, 0, 0, NULL };
    }
    if (screen != SCREEN_NOTES)
        links[count++] = (Widget){ IDC_BTN_REPAIR, WIDGET_LINK, 0, 0, 0, 0, L"Repair game files",
            L"Check and restore game files. You may need your Disc 1 ISO. Saves and settings are kept.", 0, 0, 0, NULL };
    if (count) add_link_row(links, count);
    if (screen == SCREEN_READY) {
        // A copy without the ready-made shaders always builds them from the disc: its box is ticked and stays so.
        int bundled = bundled_performance_pack(NULL, 0);
        Widget *original = add_box(IDC_CHK_ORIGINAL, 24, L"Xbox 360 shaders",
            g_cfg.custom_shader_pack ? L"A shader pack given on the command line is in use." :
            bundled ? L"Build the shaders from your disc, as the Xbox 360 drew them. The first build takes a few minutes." :
                      L"This copy builds its shaders from your disc, as the Xbox 360 drew them.",
            ui_original_shaders());
        original->passive = !bundled || g_cfg.custom_shader_pack || ui_starting();
        const wchar_t *skip = L"Skip launcher";
        double skip_w = UI_BOX + 8 + text_width(g_ui.font_label, skip);
        add_box(IDC_CHK_SKIP, UI_RIGHT - skip_w, skip,
                L"Start the game straight away next time. Hold Shift while starting to see this screen again.",
                g_cfg.skip_launcher)->passive = ui_starting();
    }

    // Offer a separate launcher upgrade below the title, leaving game updates at the right.
    if (g_ui.can_update && g_cfg.do_update >= 0 && screen != SCREEN_NOTES && !ui_starting()) {
        const wchar_t *offer = L"Upgrade to Halo Reloaded";
        double half = (text_width(g_ui.font_small, offer) + 44) / 2;
        add_widget(IDC_BTN_RELOADED, WIDGET_BUTTON, UI_W / 2 - half, 92, UI_W / 2 + half, 127, offer,
                   L"Use one launcher for Halo 3 and ODST. Your games, profiles and saves stay in place.");
    }

    // The top row, left. Under the gamertag is "Change"; while a gamertag is being typed, the field and "Done".
    const wchar_t *change = g_ui.editing_name ? L"Done" : L"Change";
    if (g_ui.editing_name)
        add_widget(IDC_EDIT_PROFILE, WIDGET_EDIT, UI_LEFT - 9, UI_TOP_Y - 18, UI_LEFT + 231, UI_TOP_Y + 18, NULL, NULL);
    Widget *link = add_widget(IDC_LNK_PROFILE, WIDGET_LINK, UI_LEFT, UI_SUB_Y - 12, UI_LEFT + text_width(g_ui.font_label, change),
                              UI_SUB_Y + 12, change, g_ui.editing_name ? NULL : L"Your name in the game and online.");
    link->font = g_ui.font_label;
    link->done = 1;  // drawn in the brighter gold
    link->passive = ui_starting();

    // The top row, right. A newer version that is waiting gets a button of its own and, if its release says
    // anything, "What's new" under it. Otherwise there is "Check for update".
    if (g_ui.update_version[0]) {
        format_wide(update_hint, 160, L"Download and install %ls now. ODST Reloaded restarts by itself when it is done.",
                    g_ui.update_version);
        add_widget(IDC_BTN_UPDATE, WIDGET_BUTTON, UI_RIGHT - 160, UI_TOP_Y - 17, UI_RIGHT, UI_TOP_Y + 18, L"Update available",
                   update_hint)->passive = ui_starting();
        if (g_ui.update_notes && screen != SCREEN_NOTES) {
            double w = text_width(g_ui.font_small, L"What’s new");
            add_widget(IDC_LNK_NOTES, WIDGET_LINK, UI_RIGHT - w, UI_SUB_Y - 12, UI_RIGHT, UI_SUB_Y + 12, L"What’s new",
                       L"See what has changed in the new version.")->passive = ui_starting();
        }
    } else if (g_ui.can_update) {
        const wchar_t *label = g_ui.update_check ? L"Checking for update..." : L"Check for update";
        double w = text_width(g_ui.font_small, label);
        add_widget(IDC_LNK_UPDATE, WIDGET_LINK, UI_RIGHT - w, UI_TOP_Y - 12, UI_RIGHT, UI_TOP_Y + 12, label,
                   L"Look for a newer version of ODST Reloaded.")->passive = g_ui.update_check != 0 || ui_starting();
    }

    // The Version box, under those (left of "What's new" when that is there): the releases, or the beta.
    if (g_ui.can_update && screen != SCREEN_NOTES) {
        const Widget *notes = find_widget(IDC_LNK_NOTES);
        const wchar_t *choice = follows_beta() ? L"Beta" : L"Release";
        double x1 = notes ? notes->x0 - 18 : UI_RIGHT, x0 = x1 - text_width(g_ui.font_small, choice) - 36;
        add_widget(IDC_SEL_VERSION, WIDGET_SELECT, x0, UI_SUB_Y - 12, x1, UI_SUB_Y + 12, choice,
                   follows_beta() ? L"This PC follows the beta. Choose Release to go back to the released version."
                                  : L"Choose Beta to try what comes next, before it is released. Anyone can.")
            ->passive = ui_starting();
    }
}

static const Widget *find_widget(int id) {
    for (int i = 0; i < g_widget_count; ++i)
        if (g_widgets[i].id == id) return &g_widgets[i];
    return NULL;
}

// The target under a point of the window, 0 for none. The gamertag field is a window of its own.
static int widget_at(POINT pt) {
    for (int i = g_widget_count - 1; i >= 0; --i) {
        const Widget *w = &g_widgets[i];
        if (w->kind == WIDGET_EDIT || w->passive) continue;
        if (pt.x >= ui_px(w->x0) && pt.x <= ui_px(w->x1) && pt.y >= ui_px(w->y0) && pt.y <= ui_px(w->y1)) return w->id;
    }
    return 0;
}

// Call after anything that changes what the window shows.
static void ui_refresh(void) {
    if (!g_ui.hwnd) return;
    g_ui.can_finish = !g_ui.busy && !g_ui.ready_to_play && !g_cfg.iso_path[0] && is_valid_disc_dir(g_cfg.disc_path);
    if (g_ui.busy) g_ui.editing_name = 0;
    ui_layout();
    if (!find_widget(g_ui.hover)) g_ui.hover = 0;
    if (!find_widget(g_ui.focus)) g_ui.focus = 0;
    g_ui.pressed = 0;

    // The field's letters sit exactly where the gamertag is drawn when it is not being typed.
    const Widget *field = find_widget(IDC_EDIT_PROFILE);
    if (g_ui.edit_profile) {
        if (field) {
            TEXTMETRICW tm;
            HGDIOBJ old = SelectObject(g_ui.back_dc, g_ui.font_name);
            GetTextMetricsW(g_ui.back_dc, &tm);
            SelectObject(g_ui.back_dc, old);
            int left = ui_px(UI_LEFT), right = ui_px(field->x1 - 9);
            int top = ui_px(UI_TOP_Y - 20) + (ui_px(UI_TOP_Y + 20) - ui_px(UI_TOP_Y - 20) - tm.tmHeight) / 2;
            MoveWindow(g_ui.edit_profile, left, top, right - left, tm.tmHeight, TRUE);
        } else if (GetFocus() == g_ui.edit_profile) {
            SetFocus(g_ui.hwnd);
        }
        ShowWindow(g_ui.edit_profile, field ? SW_SHOW : SW_HIDE);
    }
    InvalidateRect(g_ui.hwnd, NULL, FALSE);
}

// ---------------------------------------------------------------------------------------------------------------
// Drawing

static int widget_hot(const Widget *w) {
    return !w->passive && (g_ui.hover == w->id || (g_ui.focus == w->id && g_ui.focus_keys));
}

static void widget_shapes(const Widget *w) {
    int hot = widget_hot(w), down = g_ui.pressed == w->id && g_ui.hover == w->id;
    UiPoint p[6];
    float line = ui_line_width();
    double cy = (w->y0 + w->y1) / 2;
    switch (w->kind) {
    case WIDGET_CARD: {
        int n = cut_box(p, w->x0, w->y0, w->x1, w->y1, w->primary ? 43 : 40);
        double glow = down ? 0.14 : hot ? 0.07 : 0.0;
        if (glow > 0) fill(p, n, COL_LABEL, glow);
        stroke(p, n, 1, w->passive ? COL_DIM : hot ? COL_BRIGHT : COL_OUTLINE, 1.0, line);
        if (w->done) {
            double tw = text_width(g_ui.font_card, w->label), cx = (w->x0 + w->x1) / 2;
            tick(cx - (tw + 26) / 2, cy - 7, 14, hot ? COL_TEXT : COL_LABEL);
        }
        break;
    }
    case WIDGET_EDIT: {
        int n = cut_box(p, w->x0, w->y0, w->x1, w->y1, 9);
        fill(p, n, COL_FIELD, 1.0);
        stroke(p, n, 1, g_ui.profile_err[0] ? COL_ERR : COL_LABEL, 1.0, line);
        break;
    }
    case WIDGET_BOX: {
        // A square, with a smaller filled one inside while it is ticked.
        double x = w->x0, y = cy - UI_BOX / 2.0;
        UiPoint box[4] = { ui_point(x, y), ui_point(x + UI_BOX, y), ui_point(x + UI_BOX, y + UI_BOX), ui_point(x, y + UI_BOX) };
        COLORREF color = hot ? COL_BRIGHT : COL_TITLE;
        if (down) fill(box, 4, COL_LABEL, 0.14);
        stroke(box, 4, 1, color, 1.0, line);
        if (w->done) {
            UiPoint in[4] = { ui_point(x + 4, y + 4), ui_point(x + UI_BOX - 4, y + 4), ui_point(x + UI_BOX - 4, y + UI_BOX - 4),
                              ui_point(x + 4, y + UI_BOX - 4) };
            fill(in, 4, color, w->passive && w->id == IDC_CHK_ORIGINAL ? 0.75 : 1.0);
        }
        break;
    }
    case WIDGET_STATUS:
        if (w->done) tick(w->x1 - 12, cy - 5.8, 12, hot ? COL_TEXT : COL_DONE);
        break;
    case WIDGET_BUTTON: {
        // A filled box with its bottom right corner cut, and an arrow pointing down at its right end.
        UiPoint box[5] = { ui_point(w->x0, w->y0), ui_point(w->x1, w->y0), ui_point(w->x1, w->y1 - 10),
                           ui_point(w->x1 - 7, w->y1), ui_point(w->x0, w->y1) };
        double ax = w->x1 - 17, ay = cy + 0.5;
        UiPoint shaft[2] = { { (float)(ax * g_ui.scale), (float)((ay - 7) * g_ui.scale) },
                             { (float)(ax * g_ui.scale), (float)((ay + 6.5) * g_ui.scale) } };
        UiPoint head[3] = { { (float)((ax - 6.5) * g_ui.scale), (float)((ay + 0.2) * g_ui.scale) },
                            { (float)(ax * g_ui.scale), (float)((ay + 6.7) * g_ui.scale) },
                            { (float)((ax + 6.5) * g_ui.scale), (float)((ay + 0.2) * g_ui.scale) } };
        fill(box, 5, down ? COL_UPDATE_DOWN : hot ? COL_UPDATE_HOT : COL_UPDATE, 1.0);
        stroke(shaft, 2, 0, COL_UPDATE_TEXT, 1.0, (float)(1.9 * g_ui.scale));
        stroke(head, 3, 0, COL_UPDATE_TEXT, 1.0, (float)(1.9 * g_ui.scale));
        break;
    }
    case WIDGET_SELECT: {
        // A small box with what is chosen, and a mark at its right end showing that it opens.
        int n = cut_box(p, w->x0, w->y0, w->x1, w->y1, 6);
        double ax = w->x1 - 14;
        UiPoint mark[3] = { { (float)((ax - 4.5) * g_ui.scale), (float)((cy - 2) * g_ui.scale) },
                            { (float)(ax * g_ui.scale), (float)((cy + 2.5) * g_ui.scale) },
                            { (float)((ax + 4.5) * g_ui.scale), (float)((cy - 2) * g_ui.scale) } };
        if (down) fill(p, n, COL_LABEL, 0.14);
        stroke(p, n, 1, w->passive ? COL_DIM : hot ? COL_BRIGHT : COL_OUTLINE, 1.0, line);
        stroke(mark, 3, 0, w->passive ? COL_DIM : hot ? COL_TEXT : COL_TITLE, 1.0, (float)(1.4 * g_ui.scale));
        break;
    }
    default:
        break;
    }
}

// A line of small text that can be clicked: underlined while the pointer or the keyboard is on it.
static void link_text(HDC dc, const Widget *w, double x0, COLORREF color) {
    int hot = widget_hot(w);
    HFONT font = w->font ? w->font : g_ui.font_small;
    draw_text(dc, font, hot ? COL_TEXT : color, w->label, x0, w->y0, w->x1 + 40, w->y1, DT_LEFT);
    if (hot) {
        RECT line = { ui_px(x0), ui_px((w->y0 + w->y1) / 2 + 11), 0, 0 };
        line.right = line.left + ui_px(text_width(font, w->label));
        line.bottom = line.top + (int)ui_line_width();
        HBRUSH brush = CreateSolidBrush(COL_LABEL);
        FillRect(dc, &line, brush);
        DeleteObject(brush);
    }
}

static void widget_text(HDC dc, const Widget *w) {
    int hot = widget_hot(w);
    switch (w->kind) {
    case WIDGET_CARD:
        if (w->primary)
            draw_spaced(dc, g_ui.font_play, w->passive ? COL_DIM : hot ? COL_BRIGHT : COL_LABEL, w->label, (w->x0 + w->x1) / 2,
                        (w->y0 + w->y1) / 2, 0);
        else
            draw_text(dc, g_ui.font_card, hot ? COL_BRIGHT : COL_LABEL, w->label, w->x0, w->y0, w->x1, w->y1, DT_CENTER);
        break;
    case WIDGET_LINK:
        link_text(dc, w, w->x0, w->done ? COL_BRIGHT : COL_TITLE);
        break;
    case WIDGET_STATUS:
        link_text(dc, w, w->x0, COL_DONE);
        break;
    case WIDGET_BOX:
        link_text(dc, w, w->x0 + UI_BOX + 8, COL_TITLE);
        break;
    case WIDGET_BUTTON:
        draw_text(dc, g_ui.font_small, COL_UPDATE_TEXT, w->label, w->x0 + 10, w->y0, w->x1 - 28, w->y1, DT_LEFT);
        break;
    case WIDGET_SELECT:
        draw_text(dc, g_ui.font_small, w->passive ? COL_DIM : hot ? COL_TEXT : COL_TITLE, w->label, w->x0 + 10, w->y0,
                  w->x1 - 24, w->y1, DT_LEFT);
        break;
    }
}

// The release notes: wrapped text that scrolls inside its area, with a mark at the right showing where.
static void draw_notes(HDC dc) {
    RECT area = { ui_px(NOTES_X0), ui_px(NOTES_Y0), ui_px(NOTES_X1), ui_px(NOTES_Y1) };
    RECT whole = { 0, 0, area.right - area.left, 0 };
    UINT format = DT_WORDBREAK | DT_NOPREFIX | DT_EXPANDTABS;
    HGDIOBJ old = SelectObject(dc, g_ui.font_text);
    DrawTextW(dc, g_ui.update_notes, -1, &whole, format | DT_CALCRECT);
    int view = area.bottom - area.top, most = whole.bottom > view ? whole.bottom - view : 0;
    if (g_ui.notes_scroll > most) g_ui.notes_scroll = most;
    if (g_ui.notes_scroll < 0) g_ui.notes_scroll = 0;

    int saved = SaveDC(dc);
    IntersectClipRect(dc, area.left, area.top, area.right, area.bottom);
    RECT text = { area.left, area.top - g_ui.notes_scroll, area.right, area.top - g_ui.notes_scroll + whole.bottom };
    SetBkMode(dc, TRANSPARENT);
    SetTextColor(dc, COL_TEXT);
    DrawTextW(dc, g_ui.update_notes, -1, &text, format);
    RestoreDC(dc, saved);
    SelectObject(dc, old);

    if (most > 0) {
        int length = view * view / whole.bottom, top = area.top + (view - length) * g_ui.notes_scroll / most;
        RECT mark = { area.right + ui_px(18), top, area.right + ui_px(18) + (int)ui_line_width() + 1, top + length };
        HBRUSH brush = CreateSolidBrush(COL_OUTLINE);
        FillRect(dc, &mark, brush);
        DeleteObject(brush);
    }
}

static void ui_render(void) {
    HDC dc = g_ui.back_dc;
    BitBlt(dc, 0, 0, g_ui.width, g_ui.height, g_ui.bg_dc, 0, 0, SRCCOPY);

    wchar_t stage[256], detail[512];
    int pct, err;
    EnterCriticalSection(&g_ui.lock);
    wcscpy(stage, g_ui.stage_text);
    wcscpy(detail, g_ui.detail_text);
    pct = g_ui.progress_pct;
    err = g_ui.has_error;
    LeaveCriticalSection(&g_ui.lock);
    int screen = ui_screen();
    int bar = screen == SCREEN_WORK;

    shapes_begin(dc);
    disc(44, UI_TOP_Y, 20, COL_AVATAR);
    for (int i = 0; i < g_widget_count; ++i) widget_shapes(&g_widgets[i]);
    if (bar) {
        UiPoint p[6];
        int n = cut_box(p, 368, 337, 912, 353, 6);
        stroke(p, n, 1, COL_OUTLINE, 1.0, ui_line_width());
        if (pct > 0) {
            double right = 372 + (908 - 372) * (pct > 100 ? 100 : pct) / 100.0;
            if (right < 380) right = 380;
            n = cut_box(p, 372, 341, right, 349, 3);
            fill(p, n, COL_LABEL, 1.0);
        }
    }
    shapes_end();

    // The gamertag, with its first letter as the picture beside it.
    wchar_t name[64] = {0}, letter[2] = {0};
    MultiByteToWideChar(CP_UTF8, 0, g_cfg.profile_name[0] ? g_cfg.profile_name : "Player 1", -1, name, 63);
    letter[0] = (wchar_t)towupper(name[0]);
    draw_text(dc, g_ui.font_avatar, COL_AVATAR_TEXT, letter, 24, UI_TOP_Y - 20, 64, UI_TOP_Y + 20, DT_CENTER);
    if (!g_ui.editing_name)
        draw_text(dc, g_ui.font_name, COL_TEXT, name, UI_LEFT, UI_TOP_Y - 20, UI_W / 2 - 60, UI_TOP_Y + 20, DT_LEFT | DT_END_ELLIPSIS);

    for (int i = 0; i < g_widget_count; ++i) widget_text(dc, &g_widgets[i]);

    if (screen == SCREEN_WORK) {
        draw_text(dc, g_ui.font_heading, COL_TEXT, stage, 100, 174, UI_W - 100, 224, DT_CENTER | DT_END_ELLIPSIS);
        draw_text(dc, g_ui.font_text, COL_TITLE, detail, 200, 286, UI_W - 200, 322, DT_CENTER | DT_END_ELLIPSIS);
        if (bar) {
            wchar_t percent[16];
            format_wide(percent, 16, L"%d%%", pct);
            draw_text(dc, g_ui.font_card, COL_LABEL, percent, 400, 365, UI_W - 400, 401, DT_CENTER);
            draw_text(dc, g_ui.font_text, COL_TEXT,
                      repair_mode ? L"Repair keeps your saves and settings. This can take a few minutes." :
                      g_ui.upgrade_reloaded ? L"Halo Reloaded will open when the upgrade is complete." :
                      g_ui.updating == UPDATE_INSTALLING ? L"Nearly there. ODST Reloaded restarts by itself in a moment." :
                      g_ui.updating ? L"ODST Reloaded restarts by itself when the update is in place." :
                      g_ui.prewarming ? L"This is done once for this PC. The game starts by itself when it is finished." :
                      g_ui.publishing ? L"Nearly there. Saving the game files." :
                                        L"This is done once. It can take a few minutes.",
                      60, 475, UI_W - 60, 515, DT_CENTER);
        }
        return;
    }

    if (screen == SCREEN_NOTES) {
        wchar_t heading[128];
        format_wide(heading, 128, L"What\u2019s new in %ls", g_ui.update_version);
        draw_text(dc, g_ui.font_heading, COL_TEXT, heading, 100, 150, UI_W - 100, 194, DT_CENTER | DT_END_ELLIPSIS);
        draw_notes(dc);
        return;
    }

    // One line says what matters most: a problem, else what the target under the pointer does, else a note
    // from the last thing done.
    const Widget *about = find_widget(g_ui.hover ? g_ui.hover : g_ui.focus_keys ? g_ui.focus : 0);
    const wchar_t *message = screen == SCREEN_START ? k_start_note : L"";
    COLORREF color = COL_TEXT;
    if (g_ui.profile_err[0]) {
        message = g_ui.profile_err;
        color = COL_ERR;
    } else if (err) {
        message = detail;
        color = COL_ERR;
    } else if (about && about->hint) {
        message = about->hint;
        color = COL_TITLE;
    } else if (detail[0]) {
        message = detail;
    }
    if (screen == SCREEN_READY) {
        // Nothing but "Play" and the version under it unless there is something to say, and then it is said
        // above the button.
        draw_version(dc);
        double y = 412;
        if (err) draw_text(dc, g_ui.font_heading, COL_TEXT, stage, 100, 352, UI_W - 100, 396, DT_CENTER | DT_END_ELLIPSIS);
        draw_text(dc, g_ui.font_text, color, message, 40, y - 20, UI_W - 40, y + 20, DT_CENTER | DT_END_ELLIPSIS);
    } else {
        draw_text(dc, g_ui.font_heading, COL_TEXT, err ? stage : L"Get started", 100, 174, UI_W - 100, 224,
                  DT_CENTER | DT_END_ELLIPSIS);
        draw_text(dc, g_ui.font_text, color, message, 40, 475, UI_W - 40, 515, DT_CENTER | DT_END_ELLIPSIS);
    }
}

static void paint_window(HWND hwnd) {
    PAINTSTRUCT ps;
    HDC dc = BeginPaint(hwnd, &ps);
    if (g_ui.back_dc && g_ui.bg_dc) {
        ui_render();
        BitBlt(dc, 0, 0, g_ui.width, g_ui.height, g_ui.back_dc, 0, 0, SRCCOPY);
    }
    EndPaint(hwnd, &ps);
}

// ---------------------------------------------------------------------------------------------------------------
// Input

// The gamertag is typed in place, where it is shown.
static void begin_name_edit(void) {
    if (g_ui.busy || !g_ui.edit_profile) return;
    g_ui.editing_name = 1;
    g_ui.profile_err[0] = 0;
    ui_refresh();
    g_ui.focus = IDC_EDIT_PROFILE;
    SetFocus(g_ui.edit_profile);
    SendMessageW(g_ui.edit_profile, EM_SETSEL, 0, -1);
}

// Leaves the field. With `keep`, what was typed becomes the gamertag; if it cannot be one the field stays
// open, the reason is shown, and 0 is returned.
static int end_name_edit(int keep) {
    if (!g_ui.editing_name) return 1;
    if (keep && !commit_selected_profile(g_ui.profile_err, 128)) {
        InvalidateRect(g_ui.hwnd, NULL, FALSE);
        return 0;
    }
    wchar_t name[64] = {0};
    MultiByteToWideChar(CP_UTF8, 0, g_cfg.profile_name[0] ? g_cfg.profile_name : "Player 1", -1, name, 63);
    g_ui.editing_name = 0;  // first: the field losing the keyboard below must not end the edit a second time
    SetWindowTextW(g_ui.edit_profile, name);
    g_ui.profile_err[0] = 0;
    ui_refresh();
    return 1;
}

static void show_profile_menu(HWND hwnd) {
    const Widget *link = find_widget(IDC_LNK_PROFILE);
    HMENU menu = link ? CreatePopupMenu() : NULL;
    if (!menu) return;
    for (int i = 0; i < g_cfg.profile_count; ++i) {
        wchar_t name[64] = {0};
        MultiByteToWideChar(CP_UTF8, 0, g_cfg.profiles[i], -1, name, 63);
        UINT flags = MF_STRING | (gamertag_ieq(g_cfg.profiles[i], g_cfg.profile_name) ? MF_CHECKED : 0);
        AppendMenuW(menu, flags, (UINT_PTR)(IDM_PROF_BASE + i), name);
    }
    AppendMenuW(menu, MF_SEPARATOR, 0, NULL);
    AppendMenuW(menu, MF_STRING, IDM_PROF_NEW, L"New gamertag...");
    POINT at = { ui_px(link->x0), ui_px(link->y1) };
    ClientToScreen(hwnd, &at);
    TrackPopupMenu(menu, TPM_LEFTALIGN | TPM_TOPALIGN, at.x, at.y, 0, hwnd, NULL);
    DestroyMenu(menu);
}

// Looking for a newer version happens on a thread of its own while the window stays in use: when the
// window opens, and when "Check for update" is clicked. Nothing is installed by it.
typedef struct {
    HWND window;
    UpdateFound found;
} UpdateLook;

static DWORD WINAPI update_check_proc(LPVOID param) {
    UpdateLook *look = param;
    int code = run_update_script(0, 1, 1, NULL, g_cfg.local_version, NULL, update_check_said, &look->found);
    if (!PostMessageW(look->window, WM_APP_CHECKED, (WPARAM)code, (LPARAM)look)) {
        free(look->found.notes);
        free(look);
    }
    return 0;
}

static void start_update_check(int asked) {
    if (g_ui.update_check || g_ui.busy || !g_ui.can_update || g_ui.update_version[0]) return;
    g_ui.update_check = asked ? 2 : 1;
    if (asked) ui_set_status(-1, 0, L"", L"");
    UpdateLook *look = calloc(1, sizeof(*look));
    HANDLE thread = NULL;
    if (look) {
        look->window = g_ui.hwnd;
        thread = CreateThread(NULL, 0, update_check_proc, look, 0, NULL);
    }
    if (thread) {
        CloseHandle(thread);
    } else {
        free(look);
        g_ui.update_check = 0;
        if (asked) ui_set_status(-1, 0, L"", L"The update check could not start.");
    }
    ui_refresh();
}

static int end_name_edit(int keep);

// The Version box opens a list of what this copy can follow.
static void show_version_menu(HWND hwnd) {
    const Widget *box = find_widget(IDC_SEL_VERSION);
    HMENU menu = box ? CreatePopupMenu() : NULL;
    if (!menu) return;
    AppendMenuW(menu, MF_STRING | (follows_beta() ? 0 : MF_CHECKED), IDM_CHAN_RELEASE, L"Release");
    AppendMenuW(menu, MF_STRING | (follows_beta() ? MF_CHECKED : 0), IDM_CHAN_BETA, L"Beta");
    POINT at = { ui_px(box->x0), ui_px(box->y1) + 2 };
    ClientToScreen(hwnd, &at);
    TrackPopupMenu(menu, TPM_LEFTALIGN | TPM_TOPALIGN, at.x, at.y, 0, hwnd, NULL);
    DestroyMenu(menu);
}

// Another version was chosen in the Version box. This copy follows it from now on, and what it has that this
// copy does not (the newest beta build, or the release) is looked for and installed straight away.
static void choose_version(int beta) {
    if (g_ui.busy || follows_beta() == beta) return;
    end_name_edit(0);
    g_cfg.channel = beta ? CHANNEL_BETA : CHANNEL_RELEASE;
    save_launcher_prefs();
    // Whatever was on offer belonged to the version followed until now.
    g_ui.update_version[0] = 0;
    free(g_ui.update_notes);
    g_ui.update_notes = NULL;
    g_ui.notes_open = 0;
    g_ui.switching = 1;
    if (g_ui.update_check) {
        g_ui.look_again = 1;  // a look for the old version is under way: this one starts when it is over
        ui_set_status(-1, 0, L"", L"");
        ui_refresh();
    } else {
        start_update_check(1);
    }
}

// "Update available": the updater downloads the new version (which can be cancelled) and installs it, on
// a thread of its own, and the window shows how far it is.
static DWORD WINAPI update_install_proc(LPVOID param) {
    (void)param;
    wchar_t name[64];
    format_wide(name, 64, L"Local\\OdstUpdateCancel-%lu", GetCurrentProcessId());
    wchar_t script[PATH_CAP], version[128] = {0};
    int code = 12;
    if (!repair_mode || write_repair_script(script, version)) {
        code = run_update_script(1, 1, 0, repair_mode ? script : NULL, repair_mode ? version : g_cfg.local_version,
                                 g_ui.update_cancel ? name : NULL, update_install_said, NULL);
        if (repair_mode) DeleteFileW(script);
    }
    PostMessageW(g_ui.hwnd, WM_APP_UPDATED, (WPARAM)code, 0);
    return 0;
}

static void start_update_install(void) {
    if (g_ui.busy || (!g_ui.upgrade_reloaded && !repair_mode && !g_ui.update_version[0])) return;
    end_name_edit(0);
    wchar_t name[64], stage[128];
    format_wide(name, 64, L"Local\\OdstUpdateCancel-%lu", GetCurrentProcessId());
    if (g_ui.upgrade_reloaded) wcscpy(stage, L"Upgrading to Halo Reloaded");
    else if (repair_mode) wcscpy(stage, L"Repair game files");
    else format_wide(stage, 128, L"Updating to %ls", g_ui.update_version);
    g_ui.update_cancel = CreateEventW(NULL, TRUE, FALSE, name);
    g_ui.notes_open = 0;
    g_ui.busy = 1;
    g_ui.updating = UPDATE_STARTING;
    ui_set_status(0, 0, stage, repair_mode ? L"Checking installed program files..." : L"Starting the download");
    ui_refresh();
    HANDLE thread = CreateThread(NULL, 0, update_install_proc, NULL, 0, NULL);
    if (!thread) {
        if (g_ui.update_cancel) CloseHandle(g_ui.update_cancel);
        g_ui.update_cancel = NULL;
        g_ui.busy = 0;
        g_ui.updating = UPDATE_IDLE;
        g_ui.upgrade_reloaded = 0;
        ui_set_status(0, 0, L"", repair_mode ? L"The repair could not start." : L"The update could not start.");
        repair_mode = REPAIR_NONE;
        ui_refresh();
        return;
    }
    CloseHandle(thread);
}

// What a file or folder given to the launcher is, and the setup it starts.
static void accept_media(const wchar_t *path) {
    wchar_t reason[256] = {0};
    if (dir_exists(path)) {
        if (!validate_odst_disc_dir(g_cfg.disc_path, path, reason, 256)) {
            ui_set_status(0, 1, L"That is not a Halo 3: ODST disc folder",
                          reason[0] ? reason : L"The folder must contain default.xex, maps\\mainmenu.map and maps\\h100.map.");
            ui_refresh();
            return;
        }
        g_cfg.iso_path[0] = 0;
        g_cfg.reextract = 0;
    } else if (file_exists(path)) {
        if (!validate_odst_iso(path, reason, 256)) {
            ui_set_status(0, 1, L"That file is not a Halo 3: ODST disc", reason);
            ui_refresh();
            return;
        }
        wcsncpy(g_cfg.iso_path, path, PATH_CAP - 1);
        g_cfg.disc_path[0] = 0;
        g_cfg.reextract = 1;
    } else {
        return;
    }
    commit_selected_profile(NULL, 0);
    start_setup_worker();
}

// "Xbox 360 shaders": building the shaders from the disc, or using the ready-made ones. Turning it on builds
// them now if they are not built yet.
static void toggle_original_shaders(void) {
    if (g_ui.busy || g_cfg.custom_shader_pack || !bundled_performance_pack(NULL, 0)) return;
    g_cfg.original_shaders = !g_cfg.original_shaders;
    save_launcher_prefs();
    if (g_cfg.original_shaders && select_setup_disc() && !managed_pack_current()) {
        g_ui.original_compile_job = 1;
        start_setup_worker();
        return;
    }
    g_ui.ready_to_play = check_setup_ready(NULL, 0);
    ui_set_status(0, 0, L"", L"");
    ui_refresh();
}

static void move_focus(int step) {
    int at = -1;
    for (int i = 0; i < g_widget_count; ++i)
        if (g_widgets[i].id == g_ui.focus) at = i;
    if (!g_widget_count) return;
    for (int tries = 0; tries < g_widget_count; ++tries) {
        at = at < 0 ? (step > 0 ? 0 : g_widget_count - 1) : (at + step + g_widget_count) % g_widget_count;
        if (!g_widgets[at].passive) break;
    }
    if (g_widgets[at].passive) return;
    int id = g_widgets[at].id;
    // Moving off the gamertag field ends the edit, which lays the window out again; so the id is kept, not the place.
    if (id == IDC_EDIT_PROFILE) {
        SetFocus(g_ui.edit_profile);
        SendMessageW(g_ui.edit_profile, EM_SETSEL, 0, -1);
    } else {
        SetFocus(g_ui.hwnd);
    }
    g_ui.focus = find_widget(id) ? id : 0;
    g_ui.focus_keys = 1;
    InvalidateRect(g_ui.hwnd, NULL, FALSE);
}

// Keys are read before the window sees them, so they work the same with the gamertag field in use.
// Returns nonzero when the key was used.
static int ui_key(const MSG *m) {
    if (m->hwnd != g_ui.hwnd && m->hwnd != g_ui.edit_profile) return 0;
    int typing = m->hwnd != g_ui.hwnd;
    switch (m->wParam) {
    case VK_TAB:
        move_focus(GetKeyState(VK_SHIFT) < 0 ? -1 : 1);
        return 1;
    case VK_PRIOR:
    case VK_NEXT:
        if (ui_screen() != SCREEN_NOTES) return 0;
        g_ui.notes_scroll += (m->wParam == VK_NEXT ? 1 : -1) * ui_px(NOTES_Y1 - NOTES_Y0 - 40);
        InvalidateRect(g_ui.hwnd, NULL, FALSE);
        return 1;
    case VK_LEFT:
    case VK_UP:
    case VK_RIGHT:
    case VK_DOWN:
        if (typing) return 0;
        // Up and down move through the release notes while they are on screen.
        if (ui_screen() == SCREEN_NOTES && (m->wParam == VK_UP || m->wParam == VK_DOWN)) {
            g_ui.notes_scroll += (m->wParam == VK_DOWN ? 1 : -1) * ui_px(40);
            InvalidateRect(g_ui.hwnd, NULL, FALSE);
            return 1;
        }
        move_focus(m->wParam == VK_LEFT || m->wParam == VK_UP ? -1 : 1);
        return 1;
    case VK_SPACE:
        if (typing || !g_ui.focus || !g_ui.focus_keys) return 0;
        SendMessageW(g_ui.hwnd, WM_COMMAND, MAKEWPARAM(g_ui.focus, 0), 0);
        return 1;
    case VK_RETURN:
        if (typing) end_name_edit(1);
        else if (g_ui.focus && g_ui.focus_keys) SendMessageW(g_ui.hwnd, WM_COMMAND, MAKEWPARAM(g_ui.focus, 0), 0);
        else if (ui_screen() == SCREEN_READY) SendMessageW(g_ui.hwnd, WM_COMMAND, MAKEWPARAM(IDC_BTN_PLAY, 0), 0);
        return 1;
    case VK_ESCAPE:
        if (g_ui.editing_name) {
            end_name_edit(0);
        } else if (ui_screen() == SCREEN_NOTES) {
            g_ui.notes_open = 0;
            ui_refresh();
        } else if (!g_ui.busy) {
            PostMessageW(g_ui.hwnd, WM_CLOSE, 0, 0);
        }
        return 1;
    }
    return 0;
}

static LRESULT CALLBACK setup_wnd_proc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    switch (msg) {
    case WM_PAINT:
        paint_window(hwnd);
        return 0;

    case WM_ERASEBKGND:
        return 1;

    case WM_CTLCOLORSTATIC: // a field that cannot be changed just now asks with this one
    case WM_CTLCOLOREDIT:
        SetTextColor((HDC)wp, COL_TEXT);
        SetBkColor((HDC)wp, COL_FIELD);
        return (LRESULT)g_ui.brush_input;

    case WM_SETCURSOR:
        if (LOWORD(lp) == HTCLIENT && (HWND)wp == hwnd) {
            SetCursor(g_ui.hover ? g_ui.cursor_hand : g_ui.cursor_arrow);
            return TRUE;
        }
        break;

    case WM_MOUSEMOVE: {
        POINT pt = { (short)LOWORD(lp), (short)HIWORD(lp) };
        int over = widget_at(pt);
        if (over != g_ui.hover) {
            g_ui.hover = over;
            InvalidateRect(hwnd, NULL, FALSE);
        }
        TRACKMOUSEEVENT track = { sizeof(track), TME_LEAVE, hwnd, 0 };
        TrackMouseEvent(&track);
        return 0;
    }

    case WM_MOUSEWHEEL:
        if (ui_screen() == SCREEN_NOTES) {
            g_ui.notes_scroll -= (short)HIWORD(wp) * ui_px(54) / WHEEL_DELTA;
            InvalidateRect(hwnd, NULL, FALSE);
        }
        return 0;

    case WM_MOUSELEAVE:
        if (g_ui.hover) {
            g_ui.hover = 0;
            InvalidateRect(hwnd, NULL, FALSE);
        }
        return 0;

    case WM_LBUTTONDOWN: {
        POINT pt = { (short)LOWORD(lp), (short)HIWORD(lp) };
        const Widget *field = find_widget(IDC_EDIT_PROFILE);
        // The frame around the gamertag is part of the field: a click on it carries on typing.
        if (field && pt.x >= ui_px(field->x0) && pt.x <= ui_px(field->x1) && pt.y >= ui_px(field->y0) &&
            pt.y <= ui_px(field->y1)) {
            SetFocus(g_ui.edit_profile);
            return 0;
        }
        // The keyboard moves first: taking it from the gamertag field ends the edit and lays the window out again.
        SetFocus(hwnd);
        g_ui.hover = g_ui.pressed = widget_at(pt);
        g_ui.focus = 0;
        g_ui.focus_keys = 0;
        InvalidateRect(hwnd, NULL, FALSE);
        SetCapture(hwnd);
        return 0;
    }

    case WM_LBUTTONUP: {
        POINT pt = { (short)LOWORD(lp), (short)HIWORD(lp) };
        int id = g_ui.pressed;
        g_ui.pressed = 0;
        ReleaseCapture();
        InvalidateRect(hwnd, NULL, FALSE);
        if (id && id == widget_at(pt)) SendMessageW(hwnd, WM_COMMAND, MAKEWPARAM(id, 0), 0);
        return 0;
    }

    case WM_DROPFILES: {
        HDROP drop = (HDROP)wp;
        wchar_t path[PATH_CAP] = {0};
        if (!g_ui.busy) {
            if (DragQueryFileW(drop, 0, NULL, 0) >= PATH_CAP) {
                ui_set_status(0, 1, L"That path is too long", L"Choose a file or folder with a path shorter than 2048 characters.");
                ui_refresh();
            } else if (DragQueryFileW(drop, 0, path, PATH_CAP) > 0) {
                accept_media(path);
            }
        }
        DragFinish(drop);
        return 0;
    }

    case WM_COMMAND: {
        int id = LOWORD(wp);
        if (id == IDC_EDIT_PROFILE) {
            if (HIWORD(wp) == EN_CHANGE) g_ui.profile_err[0] = 0;
            if (HIWORD(wp) == EN_SETFOCUS) g_ui.focus = IDC_EDIT_PROFILE;
            // Clicking away keeps what was typed, as pressing Enter does.
            if (HIWORD(wp) == EN_KILLFOCUS) end_name_edit(1);
            InvalidateRect(hwnd, NULL, FALSE);
            return 0;
        }
        if (id >= IDM_PROF_BASE && id < IDM_PROF_BASE + g_cfg.profile_count) {
            wchar_t name[64] = {0};
            snprintf(g_cfg.profile_name, sizeof(g_cfg.profile_name), "%s", g_cfg.profiles[id - IDM_PROF_BASE]);
            MultiByteToWideChar(CP_UTF8, 0, g_cfg.profile_name, -1, name, 63);
            if (g_ui.edit_profile) SetWindowTextW(g_ui.edit_profile, name);
            g_ui.profile_err[0] = 0;
            save_launcher_prefs();
            InvalidateRect(hwnd, NULL, FALSE);
            return 0;
        }
        if (id == IDM_PROF_NEW) {
            begin_name_edit();
            return 0;
        }
        if (id == IDM_CHAN_RELEASE || id == IDM_CHAN_BETA) {
            choose_version(id == IDM_CHAN_BETA);
            return 0;
        }
        if (id == IDC_BTN_CANCEL) {
            if (g_ui.busy) PostMessageW(hwnd, WM_CLOSE, 0, 0);
            return 0;
        }
        if (g_ui.busy || !find_widget(id)) return 0;
        switch (id) {
        case IDC_LNK_PROFILE:
            // With other gamertags saved on this PC there is a choice to make first.
            if (g_ui.editing_name) end_name_edit(1);
            else if (g_cfg.profile_count > 1) show_profile_menu(hwnd);
            else begin_name_edit();
            return 0;
        case IDC_BTN_RELOADED:
            if (g_ui.update_check || repair_mode || g_ui.switching) {
                ui_set_status(-1, 0, L"", L"Wait for the current update check to finish, then try again.");
                return 0;
            }
            if (g_ui.editing_name && !end_name_edit(1)) return 0;
            if (MessageBoxW(hwnd,
                L"Install or open Halo Reloaded for this user and link existing Halo 3 and ODST installations?\n\n"
                L"Profiles, settings and saves stay in place. The new launcher updates itself automatically. "
                L"You can turn this off in its menu.",
                L"Upgrade to Halo Reloaded", MB_YESNO | MB_ICONQUESTION | MB_DEFBUTTON2) == IDYES) {
                g_ui.upgrade_reloaded = 1;
                start_update_install();
            }
            return 0;
        case IDC_LNK_UPDATE:
            start_update_check(1);
            return 0;
        case IDC_SEL_VERSION:
            show_version_menu(hwnd);
            return 0;
        case IDC_BTN_UPDATE:
            start_update_install();
            return 0;
        case IDC_LNK_NOTES:
            // "What's new" and, on that screen, "Back".
            g_ui.notes_open = !g_ui.notes_open;
            g_ui.notes_scroll = 0;
            ui_refresh();
            return 0;
        case IDC_BTN_ISO:
        case IDC_BTN_FOLDER:
        case IDC_BTN_PLAY:
            if (!end_name_edit(1) || !commit_selected_profile(g_ui.profile_err, 128)) {
                InvalidateRect(hwnd, NULL, FALSE);
                return 0;
            }
            if (id == IDC_BTN_ISO) {
                pick_iso_file(hwnd);
            } else if (id == IDC_BTN_FOLDER) {
                pick_disc_folder(hwnd);
            } else {
                // The shaders are warmed up for this PC first. The window closes and the game starts when that
                // is over; it is shown here only if it takes a while.
                ui_set_status(0, 0, L"", L"");
                start_prewarm();
                ui_refresh();
            }
            return 0;
        case IDC_BTN_REPAIR:
            end_name_edit(0);
            begin_repair(REPAIR_SCAN);
            if (!externally_managed() && FindResourceW(NULL, MAKEINTRESOURCEW(102), RT_RCDATA)) {
                start_update_install();
            } else if (!game_binary_present()) {
                begin_repair(REPAIR_NONE);
                ui_set_status(0, 1, L"Missing program files", L"Reinstall the ODST Reloaded application, then run Repair game files again.");
                ui_refresh();
            } else start_setup_worker();
            return 0;
        case IDC_BTN_REBUILD:
            // On the start screen this finishes a setup that stopped part-way; nothing needs forcing there.
            if (g_ui.ready_to_play) g_cfg.rebuild_shaders = 1;
            start_setup_worker();
            return 0;
        case IDC_BTN_DATA:
            ensure_dir_recursive(g_cfg.data_dir);
            ShellExecuteW(hwnd, L"open", g_cfg.data_dir, NULL, NULL, SW_SHOWNORMAL);
            return 0;
        case IDC_CHK_SKIP:
            g_cfg.skip_launcher = !g_cfg.skip_launcher;
            save_launcher_prefs();
            ui_refresh();
            return 0;
        case IDC_CHK_ORIGINAL:
            toggle_original_shaders();
            return 0;
        }
        break;
    }

    case WM_APP_PROGRESS:
        EnterCriticalSection(&g_ui.lock);
        g_ui.progress_pending = 0;
        LeaveCriticalSection(&g_ui.lock);
        // The shader warm-up is shown once it reports how far it has got.
        if (g_ui.prewarming && !g_ui.prewarm_visible) {
            g_ui.prewarm_visible = 1;
            ui_refresh();
        }
        InvalidateRect(hwnd, NULL, FALSE);
        return 0;

    case WM_APP_LAYOUT:
        ui_refresh();
        return 0;

    case WM_APP_CHECKED: {
        // A look for a newer version is over. One that was not asked for says nothing unless it found one.
        UpdateLook *look = (UpdateLook *)lp;
        UpdateFound *found = look ? &look->found : NULL;
        int asked = g_ui.update_check == 2, switching = g_ui.switching;
        g_ui.update_check = 0;
        g_ui.switching = 0;
        if (g_ui.look_again) {
            // Another version was chosen meanwhile: what this look found is about the old one.
            g_ui.look_again = 0;
            if (found) free(found->notes);
            free(look);
            g_ui.switching = 1;
            start_update_check(1);
            return 0;
        }
        if (wp == 20 && found && found->version[0]) {
            wcscpy(g_ui.update_version, found->version);
            free(g_ui.update_notes);
            g_ui.update_notes = found->notes;
            found->notes = NULL;
        } else if (asked && !g_ui.busy) {
            const wchar_t *said =
                          wp == 0  ? L"You have the latest version." :
                          wp == 13 ? L"This is a test build, so it does not update itself." :
                          wp == 11 ? L"Could not check for an update. Is this PC connected to the internet?" :
                                     L"The update check did not work. Try again later.";
            if (switching && wp == 0)
                said = follows_beta() ? L"This PC follows the beta now. It gets the next beta build as soon as there is one."
                                      : L"This PC follows the releases now.";
            else if (switching && wp == 11)
                said = L"The new version could not be reached. Is this PC connected to the internet? It is tried again next time.";
            ui_set_status(-1, 0, L"", said);
        }
        if (found) free(found->notes);
        free(look);
        // A version chosen in the Version box is installed without being asked for a second time.
        if (switching && g_ui.update_version[0] && !g_ui.busy) start_update_install();
        ui_refresh();
        return 0;
    }

    case WM_APP_UPDATED:
        g_ui.busy = 0;
        g_ui.updating = UPDATE_IDLE;
        if (g_ui.update_cancel) CloseHandle(g_ui.update_cancel);
        g_ui.update_cancel = NULL;
        if (g_ui.upgrade_reloaded) {
            g_ui.upgrade_reloaded = 0;
            if (wp == 23) {
                g_ui.launch_after_ui = 0;
                PostMessageW(hwnd, WM_CLOSE, 0, 0);
            } else {
                ui_set_status(0, wp != 14, L"", wp == 14 ? L"Upgrade cancelled." :
                    L"Upgrade unavailable. Close Halo Reloaded, check your connection and try again.");
                ui_refresh();
            }
            return 0;
        }
        if (repair_mode) {
            if (wp == 10 || wp == 21) {
                // The same release is still running. Re-read any restored ABI stamp.
                if (wp == 10) {
                    repair_program_restored = 1;
                    wchar_t path[PATH_CAP];
                    if (join_path(path, PATH_CAP, g_cfg.here_dir, L"SHADER_ABI"))
                        read_small_text_file(path, g_cfg.shader_abi, 64);
                    if (join_path(path, PATH_CAP, g_cfg.here_dir, L"VERSION"))
                        read_small_text_file(path, g_cfg.local_version, 128);
                    g_ui.can_update = updater_path(path);
                }
                start_setup_worker();
            } else {
                repair_mode = REPAIR_NONE;
                ui_set_status(0, wp != 14, L"Repair could not finish",
                    wp == 14 ? L"Repair cancelled." :
                    wp == 11 ? L"Could not download replacement files. Check your connection and try again." :
                               L"Could not restore the program files. Close the game and try again.");
                ui_refresh();
            }
            return 0;
        }
        // A newer version is in place: start it, with this window showing again. That call only comes back
        // if the new launcher could not be started.
        if (wp == 10) relaunch_after_update(L"--setup");
        // Nothing newer after all (it was installed some other way meanwhile): the offer goes.
        if (wp == 0 || wp == 10) g_ui.update_version[0] = 0;
        ui_set_status(0, 0, L"",
                      wp == 10 ? L"The update is installed. Close this window and start ODST Reloaded again." :
                      wp == 11 ? L"The update could not be downloaded. Is this PC connected to the internet?" :
                      wp == 12 ? L"The update could not be installed. Nothing was changed. Try again later." :
                      wp == 13 ? L"This is a test build, so it does not update itself." :
                      wp == 14 ? L"The update was cancelled. Nothing was changed." :
                      wp == 0  ? L"You have the latest version." :
                                 L"The update did not work. Try again later.");
        ui_refresh();
        return 0;

    case WM_APP_DONE:
        if (g_ui.worker_thread) {
            WaitForSingleObject(g_ui.worker_thread, 2000);
            CloseHandle(g_ui.worker_thread);
            g_ui.worker_thread = NULL;
        }
        g_ui.busy = 0;
        g_ui.publishing = 0;
        // The shader warm-up is over: the game starts. A warm-up cancelled from the ready screen goes back to
        // it; one that opened this window by itself (the launcher is skipped) closes it, and nothing starts.
        if (g_ui.prewarming) {
            if (g_ui.cancel_requested && !g_ui.prewarm_window) {
                g_ui.prewarming = g_ui.prewarm_visible = g_ui.prewarm_finished = 0;
                if (g_ui.prewarm_progress) CloseHandle(g_ui.prewarm_progress);
                g_ui.prewarm_progress = NULL;
                SetEnvironmentVariableW(L"ODST_PREWARM_ONLY", NULL);
                InterlockedExchange(&g_ui.cancel_requested, 0);
                ui_set_status(0, 0, L"", L"Cancelled. Press Play to start again.");
                ui_refresh();
                return 0;
            }
            g_ui.launch_after_ui = !g_ui.cancel_requested;
            DestroyWindow(hwnd);
            return 0;
        }
        if (!wp) {
            // Nothing was saved, so forget what was asked for: the game that was here before is still good.
            g_cfg.iso_path[0] = 0;
            g_cfg.reextract = 0;
            g_cfg.rebuild_shaders = 0;
            if (!is_valid_disc_dir(g_cfg.disc_path)) g_cfg.disc_path[0] = 0;
            // Xbox 360 shaders that were never built are not chosen after all.
            if (g_ui.original_compile_job && !managed_pack_current()) {
                g_cfg.original_shaders = 0;
                save_launcher_prefs();
            }
        }
        g_ui.original_compile_job = 0;
        g_ui.ready_to_play = game_binary_present() && check_setup_ready(NULL, 0);
        if (repair_mode) {
            int needs_disc = repair_request == REPAIR_DISC;
            begin_repair(REPAIR_NONE);
            if (needs_disc) {
                ui_refresh();
                if (MessageBoxW(hwnd, g_ui.detail_text, L"Repair game files", MB_OKCANCEL | MB_ICONINFORMATION) == IDOK) {
                    begin_repair(REPAIR_DISC);
                    pick_iso_file(hwnd);
                    if (!g_ui.busy) begin_repair(REPAIR_NONE);
                }
            }
        }
        ui_refresh();
        return 0;

    case WM_CLOSE:
        // A download can be stopped; the updater does that itself, tidily. An update that has begun
        // replacing files is left to finish.
        if (g_ui.updating) {
            if (g_ui.updating == UPDATE_DOWNLOADING && g_ui.update_cancel) {
                SetEvent(g_ui.update_cancel);
                ui_set_status(-1, 0, NULL, L"Cancelling");
            }
            return 0;
        }
        if (g_ui.busy) {
            EnterCriticalSection(&g_ui.lock);
            if (!g_ui.publishing) {
                InterlockedExchange(&g_ui.cancel_requested, 1);
                if (g_ui.active_child) TerminateProcess(g_ui.active_child, 1);
            }
            LeaveCriticalSection(&g_ui.lock);
            return 0;
        }
        DestroyWindow(hwnd);
        return 0;

    case WM_DESTROY:
        PostQuitMessage(0);
        return 0;
    }
    return DefWindowProcW(hwnd, msg, wp, lp);
}

// ---------------------------------------------------------------------------------------------------------------
// The window

static HFONT ui_font(double size, int weight, const wchar_t *face) {
    return CreateFontW(-ui_px(size), 0, 0, 0, weight, 0, 0, 0, DEFAULT_CHARSET, 0, 0, CLEARTYPE_QUALITY, 0, face);
}

// A font that ships with the game, in bin\fonts, used from a copy in memory: a font opened as a file stays
// open, and an update could not then replace the folder it is in. NULL when the file is not there.
static HANDLE ui_load_font(const wchar_t *file) {
    wchar_t font_path[PATH_CAP];
    HANDLE loaded = NULL;
    if (!join_path(font_path, PATH_CAP, g_cfg.bin_dir, file)) return NULL;
    HANDLE font_file = CreateFileW(font_path, GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_DELETE, NULL, OPEN_EXISTING, 0, NULL);
    if (font_file == INVALID_HANDLE_VALUE) return NULL;
    DWORD font_size = GetFileSize(font_file, NULL), font_read = 0, font_count = 0;
    void *font_data = font_size && font_size < 16u * 1024 * 1024 ? malloc(font_size) : NULL;
    if (font_data && ReadFile(font_file, font_data, font_size, &font_read, NULL) && font_read == font_size)
        loaded = AddFontMemResourceEx(font_data, font_size, NULL, &font_count);
    free(font_data);
    CloseHandle(font_file);
    return loaded;
}

#ifndef ODST_RELEASE_BUILD
// Development: ODST_LAUNCHER_PREVIEW shows a screen without doing any setup. It is a list of words:
// start, work, ready, error, hover=<id>, keys, profiles, skip, original, edit, noupdate, looking, checked,
// update, notes, starting, downloading, installing, prewarm, launching, beta. With ODST_LAUNCHER_SHOT=<file.bmp>
// the screen is written to that file and the launcher exits without showing a window.
static int ui_preview(void) {
    wchar_t words[256] = {0}, shot[PATH_CAP] = {0};
    if (!GetEnvironmentVariableW(L"ODST_LAUNCHER_PREVIEW", words, 256)) return 0;
    g_ui.ready_to_play = wcsstr(words, L"ready") != NULL;
    g_ui.updating = wcsstr(words, L"starting") ? UPDATE_STARTING : wcsstr(words, L"downloading") ? UPDATE_DOWNLOADING :
                    wcsstr(words, L"installing") ? UPDATE_INSTALLING : UPDATE_IDLE;
    g_ui.update_check = wcsstr(words, L"looking") ? 2 : 0;
    if (wcsstr(words, L"update") && !wcsstr(words, L"noupdate")) {
        static const wchar_t sample[] =
            L"Launcher\n• A new look, the same as Halo 3 Reloaded's, in ODST's colours\n"
            L"• Updates are downloaded and installed here, and ODST Reloaded restarts by itself\n\n"
            L"Online\n• Firefight and Campaign matchmaking on Halo 3 Online\n\n"
            L"A long line to show how the text wraps when a paragraph in the release notes is wider than the area it "
            L"is shown in, which will happen with most release notes that are written as sentences and not as lists.\n\n"
            L"More\n• One\n• Two\n• Three\n• Four\n• Five\n• Six\n• Seven\n• Eight\n• Nine\n"
            L"• Ten\n• Eleven\n• Twelve";
        wcscpy(g_ui.update_version, L"v0.2.0");
        g_ui.update_notes = malloc(sizeof(sample));
        if (g_ui.update_notes) memcpy(g_ui.update_notes, sample, sizeof(sample));
        g_ui.notes_open = wcsstr(words, L"notes") != NULL;
        const wchar_t *scroll = wcsstr(words, L"scroll=");
        if (scroll) g_ui.notes_scroll = _wtoi(scroll + 7);
    }
    g_ui.prewarming = wcsstr(words, L"prewarm") != NULL || wcsstr(words, L"launching") != NULL;
    g_ui.prewarm_visible = wcsstr(words, L"prewarm") != NULL;
    g_ui.busy = g_ui.updating || g_ui.prewarming || wcsstr(words, L"work") != NULL;
    g_ui.editing_name = wcsstr(words, L"edit") != NULL;
    g_ui.can_update = wcsstr(words, L"noupdate") == NULL;
    g_cfg.skip_launcher = wcsstr(words, L"skip") != NULL;
    g_cfg.original_shaders = wcsstr(words, L"original") != NULL;
    g_cfg.channel = wcsstr(words, L"beta") ? CHANNEL_BETA : CHANNEL_RELEASE;
    if (wcsstr(words, L"profiles")) {
        add_profile_unique("Rookie");
        add_profile_unique("Buck");
    }
    if (g_ui.updating == UPDATE_STARTING) ui_set_status(0, 0, L"Updating to v0.2.0", L"Starting the download");
    else if (g_ui.updating == UPDATE_DOWNLOADING) ui_set_status(37, 0, L"Updating to v0.2.0", L"Downloading (51 of 138 MB)");
    else if (g_ui.updating) ui_set_status(96, 0, L"Updating to v0.2.0", L"Installing");
    else if (g_ui.prewarm_visible) ui_set_status(23, 0, L"Optimizing Shaders", L"Preparing graphics for this device (931 / 4,053)...");
    else if (g_ui.busy && !g_ui.prewarming) ui_set_status(42, 0, L"Compiling Vulkan Shaders", L"Reading Halo 3: ODST map files...");
    else if (wcsstr(words, L"checked")) ui_set_status(0, 0, L"", L"You have the latest version.");
    else if (wcsstr(words, L"error")) ui_set_status(0, 1, L"That file is not a Halo 3: ODST disc",
                                                     L"Not a valid Halo 3: ODST Campaign Disc 1 ISO (missing maps/h100.map).");
    else ui_set_status(0, 0, L"", L"");
    ui_refresh();
    const wchar_t *hover = wcsstr(words, L"hover=");
    if (hover) g_ui.hover = _wtoi(hover + 6);
    if (wcsstr(words, L"keys")) {
        g_ui.focus = g_ui.hover;
        g_ui.hover = 0;
        g_ui.focus_keys = 1;
    }
    if (!GetEnvironmentVariableW(L"ODST_LAUNCHER_SHOT", shot, PATH_CAP)) return 0;

    ui_render();
    BITMAPFILEHEADER file;
    BITMAPINFOHEADER info;
    DWORD bytes = (DWORD)g_ui.width * (DWORD)g_ui.height * 4;
    ZeroMemory(&file, sizeof(file));
    ZeroMemory(&info, sizeof(info));
    file.bfType = 0x4D42;
    file.bfOffBits = sizeof(file) + sizeof(info);
    file.bfSize = file.bfOffBits + bytes;
    info.biSize = sizeof(info);
    info.biWidth = g_ui.width;
    info.biHeight = -g_ui.height;
    info.biPlanes = 1;
    info.biBitCount = 32;
    // GDI leaves the fourth byte of a pixel at 0, which a picture viewer reads as fully transparent.
    for (DWORD i = 0; i < bytes / 4; ++i) g_ui.back_bits[i] |= 0xFF000000u;
    FILE *f = _wfopen(shot, L"wb");
    if (f) {
        fwrite(&file, sizeof(file), 1, f);
        fwrite(&info, sizeof(info), 1, f);
        fwrite(g_ui.back_bits, 1, bytes, f);
        fclose(f);
    }
    return 1;
}
#endif

// Opens the window and runs it until it closes. Returns nonzero when the game is to be started. When the
// shaders are being warmed up already (the launcher was skipped and the warm-up is taking a while), the
// window shows only that, and closes by itself when it is over.
static int run_setup_gui(HINSTANCE hInst, int auto_start) {
    CoInitializeEx(NULL, COINIT_APARTMENTTHREADED);
    gdip_load();
    g_ui.prewarm_window = g_ui.prewarming;
    if (g_ui.prewarm_window) g_ui.prewarm_visible = 1;

    // The window is sized for the display's scale, and made smaller if the screen could not hold it.
    HDC screen = GetDC(NULL);
    g_ui.scale = (screen ? GetDeviceCaps(screen, LOGPIXELSX) : 96) / 96.0;
    if (screen) ReleaseDC(NULL, screen);
    RECT work = { 0, 0, GetSystemMetrics(SM_CXSCREEN), GetSystemMetrics(SM_CYSCREEN) };
    SystemParametersInfoW(SPI_GETWORKAREA, 0, &work, 0);
    double fit_w = (work.right - work.left) * 0.96 / UI_W, fit_h = (work.bottom - work.top) * 0.92 / UI_H;
    if (g_ui.scale > fit_w) g_ui.scale = fit_w;
    if (g_ui.scale > fit_h) g_ui.scale = fit_h;
#ifndef ODST_RELEASE_BUILD
    wchar_t scale_text[16];
    if (GetEnvironmentVariableW(L"ODST_LAUNCHER_SCALE", scale_text, 16)) g_ui.scale = _wtof(scale_text);
#endif
    if (g_ui.scale < 0.5) g_ui.scale = 0.5;
    g_ui.width = ui_px(UI_W);
    g_ui.height = ui_px(UI_H);

    g_ui.brush_input = CreateSolidBrush(COL_FIELD);
    g_ui.cursor_arrow = LoadCursorW(NULL, IDC_ARROW);
    g_ui.cursor_hand = LoadCursorW(NULL, IDC_HAND);
    g_ui.icon_big = (HICON)LoadImageW(hInst, MAKEINTRESOURCEW(IDI_ODST), IMAGE_ICON, ui_px(48), ui_px(48), LR_DEFAULTCOLOR);
    g_ui.icon_small = (HICON)LoadImageW(hInst, MAKEINTRESOURCEW(IDI_ODST), IMAGE_ICON, ui_px(16), ui_px(16), LR_DEFAULTCOLOR);

    // Lato and the game's own Conduit and TV Nord ship with the game. Without a file the window falls back
    // to the system's own font.
    HANDLE lato = ui_load_font(L"fonts\\Lato-Regular.ttf");
    HANDLE conduit = ui_load_font(L"fonts\\halo3.otf");
    HANDLE tvnord = ui_load_font(L"fonts\\halo3_tvnord.otf");
    const wchar_t *face = lato ? L"Lato" : L"Segoe UI";
    const wchar_t *face_name = conduit ? L"Halo 3 Conduit" : face;
    const wchar_t *face_label = tvnord ? L"Halo 3 TV Nord" : face;
    g_ui.font_title   = ui_font(20, FW_NORMAL, face_label);
    g_ui.font_version = ui_font(14, FW_NORMAL, face_label);
    g_ui.font_label   = ui_font(14.5, FW_NORMAL, face_label);
    g_ui.font_heading = ui_font(22, FW_NORMAL, face);
    g_ui.font_card    = ui_font(18, FW_NORMAL, face);
    g_ui.font_text    = ui_font(14, FW_NORMAL, face);
    g_ui.font_small   = ui_font(14, FW_NORMAL, face);
    g_ui.font_name    = ui_font(19, FW_NORMAL, face_name);
    g_ui.font_play    = ui_font(27, FW_NORMAL, face);
    g_ui.font_avatar  = ui_font(24, FW_BOLD, face);

    WNDCLASSEXW wc;
    ZeroMemory(&wc, sizeof(wc));
    wc.cbSize = sizeof(wc);
    wc.lpfnWndProc = setup_wnd_proc;
    wc.hInstance = hInst;
    wc.hIcon = g_ui.icon_big;
    wc.hIconSm = g_ui.icon_small;
    wc.lpszClassName = L"Halo3ODSTSetupWindow";
    RegisterClassExW(&wc);

    DWORD style = WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX | WS_CLIPCHILDREN;
    RECT wr = { 0, 0, g_ui.width, g_ui.height };
    AdjustWindowRectEx(&wr, style, FALSE, WS_EX_ACCEPTFILES);
    int ww = wr.right - wr.left, wh = wr.bottom - wr.top;
    HWND hwnd = CreateWindowExW(WS_EX_ACCEPTFILES, L"Halo3ODSTSetupWindow", L"ODST Reloaded", style,
                                work.left + (work.right - work.left - ww) / 2, work.top + (work.bottom - work.top - wh) / 2,
                                ww, wh, NULL, NULL, hInst, NULL);
    // A warm-up can finish while the window is being made: then it closes as soon as it opens.
    EnterCriticalSection(&g_ui.lock);
    g_ui.hwnd = hwnd;
    int finished = g_ui.prewarm_finished;
    if (hwnd && finished) PostMessageW(hwnd, WM_APP_DONE, 0, 0);
    LeaveCriticalSection(&g_ui.lock);

    int shown = hwnd != NULL, show = SW_SHOW;
    if (hwnd) {
        // A dark title bar, and on Windows 11 one in the window's own black.
        HMODULE dwm = LoadLibraryW(L"dwmapi.dll");
        if (dwm) {
            typedef HRESULT (WINAPI *DwmSetAttrFn)(HWND, DWORD, LPCVOID, DWORD);
            DwmSetAttrFn fn = NULL;
            FARPROC proc = GetProcAddress(dwm, "DwmSetWindowAttribute");
            memcpy(&fn, &proc, sizeof(proc));
            if (fn) {
                BOOL dark = TRUE;
                COLORREF caption = RGB(0, 0, 0), text = COL_TITLE, border = RGB(40, 33, 20);
                if (FAILED(fn(hwnd, 20, &dark, sizeof(dark)))) fn(hwnd, 19, &dark, sizeof(dark));
                fn(hwnd, 35, &caption, sizeof(caption));
                fn(hwnd, 36, &text, sizeof(text));
                fn(hwnd, 34, &border, sizeof(border));
            }
            FreeLibrary(dwm);
        }

        HDC window_dc = GetDC(hwnd);
        g_ui.back_dc = make_surface(window_dc, g_ui.width, g_ui.height, &g_ui.back_bmp, &g_ui.back_bits);
        build_background(window_dc);
        ReleaseDC(hwnd, window_dc);

        wchar_t name[64] = {0};
        MultiByteToWideChar(CP_UTF8, 0, g_cfg.profile_name[0] ? g_cfg.profile_name : "Player 1", -1, name, 63);
        g_ui.edit_profile = CreateWindowExW(0, L"EDIT", name, WS_CHILD | ES_AUTOHSCROLL, 0, 0, 10, 10, hwnd,
                                            (HMENU)IDC_EDIT_PROFILE, hInst, NULL);
        if (g_ui.edit_profile) {
            SendMessageW(g_ui.edit_profile, WM_SETFONT, (WPARAM)g_ui.font_name, TRUE);
            SendMessageW(g_ui.edit_profile, EM_SETMARGINS, EC_LEFTMARGIN | EC_RIGHTMARGIN, 0);
            SendMessageW(g_ui.edit_profile, EM_SETLIMITTEXT, GAMERTAG_MAX, 0);
        }

        wchar_t updater[PATH_CAP];
        g_ui.can_update = updater_path(updater) && g_cfg.local_version[0] && wcscmp(g_cfg.local_version, L"unknown") != 0;

        if (!g_ui.prewarming) {
            g_ui.ready_to_play = game_binary_present() && check_setup_ready(NULL, 0);
            wchar_t note[192] = {0};
            if (!game_binary_present()) wcscpy(note, L"The game program is missing. Choose Repair game files below.");
            else if (g_cfg.just_updated) format_wide(note, 192, L"ODST Reloaded was updated to %ls.", g_cfg.local_version);
            ui_set_status(0, 0, L"", note);
        }
        ui_refresh();

#ifndef ODST_RELEASE_BUILD
        if (ui_preview()) {
            shown = 0;
            DestroyWindow(hwnd);
        }
        // For tests that run while the PC is in use: the window opens without taking the keyboard.
        if (GetEnvironmentVariableW(L"ODST_LAUNCHER_QUIET", NULL, 0)) show = SW_SHOWNOACTIVATE;
#endif
    }
    if (shown && !finished) {
        ShowWindow(hwnd, show);
        UpdateWindow(hwnd);
        // Before any setup begins: a newer version is looked for quietly, and offered in the window's top row.
        if (g_cfg.offer_update && !g_ui.prewarming) start_update_check(0);
        if (auto_start) start_setup_worker();
    }

    MSG m;
    while (hwnd && GetMessageW(&m, NULL, 0, 0) > 0) {
        if (m.message == WM_KEYDOWN && ui_key(&m)) continue;
        TranslateMessage(&m);
        DispatchMessageW(&m);
    }

    // A warm-up that opened this window is waited for by launch_game.
    if (g_ui.worker_thread && !g_ui.prewarming) {
        WaitForSingleObject(g_ui.worker_thread, INFINITE);
        CloseHandle(g_ui.worker_thread);
        g_ui.worker_thread = NULL;
    }
    EnterCriticalSection(&g_ui.lock);
    g_ui.hwnd = NULL;
    LeaveCriticalSection(&g_ui.lock);
    HFONT fonts[] = { g_ui.font_title, g_ui.font_version, g_ui.font_label, g_ui.font_heading, g_ui.font_card, g_ui.font_text,
                      g_ui.font_small, g_ui.font_name, g_ui.font_play, g_ui.font_avatar };
    for (size_t i = 0; i < sizeof(fonts) / sizeof(fonts[0]); ++i) DeleteObject(fonts[i]);
    if (lato) RemoveFontMemResourceEx(lato);
    if (conduit) RemoveFontMemResourceEx(conduit);
    if (tvnord) RemoveFontMemResourceEx(tvnord);
    if (g_ui.back_dc) DeleteDC(g_ui.back_dc);
    if (g_ui.bg_dc) DeleteDC(g_ui.bg_dc);
    if (g_ui.back_bmp) DeleteObject(g_ui.back_bmp);
    if (g_ui.bg_bmp) DeleteObject(g_ui.bg_bmp);
    g_ui.back_dc = g_ui.bg_dc = NULL;
    g_ui.back_bmp = g_ui.bg_bmp = NULL;
    DeleteObject(g_ui.brush_input);
    if (g_ui.icon_big) DestroyIcon(g_ui.icon_big);
    if (g_ui.icon_small) DestroyIcon(g_ui.icon_small);
    free(g_ui.update_notes);
    g_ui.update_notes = NULL;
    g_ui.edit_profile = NULL;
    gdip_unload();
    CoUninitialize();
    return g_ui.launch_after_ui;
}
