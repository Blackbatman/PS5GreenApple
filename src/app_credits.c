/* app_credits.c - Credits & Inspirations window
 *
 * Public "thank you" to every repository this project builds on or was
 * inspired by. Every URL and license below was verified against the
 * GitHub API in November 2026 (see CREDITS.md for the long form).
 * Mounted through apps.h like every other app - clean registry mount.
 */
#include "apps.h"
#include "wm.h"
#include "gfx.h"
#include "font.h"
#include "theme.h"
#include "ui.h"
#include "desktop.h"
#include "common.h"

typedef struct {
    const char *section;   /* NULL = regular entry row */
    const char *repo;
    const char *license;
    const char *why;
} CreditRow;

static const CreditRow S_rows[] = {
    { "FOUNDATION - this payload builds on it",
      NULL, NULL, NULL },
    { NULL, "john-tornblom/ps5-payload-sdk", "GPL-3.0",
      "SDK: dynamic linking, toolchain, prospero wrappers" },
    { NULL, "john-tornblom/ps5-payload-elfldr", "GPL-3.0",
      "ELF loader - how payloads reach port 9021" },
    { NULL, "ps5-payload-dev/SDL", "Zlib",
      "SDL2 port for the PS5 video/pad/keyboard stack" },
    { NULL, "libsdl-org/SDL", "Zlib",
      "Simple DirectMedia Layer - window/input core everywhere" },
    { NULL, "stb (nothings/stb)", "Public domain",
      "stb_truetype glyph rasterizer, stb_image_write PNGs" },
    { NULL, "Liberation Fonts", "SIL OFL 1.1",
      "Embedded TTFs rendered by the in-app font engine" },

    { "JAILBREAK SCENE - the door in",
      NULL, NULL, NULL },
    { NULL, "flatz/PS5-UMTX-Jailbreak", "Unlicense",
      "WebKit-based kernel exploit + jailbreak (also PS5Dev fork)" },
    { NULL, "itsPLK/ps5-webkit-autoloader", "GPL-3.0",
      "USB tile autoloader - the no-PC load route we ship" },
    { NULL, "idlesauce/umtx2", "Unlicense",
      "UMTX2 exploit for early firmwares" },

    { "INSPIRATION - the NEXUS idea was born here",
      NULL, NULL, NULL },
    { NULL, "rodri0x/ps5-hackintosh", "MIT",
      "Bare-metal macOS 12 on the PS5 Zen 2 SoC: UEFI + OpenCore + "
      "crash-kexec. Our Boot Manager catalog, .env convention and "
      "Oberon hardware facts come from its research." },
    { NULL, "ps5-linux/ps5-linux-loader", "GPL-3.0",
      "Linux payload/bootloader - how Linux actually runs on a PS5" },
    { NULL, "ps5-linux/ps5-linux-image", "-",
      "USB distro image builder (Ubuntu/Arch/CachyOS/Fedora)" },
    { NULL, "kholia/OSX-KVM", "-",
      "macOS on QEMU/KVM - the desktop VM route for Apple OSes" },
    { NULL, "acidanthera/OpenCorePkg", "BSD-3-Clause",
      "OpenCore bootloader used by the bare-metal chain" },

    { "DISTRIBUTIONS - featured in the NEXUS catalog",
      NULL, NULL, NULL },
    { NULL, "CachyOS/linux-cachyos", "GPL-3.0", "CachyOS kernel + distro" },
    { NULL, "Nobara-Project/nobara-images", "-", "Nobara image builder" },
    { NULL, "linuxmint/cinnamon", "GPL-2.0", "Linux Mint desktop" },
    { NULL, "omacom/omarchy", "MIT", "Omarchy Arch-based distro" },

    { NULL, NULL, NULL, NULL }  /* sentinel */
};

#define CR_LINES_VISIBLE 18

static int S_scroll = 0;

static void credits_draw(Win *w)
{
    int x = w->x + 28, y = w->y + 56;
    int cw = w->w - 56;

    font_draw(FONT_BOLD, "Credits & Inspirations", x, y, 22, g_theme.text_bright);
    font_draw(FONT_UI, "Every repo this project builds on or learned from - verified November 2026",
              x, y + 26, 15, g_theme.text_dim);
    y += 52;

    /* count rendered rows so scrolling stays inside the list */
    int total = 0;
    for (int i = 0; S_rows[i].repo || S_rows[i].section; i++) total++;

    if (S_scroll > total - CR_LINES_VISIBLE) S_scroll = total - CR_LINES_VISIBLE;
    if (S_scroll < 0) S_scroll = 0;

    int yy = y;
    int line_h = 34;
    for (int i = S_scroll; i < total && yy < w->y + w->h - 64; i++) {
        const CreditRow *r = &S_rows[i];
        if (r->section) {
            gfx_rect(x, yy + 6, cw, 1, RGBA(255, 255, 255, 40));
            font_draw(FONT_BOLD, r->section, x, yy + 14, 16, RGB(0, 200, 255));
            yy += line_h + 6;
            continue;
        }
        char head[128];
        psa_snprintf(head, sizeof(head), "%s  (%s)", r->repo, r->license);
        font_draw(FONT_UI, head, x + 14, yy + 2, 16, g_theme.text_bright);
        font_draw(FONT_UI, r->why, x + 14, yy + 20, 14, g_theme.text_dim);
        yy += line_h + 10;
    }

    /* scrollbar */
    if (total > CR_LINES_VISIBLE) {
        int sh = w->h - 120;
        int thumb = sh * CR_LINES_VISIBLE / total;
        int ty = y + (sh - thumb) * S_scroll / (total - CR_LINES_VISIBLE);
        gfx_round_rect(x + cw + 6, y, 8, sh, 4, RGBA(255, 255, 255, 24));
        gfx_round_rect(x + cw + 6, ty, 8, thumb, 4, RGBA(255, 255, 255, 90));
    }

    font_draw(FONT_UI, "Full text: CREDITS.md in the repository. Fan project - not affiliated with Sony, Apple, Microsoft or the distros listed.",
              x, w->y + w->h - 40, 14, g_theme.text_dim);

    if (in_clicked(BTN_DOWN)) S_scroll++;
    if (in_clicked(BTN_UP))   S_scroll--;
    if (in_clicked(BTN_CIRCLE) || in_clicked(BTN_OPTIONS)) wm_close(WIN_CREDITS);
}

void app_credits_open(void)
{
    if (!wm_find(WIN_CREDITS))
        wm_open(WIN_CREDITS, "Credits", CHROME_MAC, 260, 120, 1400, 840, credits_draw);
    else
        wm_raise(wm_find(WIN_CREDITS));
}
