/* app_nexus.c – NEXUS OS Selection Hub
 * Mass Effect / Star Trek inspired command interface
 * Realistic-styled Apple, opening Windows, and layered ice-cream Linux icons
 *
 * v2.0.1 merged edition (two parallel implementation lines united):
 *   page 0 - OS selector (honest roster: Windows 7/8.1/10/11 picker,
 *            8-flavor Linux roster, persona handoff)   [the v2.0.0 line]
 *   page 1 - Boot Manager: data-driven chain-load catalog with honest
 *            per-OS status + desktop QEMU VM launcher  [the v1.1.0 line,
 *            module: bootmgr.c/h, docs/BOOT-MANAGER.md]
 *   page 2 - quick credits                                [the v1.1.0 line]
 *   L1/R1 cycle pages; O/OPTIONS closes from the selector page only.
 */

#include "apps.h"
#include "wm.h"
#include "gfx.h"
#include "font.h"
#include "ui.h"
#include "desktop.h"
#include "common.h"
#include "theme.h"
#include "bootmgr.h"
#include "nexus_boot.h"
#include "settings.h"
#include <math.h>

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

/* ---------- Realistic Icon Drawing ---------- */

static void draw_nexus_apple_realistic(int cx, int cy, int size, float t)
{
    int r = size / 2;
    float pulse = 0.85f + 0.15f * sinf(t * 1.8f);

    /* soft contact shadow */
    gfx_circle_fill(cx, cy + r + 8, (int)(r * 0.55f), RGBA(0, 0, 0, 80));

    /* main body */
    gfx_circle_fill(cx, cy, r, RGB(36, 150, 58));
    gfx_circle_fill(cx, cy + 7, r - 5, RGB(28, 115, 45));          /* volume */
    gfx_circle_fill(cx - r/3, cy - r/3, r/3, RGB(130, 230, 150));  /* highlight */
    gfx_circle_fill(cx - r/3 - 2, cy - r/3 - 2, r/6, RGB(210, 255, 220));

    /* energy rim */
    gfx_circle_outline(cx, cy, r, 3, RGBA(0, 255, 190, (int)(90 * pulse)));

    /* stem + leaf */
    gfx_rect(cx - 2, cy - r - 10, 5, 16, RGB(70, 45, 25));
    gfx_circle_fill(cx + 11, cy - r - 7, 8, RGB(35, 140, 55));
}

static void draw_nexus_windows_realistic(int cx, int cy, int size, float t, int open)
{
    float open_t = open ? fminf(1.0f, 0.25f + 0.75f * (0.5f + 0.5f * sinf(t * 2.2f))) : 0.0f;
    int s = size / 2 - 6;

    gfx_round_rect(cx - s - 6, cy - s - 6, s * 2 + 12, s * 2 + 12, 8, RGB(18, 28, 48));

    for (int i = 0; i < 4; i++) {
        float side = (i % 2 == 0) ? -1.0f : 1.0f;
        float angle = side * open_t * 0.70f;

        int base_x = (i % 2 == 0) ? -s : 0;
        int base_y = (i < 2) ? -s : 0;

        int ox = (int)(base_x * cosf(angle));
        int oy = (int)(base_y + base_x * 0.12f * sinf(angle));

        gfx_round_rect(cx + ox, cy + oy, s, s, 6, RGB(0, 145, 225));
        gfx_round_rect(cx + ox + 5, cy + oy + 5, s - 12, s / 3, 4, RGBA(190, 235, 255, 130));
        gfx_round_rect_outline(cx + ox, cy + oy, s, s, 6, 2, RGB(170, 220, 255));
    }

    if (open_t > 0.35f)
        gfx_glow(cx, cy, (float)(size / 3), RGB(90, 190, 255), 0.45f * open_t);
}

static const uint32_t ice_flavors[] = {
    RGB(255, 248, 230), /* Ubuntu  - vanilla */
    RGB(65, 120, 210),  /* Fedora  - blueberry */
    RGB(95, 200, 140),  /* Arch    - mint */
    RGB(75, 45, 28),    /* Debian  - chocolate */
    RGB(155, 195, 95),  /* CachyOS - pistachio */
    RGB(235, 95, 115),  /* Nobara  - strawberry */
    RGB(135, 207, 62),  /* Mint    - key lime */
    RGB(72, 66, 82)     /* Omarchy - black sesame */
};
#define NUM_ICE_FLAVORS 8

/* Windows persona versions offered by the hub (theme picker only -
 * no Windows version boots on a PS5; see docs/OS_SUPPORT.md) */
#define NUM_WIN_VERSIONS 4

static void draw_nexus_linux_icecream_realistic(int cx, int cy, int size,
                                               int current_flavor, float melt)
{
    int w = size;
    int h = (int)(size * 0.92f);
    int layer_h = (h - 24) / NUM_ICE_FLAVORS;

    gfx_circle_fill(cx, cy + h/2 + 6, (int)(w * 0.42f), RGBA(0, 0, 0, 90));

    gfx_round_rect(cx - w/2, cy - h/2, w, h, 14, RGB(28, 32, 42));
    gfx_round_rect_outline(cx - w/2, cy - h/2, w, h, 14, 3, RGB(185, 195, 215));
    gfx_round_rect(cx - w/2 - 3, cy - h/2 - 6, w + 6, 16, 7, RGB(165, 170, 180));

    for (int i = 0; i < NUM_ICE_FLAVORS; i++) {
        int ly = cy + h/2 - 20 - (i + 1) * layer_h;
        float m = (i > current_flavor) ? melt : 0.0f;
        int lh = (int)(layer_h * (1.0f - m * 0.68f));
        if (lh < 4) continue;

        gfx_round_rect(cx - w/2 + 9, ly, w - 18, lh, 5, ice_flavors[i]);
        gfx_rect(cx - w/2 + 11, ly + 2, w - 22, 4, RGBA(255, 255, 255, 70));

        if (m > 0.22f) {
            for (int d = 0; d < 3; d++) {
                int dx = cx - 28 + d * 28;
                gfx_rect(dx, ly + lh, 6, (int)(18 * m), ice_flavors[i]);
            }
        }
    }

    int sel_y = cy + h/2 - 20 - (current_flavor + 1) * layer_h;
    gfx_circle_fill(cx, sel_y - 8, 8, RGB(220, 45, 45));
    gfx_circle_fill(cx - 3, sel_y - 10, 3, RGB(255, 190, 190));
}

/* ---------- Hub State ---------- */
static int   S_selected     = 0;   /* 0=macOS 1=Windows 2=Linux */
static int   S_linux_flavor = 0;
static int   S_win_version  = 3;   /* 0=7 1=8.1 2=10 3=11 */
static float S_melt         = 0.0f;
static float S_time         = 0.0f;
static int   S_page         = 0;   /* 0=selector 1=boot manager 2=credits */
static int   S_bm_sel       = 0;
static int   S_bm_scroll    = 0;
static int   S_bm_detail    = -1;  /* index of open detail card, -1 = none */
static int   S_cr_scroll    = 0;

#define BM_PAGE_ID_BASE 9100
#define BM_DETAIL_LAUNCH 9201
#define BM_DETAIL_CLOSE  9202

static void nexus_draw(Win *w);
static void nexus_confirm_selection(void);
static void nexus_stage_status_refresh(void);
static void page_bootmgr_draw(Win *w);
static void bm_detail_draw(Win *w, int idx);

/* ---- Stage A status (SM-01 "Boot Intent Contract", greapple-v2 Patch 2).
 * One status line in the spec vocabulary (STAGED / SIMULATED / STAGE
 * FAILED) plus one detail line; initialized from the currently staged
 * intent so the hub always tells the truth about what will happen on the
 * next Linux-stage run - including how old a stale intent is (F-C). ---- */
static char S_stage_status[96];
static char S_stage_detail[192];
static int  S_stage_kind = 0;    /* 0 none, 1 staged, 2 simulated, 3 failed */

int nexus_handles_circle(void)
{
    return S_page != 0;
}

void app_nexus_open(void)
{
    if (!wm_find(WIN_NEXUS)) {
        wm_open(WIN_NEXUS, "NEXUS // OS Selection Hub", CHROME_MAC,
                80, 40, 1760, 1000, nexus_draw);
    } else {
        wm_raise(wm_find(WIN_NEXUS));
    }
    S_time = 0.0f;
    nexus_stage_status_refresh();
    desktop_toast("NEXUS Core Hub online");
}

static void nexus_stage_status_refresh(void)
{
    NexusStaged st;
    char err[128];
    int rc = nexus_read_staged(nexus_data_dir(), &st, err, sizeof(err));
    S_stage_kind = 0;
    S_stage_status[0] = '\0';
    S_stage_detail[0] = '\0';
    if (rc == 0 && st.present) {
        char sum[96];
        nexus_status_summary(nexus_data_dir(), sum, sizeof(sum));
        if (!st.version_ok || !st.target_ok || !st.flavor_ok) {
            S_stage_kind = 3;
            psa_strcpy(S_stage_status, sizeof(S_stage_status),
                       "IGNORED INTENT \xc2\xb7 the selector will refuse it");
            psa_strcpy(S_stage_detail, sizeof(S_stage_detail), sum);
        } else {
            S_stage_kind = 1;
            psa_strcpy(S_stage_status, sizeof(S_stage_status),
                       "STAGED \xc2\xb7 will boot on next Linux-stage run");
            psa_strcpy(S_stage_detail, sizeof(S_stage_detail), sum);
        }
    }
}

/* simple word-wrap into `max_lines` lines that fit `max_w` px */
static int wrap_text(const char *text, int font, int size, int max_w,
                     char lines[][160], int max_lines)
{
    char buf[512];
    int n = 0;
    if (!text) return 0;
    psa_strcpy(buf, sizeof(buf), text);

    char *p = buf;
    while (*p && n < max_lines) {
        size_t best = 0;
        size_t len = strlen(p);
        for (size_t k = 1; k <= len; k++) {
            char save = p[k];
            p[k] = '\0';
            if (font_text_w(font, p, size) <= max_w) best = k;
            p[k] = save;
            if (font_text_w(font, p, size) > max_w && best) break;
        }
        if (best == 0) {                     /* single word too long: hard cut */
            best = len;
        }
        size_t out = best < sizeof(lines[0]) - 1 ? best : sizeof(lines[0]) - 1;
        memcpy(lines[n], p, out);
        lines[n][out] = '\0';
        /* trim trailing space, advance past it */
        while (out > 0 && lines[n][out - 1] == ' ') { lines[n][out - 1] = '\0'; out--; }
        p += best;
        while (*p == ' ') p++;
        n++;
    }
    return n;
}

/* ---------------- Page 0: OS selector (honest roster) ---------------- */

static void page_selector_draw(Win *w)
{
    int x = w->x, y = w->y, ww = w->w, hh = w->h;

    int cx = x + ww / 2;
    int cy = y + hh / 2 - 20;

    gfx_circle_outline(cx, cy, 340, 3, RGBA(0, 180, 255, 70));
    gfx_circle_outline(cx, cy, 320, 2, RGBA(0, 220, 255, 50));
    gfx_glow(cx, cy, 300.0f, RGB(0, 120, 255), 0.12f);

    int icon_size = 160;
    int spacing = 280;

    /* macOS */
    draw_nexus_apple_realistic(cx - spacing, cy, icon_size, S_time);
    font_draw(FONT_BOLD, "macOS", cx - spacing - 40, cy + 110, 20,
              S_selected == 0 ? RGB(0, 255, 180) : RGB(160, 200, 220));
    if (S_selected == 0)
        gfx_circle_outline(cx - spacing, cy, icon_size/2 + 18, 3, RGB(0, 255, 200));

    /* Windows */
    draw_nexus_windows_realistic(cx, cy, icon_size, S_time, S_selected == 1);
    font_draw(FONT_BOLD, "Windows", cx - 50, cy + 110, 20,
              S_selected == 1 ? RGB(0, 200, 255) : RGB(160, 200, 220));
    if (S_selected == 1)
        gfx_circle_outline(cx, cy, icon_size/2 + 18, 3, RGB(0, 200, 255));

    /* Linux ice-cream */
    if (S_selected == 2)
        S_melt = fmaxf(0.0f, S_melt - 0.04f);
    else
        S_melt = fminf(1.0f, S_melt + 0.03f);

    draw_nexus_linux_icecream_realistic(cx + spacing, cy, icon_size, S_linux_flavor, S_melt);
    font_draw(FONT_BOLD, "Linux", cx + spacing - 35, cy + 110, 20,
              S_selected == 2 ? RGB(255, 180, 60) : RGB(160, 200, 220));
    if (S_selected == 2)
        gfx_circle_outline(cx + spacing, cy, icon_size/2 + 18, 3, RGB(255, 180, 60));

    if (S_selected == 0) {
        font_draw(FONT_UI, "Sonoma persona canvas",
                  cx - spacing - 108, cy + 145, 16, RGB(255, 220, 140));
        font_draw(FONT_UI, "real bare metal: rodri0x/ps5-hackintosh",
                  cx - spacing - 108, cy + 165, 14, RGB(120, 180, 200));
    }

    if (S_selected == 1) {
        static const char *win_names[NUM_WIN_VERSIONS] = {
            "Windows 7", "Windows 8.1", "Windows 10", "Windows 11"
        };
        font_draw(FONT_UI, win_names[S_win_version], cx - 90, cy + 145, 16,
                  RGB(255, 220, 140));
        font_draw(FONT_UI, "Fluent persona - theme only, no driver stack",
                  cx - 90, cy + 165, 14, RGB(120, 180, 200));
    }

    if (S_selected == 2) {
        static const char *names[] = {
            "Ubuntu - Vanilla", "Fedora - Blueberry", "Arch - Mint",
            "Debian - Chocolate", "CachyOS - Pistachio", "Nobara - Strawberry",
            "Mint - Key Lime", "Omarchy - Black Sesame"
        };
        font_draw(FONT_UI, names[S_linux_flavor], cx + spacing - 90, cy + 145, 16, RGB(255, 220, 140));
        font_draw(FONT_UI, "persona canvas - real Linux: ps5-linux-loader",
                  cx + spacing - 90, cy + 165, 14, RGB(120, 180, 200));
    }

    /* STAGE button - stages the boot intent; it never boots, re-themes,
     * or closes anything by itself (SM-01: no writer ever boots). */
    int btn_x = cx - 140, btn_y = cy + 280, btn_w = 280, btn_h = 56;
    ui_add_hotspot(9001, btn_x, btn_y, btn_w, btn_h, "Stage");
    int sel = (ui_sel_id() == 9001);
    gfx_round_rect(btn_x, btn_y, btn_w, btn_h, 10, sel ? RGB(0, 160, 220) : RGB(0, 100, 160));
    gfx_round_rect_outline(btn_x, btn_y, btn_w, btn_h, 10, 2, RGB(0, 220, 255));
    font_draw(FONT_BOLD, "STAGE FOR NEXT BOOT", btn_x + 32, btn_y + 18, 20, RGB(255, 255, 255));

    if (ui_pressed(9001))
        nexus_confirm_selection();

    /* Stage A status: exactly one honest line under the confirmed card
     * (greapple-v2 Patch 2). staged is not booted - ever - from here. */
    if (S_stage_status[0]) {
        uint32_t sc = S_stage_kind == 1 ? RGB(120, 230, 150)
                    : S_stage_kind == 2 ? RGB(235, 200, 120)
                                        : RGB(235, 130, 120);
        font_draw(FONT_BOLD, S_stage_status, btn_x - 120, btn_y + btn_h + 26, 18, sc);
        if (S_stage_detail[0])
            font_draw(FONT_UI, S_stage_detail, btn_x - 120, btn_y + btn_h + 52, 15,
                      RGB(140, 170, 200));
    }

    /* selector navigation (L1/R1 pages are handled at top level) */
    if (in_clicked(BTN_LEFT))  S_selected = (S_selected + 2) % 3;
    if (in_clicked(BTN_RIGHT)) S_selected = (S_selected + 1) % 3;
    if (S_selected == 1) {
        if (in_clicked(BTN_UP))   S_win_version = (S_win_version + NUM_WIN_VERSIONS - 1) % NUM_WIN_VERSIONS;
        if (in_clicked(BTN_DOWN)) S_win_version = (S_win_version + 1) % NUM_WIN_VERSIONS;
    }
    if (S_selected == 2) {
        if (in_clicked(BTN_UP))   S_linux_flavor = (S_linux_flavor + NUM_ICE_FLAVORS - 1) % NUM_ICE_FLAVORS;
        if (in_clicked(BTN_DOWN)) S_linux_flavor = (S_linux_flavor + 1) % NUM_ICE_FLAVORS;
    }
}

/* ---------------- Page 1: Boot Manager (v1.1.0 line) ---------------- */

static void page_bootmgr_draw(Win *w)
{
    int x = w->x + 40;
    int ww = w->w - 80;
    int y = w->y + 96;
    int row_h = 72;
    int visible = (w->h - 96 - 90) / row_h;
    if (visible < 3) visible = 3;

    const int n = g_boot_entry_count;
    if (S_bm_sel >= n) S_bm_sel = n - 1;
    if (S_bm_sel < 0)  S_bm_sel = 0;
    if (S_bm_sel < S_bm_scroll) S_bm_scroll = S_bm_sel;
    if (S_bm_sel >= S_bm_scroll + visible) S_bm_scroll = S_bm_sel - visible + 1;

    font_draw(FONT_BOLD, "CHAIN-LOAD CATALOG", x, w->y + 74, 17, RGB(0, 230, 255));
    font_draw(FONT_UI, "PS5: what is actually possible today - DESKTOP: press X on an entry to launch its VM",
              x + 260, w->y + 76, 14, RGB(140, 170, 200));

    for (int row = 0; row < visible; row++) {
        int idx = S_bm_scroll + row;
        if (idx >= n) break;
        const BMEntry *e = &g_boot_entries[idx];

        int ry = y + row * row_h;
        int sel = (idx == S_bm_sel && S_bm_detail < 0);

        if (sel)
            gfx_round_rect(x, ry, ww, row_h - 6, 10, RGBA(0, 120, 200, 70));
        else
            gfx_round_rect(x, ry, ww, row_h - 6, 10, RGBA(20, 30, 50, 120));

        ui_add_hotspot(BM_PAGE_ID_BASE + idx, x, ry, ww, row_h - 6, e->name);
        if (ui_pressed(BM_PAGE_ID_BASE + idx)) {
            S_bm_sel = idx;
            S_bm_detail = idx;
        }

        /* kind chip */
        uint32_t chip = e->kind == BM_MACOS ? RGB(70, 170, 90)
                      : e->kind == BM_WINDOWS ? RGB(40, 120, 200)
                      : RGB(190, 140, 50);
        gfx_round_rect(x + 12, ry + 10, 92, 22, 6, chip);
        font_draw(FONT_BOLD,
                  e->kind == BM_MACOS ? "MACOS" : e->kind == BM_WINDOWS ? "WIN" : "LINUX",
                  x + 22, ry + 14, 14, RGB(255, 255, 255));

        font_draw(FONT_BOLD, e->name, x + 120, ry + 8, 17,
                  sel ? RGB(255, 255, 255) : RGB(190, 215, 240));
        font_draw(FONT_UI, e->family, x + 120 + font_text_w(FONT_BOLD, e->name, 17) + 14,
                  ry + 11, 13, RGB(120, 150, 185));

        char status[160];
        psa_snprintf(status, sizeof(status), "PS5: %s", e->ps5_status);
        font_draw(FONT_MONO, status, x + 120, ry + 30, 13,
                  strstr(e->ps5_status, "NOT BOOTABLE") ? RGB(235, 130, 120)
                  : strstr(e->ps5_status, "RUNS") || strstr(e->ps5_status, "BARE METAL")
                                             ? RGB(140, 230, 150)
                                             : RGB(230, 200, 140));
        font_draw(FONT_UI, e->desktop_hint, x + 120, ry + 50, 13, RGB(140, 170, 200));
    }

    /* scrollbar */
    if (n > visible) {
        int sh = visible * row_h;
        int thumb = sh * visible / n;
        int ty = y + (sh - thumb) * S_bm_scroll / (n - visible);
        gfx_round_rect(x + ww + 6, y, 8, sh, 4, RGBA(255, 255, 255, 24));
        gfx_round_rect(x + ww + 6, ty, 8, thumb, 4, RGBA(255, 255, 255, 90));
    }

    /* page footer (page 1 only - the generic data stream is skipped here) */
    gfx_round_rect(w->x + 20, w->y + w->h - 70, w->w - 40, 42, 8, RGBA(8, 16, 30, 230));
    font_draw(FONT_MONO,
              "X: DETAILS / LAUNCH   L1-R1: PAGES   O: BACK   "
              "CREDITS: rodri0x/ps5-hackintosh | ps5-linux | OSX-KVM",
              w->x + 40, w->y + w->h - 56, 15, RGB(80, 180, 200));

    /* navigation */
    if (S_bm_detail < 0) {
        if (in_clicked(BTN_UP))   S_bm_sel--;
        if (in_clicked(BTN_DOWN)) S_bm_sel++;
        if (in_clicked(BTN_CROSS)) S_bm_detail = S_bm_sel;
        if (in_clicked(BTN_CIRCLE)) S_page = 0;
    } else {
        bm_detail_draw(w, S_bm_detail);
    }
}

static void bm_detail_draw(Win *w, int idx)
{
    const BMEntry *e = &g_boot_entries[idx];
    int px = w->x + 120, py = w->y + 90;
    int pw = w->w - 240, ph = w->h - 190;

    gfx_rect(w->x, w->y, w->w, w->h, RGBA(0, 0, 0, 150));
    gfx_round_rect(px, py, pw, ph, 14, RGB(14, 22, 38));
    gfx_round_rect_outline(px, py, pw, ph, 14, 2, RGB(0, 200, 255));

    font_draw(FONT_BOLD, e->name, px + 30, py + 24, 22, RGB(255, 255, 255));
    font_draw(FONT_UI, e->family, px + 30, py + 52, 15, RGB(140, 170, 200));

    char status[200];
    psa_snprintf(status, sizeof(status), "PS5 STATUS: %s", e->ps5_status);
    font_draw(FONT_MONO, status, px + 30, py + 84, 15,
              strstr(e->ps5_status, "NOT BOOTABLE") ? RGB(235, 130, 120)
              : RGB(140, 230, 150));

    char lines[4][160];
    int nl = wrap_text(e->ps5_route, FONT_UI, 15, pw - 60, lines, 4);
    font_draw(FONT_BOLD, "HOW PEOPLE ACTUALLY RUN IT", px + 30, py + 118, 14, RGB(0, 200, 255));
    for (int i = 0; i < nl; i++)
        font_draw(FONT_UI, lines[i], px + 30, py + 140 + i * 20, 15, RGB(190, 210, 230));

    int yy = py + 140 + nl * 20 + 14;
    font_draw(FONT_BOLD, "DESKTOP PORT", px + 30, yy, 14, RGB(0, 200, 255));
    yy += 22;
    font_draw(FONT_UI, e->desktop_hint, px + 30, yy, 15, RGB(190, 210, 230));
    yy += 30;

    if (e->iso) {
        char iso[640], qemu[900];
        if (bm_iso_path(idx, iso, (int)sizeof(iso)) == 0) {
            char ilines[2][160];
            int inl = wrap_text(iso, FONT_MONO, 13, pw - 60, ilines, 2);
            font_draw(FONT_BOLD, "PLACE YOUR ISO AT", px + 30, yy, 14, RGB(0, 200, 255));
            yy += 20;
            for (int i = 0; i < inl; i++)
                font_draw(FONT_MONO, ilines[i], px + 30, yy + i * 18, 13, RGB(255, 220, 140));
            yy += inl * 18 + 12;
        }
        if (bm_can_launch(idx)) {
            bm_qemu_preview(idx, qemu, (int)sizeof(qemu));
            char qlines[3][160];
            int qnl = wrap_text(qemu, FONT_MONO, 13, pw - 60, qlines, 3);
            for (int i = 0; i < qnl; i++)
                font_draw(FONT_MONO, qlines[i], px + 30, yy + i * 18, 13, RGB(150, 200, 220));
            yy += qnl * 18 + 14;

            if (ui_button(BM_DETAIL_LAUNCH, px + 30, yy, 260, 48, "LAUNCH VM", 1)) { }
            if (ui_pressed(BM_DETAIL_LAUNCH)) {
                char err[512];
                if (bm_launch(idx, err, (int)sizeof(err)) == 0) {
                    desktop_toast("QEMU launch handed to the OS - VM window should open");
                    S_bm_detail = -1;
                } else {
                    desktop_toast("Launch failed: %s", err);
                }
            }
            char bl[400];
            psa_snprintf(bl, sizeof(bl),
                         "Boots YOUR machine, inside a window - the PS5 is never involved");
            font_draw(FONT_UI, bl, px + 310, yy + 14, 14, g_theme.text_dim);
        } else {
            font_draw(FONT_UI,
                      "ISO not found (or no VM workflow) - see the path above",
                      px + 30, yy, 14, g_theme.text_dim);
        }
    }

    font_draw(FONT_UI, e->credit, px + 30, py + ph - 48, 14, RGB(150, 190, 220));

    if (ui_button(BM_DETAIL_CLOSE, px + pw - 150, py + ph - 60, 120, 42, "CLOSE", 0)) { }
    if (ui_pressed(BM_DETAIL_CLOSE)) S_bm_detail = -1;
    if (in_clicked(BTN_CIRCLE)) S_bm_detail = -1;
}

/* ---------------- Page 2: quick credits (v1.1.0 line) ---------------- */

static const char *S_nexus_credits[] = {
    "FOUNDATION",
    "  john-tornblom/ps5-payload-sdk + elfldr (GPL-3.0) - SDK + loader",
    "  ps5-payload-dev/SDL + libsdl-org/SDL (Zlib) - window/input layer",
    "  nothings/stb (public domain) - truetype glyphs, PNG output",
    "JAILBREAK SCENE",
    "  flatz/PS5-UMTX-Jailbreak (Unlicense) - the kernel exploit chain",
    "  itsPLK/ps5-webkit-autoloader (GPL-3.0) - USB tile auto-load",
    "INSPIRATION",
    "  rodri0x/ps5-hackintosh (MIT) - bare-metal macOS 12 on PS5 Zen 2;",
    "    the Boot Manager catalog + hardware facts come from its research",
    "  ps5-linux/ps5-linux-loader + ps5-linux-image (GPL-3.0) - Linux on PS5",
    "  kholia/OSX-KVM - macOS VMs on desktops   acidanthera/OpenCore (BSD-3)",
    "DISTRIBUTIONS",
    "  CachyOS - Nobara - Linux Mint - Omarchy (omacom/omarchy, MIT)",
    "",
    "Full annotated list: Credits app on the dock / CREDITS.md in the repo"
};
#define NEXUS_CREDITS_N ((int)(sizeof(S_nexus_credits) / sizeof(S_nexus_credits[0])))

static void page_credits_draw(Win *w)
{
    int x = w->x + 60, y = w->y + 110;
    int visible = (w->h - 200) / 34;
    if (visible < 6) visible = 6;
    if (visible > NEXUS_CREDITS_N) visible = NEXUS_CREDITS_N;   /* OOB guard (v1.1.0 latent bug) */
    if (S_cr_scroll > NEXUS_CREDITS_N - visible) S_cr_scroll = NEXUS_CREDITS_N - visible;
    if (S_cr_scroll < 0) S_cr_scroll = 0;

    for (int i = 0; i < visible; i++) {
        const char *s = S_nexus_credits[S_cr_scroll + i];
        if (!s) break;
        int is_head = s[0] != ' ' && s[0] != '\0';
        font_draw(is_head ? FONT_BOLD : FONT_UI, s, x, y + i * 34, is_head ? 17 : 16,
                  is_head ? RGB(0, 200, 255) : RGB(180, 205, 230));
    }
    if (in_clicked(BTN_DOWN)) S_cr_scroll++;
    if (in_clicked(BTN_UP))   S_cr_scroll--;
    if (in_clicked(BTN_CIRCLE)) S_page = 0;
}

/* ---------------- main draw + dispatch ---------------- */

static void nexus_draw(Win *w)
{
    S_time += 0.016f;

    int x = w->x, y = w->y, ww = w->w, hh = w->h;

    gfx_vgrad(x, y, ww, hh, RGB(6, 10, 18), RGB(12, 18, 32));
    gfx_round_rect_outline(x + 8, y + 8, ww - 16, hh - 16, 12, 2, RGBA(0, 200, 255, 60));

    /* header */
    gfx_round_rect(x + 20, y + 18, ww - 40, 48, 8, RGBA(10, 20, 40, 220));
    font_draw(FONT_BOLD, "NEXUS  //  OS SELECTION HUB", x + 40, y + 32, 22, RGB(0, 230, 255));

    static const char *page_names[] = { "OS SELECTOR", "BOOT MANAGER", "QUICK CREDITS" };
    font_draw(FONT_UI, page_names[S_page], x + 520, y + 34, 16, RGB(255, 220, 120));
    if (S_page == 0)
        font_draw(FONT_UI, "STAGES A BOOT INTENT - THE LINUX STAGE BOOTS IT",
                  x + 700, y + 34, 16, RGB(255, 170, 90));
    font_draw(FONT_UI, "STATUS: STANDBY  |  LINK: SECURE  |  L1/R1: PAGES",
              x + ww - 520, y + 34, 16, RGB(160, 200, 220));

    int prev_page = S_page;
    switch (S_page) {
    case 0:  page_selector_draw(w); break;
    case 1:  page_bootmgr_draw(w);  break;
    default: page_credits_draw(w);  break;
    }

    /* bottom data stream (page 1 draws its own richer footer) */
    if (S_page != 1) {
        char intent[96];
        nexus_status_summary(nexus_data_dir(), intent, sizeof(intent));
        gfx_round_rect(x + 20, y + hh - 70, ww - 40, 42, 8, RGBA(8, 16, 30, 230));
        font_draw(FONT_MONO, "BOOT INTENT // ", x + 40, y + hh - 52, 15, RGB(80, 180, 200));
        font_draw(FONT_MONO, intent,
                  x + 40 + font_text_w(FONT_MONO, "BOOT INTENT // ", 15),
                  y + hh - 52, 15, RGB(160, 220, 180));
    }

    /* page switching */
    if (in_clicked(BTN_L1)) { S_page = (S_page + 2) % 3; S_bm_detail = -1; }
    if (in_clicked(BTN_R1)) { S_page = (S_page + 1) % 3; S_bm_detail = -1; }

    /* close only when the click STARTED on the selector page - otherwise a
     * circle press that returns from page 1/2 would also close the window */
    if (in_clicked(BTN_CIRCLE) || in_clicked(BTN_OPTIONS)) {
        if (prev_page == 0)
            wm_close(WIN_NEXUS);
    }
}

/* The old instant re-theme, kept as pure cosmetic feedback behind
 * Settings -> "Theme preview (cosmetic only)" (greapple-v2 Patch 2):
 * delight preserved, honesty preserved - a persona is canvas state and
 * never a claim that anything boots. */
static void nexus_apply_persona_cosmetic(void)
{
    switch (S_selected) {
    case 0:
        desktop_set_os_target(OS_TARGET_MACOS);
        desktop_toast("Theme preview: macOS Aqua Slate (cosmetic only)");
        break;
    case 1:
        desktop_set_windows_version(S_win_version);
        desktop_set_os_target(OS_TARGET_WINDOWS);
        desktop_toast("Theme preview: %s Fluent (cosmetic only)",
                      desktop_windows_version_name(S_win_version));
        break;
    case 2:
        desktop_set_linux_persona(S_linux_flavor);
        desktop_set_os_target(OS_TARGET_LINUX);
        desktop_toast("Theme preview: %s canvas (cosmetic only)",
                      desktop_linux_persona_name(S_linux_flavor));
        break;
    }
}

/* Stage A confirm (SM-01): write the boot intent, show exactly one of the
 * spec status lines. The hub window stays open so the status is actually
 * read; nothing boots here, ever. */
static void nexus_confirm_selection(void)
{
    const char *target = NULL;
    const char *flavor = NULL;
    char slug[16];
    switch (S_selected) {
    case 0:  target = "macos";   break;
    case 1:  target = "windows"; break;
    default:
        target = "linux";
        psa_strcpy(slug, sizeof(slug), nexus_flavor_slug(S_linux_flavor));
        flavor = slug;
        break;
    }

    char status[96], detail[192];
    int rc = nexus_stage_guarded(target, flavor, status, sizeof(status),
                                 detail, sizeof(detail));
    psa_strcpy(S_stage_status, sizeof(S_stage_status), status);
    psa_strcpy(S_stage_detail, sizeof(S_stage_detail), detail);
    S_stage_kind = (rc == 0) ? 1 : (rc == 1) ? 2 : 3;

    if (rc == 0)
        desktop_toast("STAGED: %s%s%s - the Linux stage dispatches it",
                      target, flavor ? ":" : "", flavor ? flavor : "");
    else if (rc == 1)
        desktop_toast("SIMULATED: %s has no PS5 kernel staged", flavor);
    else
        desktop_toast("STAGE FAILED: %s", detail);

    /* pure cosmetic feedback, only if the user asked for it in Settings */
    if (g_settings.theme_preview)
        nexus_apply_persona_cosmetic();
}
