/* app_bootcamp.c - Boot Camp: real volumes, real staging (greapple-v2 v2.1)
 *
 * v2.0.1 scanned a handful of fixed paths and offered simulated handoffs.
 * v2.1 enumerates the REAL block devices through the backend
 * (backend_list_volumes -> lsblk on the Linux stage, visible roots on bare
 * FW userland) and turns stageable rows into boot intents via
 * nexus_write_select - the same SM-01 contract the NEXUS hub uses. Nothing
 * here boots anything; STAGE writes /data/NEXUS/boot-select.json and the
 * Linux-stage selector (nexus-boot-select.sh) does the rest.
 *
 * Row states follow SM-05 "Boot Camp Volume Row" 1:1:
 *   DETECTED -> UNMOUNTED/MOUNTED -> STAGEABLE_L | STAGEABLE_W |
 *   SOURCE_ONLY_M | LOCKED_BY_POLICY | LIMITED_FW.
 */
#include "apps.h"
#include "wm.h"
#include "gfx.h"
#include "font.h"
#include "theme.h"
#include "ui.h"
#include "icons.h"
#include "desktop.h"
#include "common.h"
#include "nexus_boot.h"
#include <sys/stat.h>

#define BC_MAXV 16
#define BC_VISIBLE 7

typedef struct {
    VolumeInfo vols[BC_MAXV];
    int        nvols;
    int        scroll;
    char       payload[256];        /* PS5-built Linux payload line, if any */
    char       stage_status[96];    /* last stage result (SM-01 vocabulary) */
    char       stage_detail[160];
    int        stage_kind;          /* 0 none, 1 staged, 2 simulated, 3 failed */
} BC;

static BC S_bc;
static void bc_draw(Win *w);   /* forward decl */

static void vol_collect_cb(const VolumeInfo *v, void *user)
{
    (void)user;
    if (S_bc.nvols < BC_MAXV) S_bc.vols[S_bc.nvols++] = *v;
}

/* probe a mounted volume for a PS5-built Linux payload */
static int vol_has_bzimage(const VolumeInfo *v, char *out, size_t n)
{
    if (!v->mounted) return 0;
    static const char *rel[] = { "/boot/bzImage", "/linux/bzImage", "/bzImage", NULL };
    for (int i = 0; rel[i]; i++) {
        char p[512];
        psa_snprintf(p, sizeof(p), "%s%s", v->mountpoint, rel[i]);
        if (file_exists(p)) {
            if (out) psa_strcpy(out, n, p);
            return 1;
        }
    }
    return 0;
}

/* an NTFS row is stageable for chain W when it carries the boot manager */
static int vol_has_bootmgfw(const VolumeInfo *v)
{
    if (!v->mounted) return 0;
    char p[512];
    psa_snprintf(p, sizeof(p), "%s/EFI/Boot/bootmgfw.efi", v->mountpoint);
    return file_exists(p);
}

static void bc_detect(void)
{
    memset(&S_bc, 0, sizeof(S_bc));
    backend_list_volumes(vol_collect_cb, NULL);

    /* the /data payload stays first-class: it is visible in every context */
    static const char *bz_paths[] = {
        PSA_DATA_DIR "/linux/bzImage", "/mnt/usb0/boot/bzImage",
        "/mnt/usb1/boot/bzImage", "/boot/bzImage", "./linux/bzImage", NULL
    };
    for (int i = 0; bz_paths[i]; i++)
        if (file_exists(bz_paths[i])) {
            psa_snprintf(S_bc.payload, sizeof(S_bc.payload), "%s", bz_paths[i]);
            break;
        }
}

void app_bootcamp_open(void)
{
    bc_detect();
    if (!wm_find(WIN_BOOTCAMP))
        wm_open(WIN_BOOTCAMP, "Boot Camp", CHROME_MAC, 400, 80, 1120, 760, bc_draw);
    else
        wm_raise(wm_find(WIN_BOOTCAMP));
}

static void win_shell_draw(Win *w);
static void linux_shell_draw(Win *w);

/* ---- row classification (SM-05 states -> chip text + actions) ---- */
typedef enum {
    ROW_UNMOUNTED = 0,   /* detected, not mounted                */
    ROW_MOUNTED,         /* mounted, nothing stageable yet       */
    ROW_STAGEABLE_L,     /* ext4 + PS5-built bzImage -> chain L  */
    ROW_STAGEABLE_W,     /* NTFS + bootmgfw.efi      -> chain W  */
    ROW_SOURCE_ONLY_M,   /* APFS: chain M boots via stage1       */
    ROW_LOCKED,          /* internal NVMe: policy-locked         */
    ROW_LIMITED          /* bare FW userland: no block info      */
} RowState;

static RowState vol_state(const VolumeInfo *v)
{
    if (v->internal_nvme) return ROW_LOCKED;
    if (v->limited)       return ROW_LIMITED;
    if (!v->mounted)      return ROW_UNMOUNTED;
    int is_linux_fs  = !strcmp(v->fstype, "ext4");
    int is_windows_fs = !strcmp(v->fstype, "ntfs") || !strcmp(v->fstype, "ntfs3");
    if (is_linux_fs && vol_has_bzimage(v, NULL, 0)) return ROW_STAGEABLE_L;
    if (is_windows_fs && vol_has_bootmgfw(v))       return ROW_STAGEABLE_W;
    if (!strcmp(v->fstype, "apfs"))                 return ROW_SOURCE_ONLY_M;
    return ROW_MOUNTED;
}

static const char *vol_chip(RowState st)
{
    switch (st) {
    case ROW_UNMOUNTED:    return "UNMOUNTED";
    case ROW_MOUNTED:      return "MOUNTED";
    case ROW_STAGEABLE_L:  return "STAGEABLE \xc2\xb7 chain L \xc2\xb7 READY";
    case ROW_STAGEABLE_W:  return "STAGEABLE \xc2\xb7 chain W \xc2\xb7 RESEARCH";
    case ROW_SOURCE_ONLY_M: return "SOURCE ONLY \xc2\xb7 chain M via stage1";
    case ROW_LOCKED:       return "LOCKED BY POLICY";
    default:               return "LIMITED \xc2\xb7 no block info in FW userland";
    }
}

static uint32_t vol_chip_color(RowState st)
{
    switch (st) {
    case ROW_STAGEABLE_L:  return RGB(70, 170, 90);
    case ROW_STAGEABLE_W:  return RGB(40, 120, 200);
    case ROW_SOURCE_ONLY_M: return RGB(150, 100, 200);
    case ROW_LOCKED:       return RGB(200, 40, 160);   /* upstream magenta */
    case ROW_LIMITED:      return RGB(170, 140, 60);
    default:               return RGB(90, 110, 130);
    }
}

static void bc_set_stage_msg(int kind, const char *status, const char *detail)
{
    S_bc.stage_kind = kind;
    psa_strcpy(S_bc.stage_status, sizeof(S_bc.stage_status), status);
    psa_strcpy(S_bc.stage_detail, sizeof(S_bc.stage_detail), detail);
}

static void vol_mount(const VolumeInfo *v, int do_mount)
{
    char cmd[512];
    if (do_mount)
        psa_snprintf(cmd, sizeof(cmd), "mount /dev/%s /mnt/%s 2>&1",
                     v->name, v->name);
    else
        psa_snprintf(cmd, sizeof(cmd), "umount %s 2>&1", v->mountpoint);
    FILE *f = popen(cmd, "r");
    int ok = f && pclose(f) == 0;
    bc_detect();                             /* re-enumerate: live truth */
    if (do_mount)
        desktop_toast(ok ? "mounted /dev/%s" : "mount /dev/%s failed (see shell)",
                      v->name);
    else
        desktop_toast(ok ? "unmounted %s" : "umount failed (see shell)",
                      v->mountpoint);
}

static void vol_stage(const VolumeInfo *v)
{
    RowState st = vol_state(v);
    const char *target = (st == ROW_STAGEABLE_L) ? "linux" : "windows";
    const char *flavor = NULL;
    const char *slug   = nexus_flavor_slug(desktop_get_linux_persona());
    char fbuf[16];
    if (st == ROW_STAGEABLE_L && slug) {
        psa_strcpy(fbuf, sizeof(fbuf), slug);
        flavor = fbuf;                       /* the hub's flavor rides along */
    }
    char status[96], detail[160];
    int rc = nexus_stage_guarded(target, flavor, status, sizeof(status),
                                 detail, sizeof(detail));
    bc_set_stage_msg(rc == 0 ? 1 : (rc == 1 ? 2 : 3), status, detail);
    if (rc == 0)
        desktop_toast("STAGED from %s: %s%s%s", v->name, target,
                      flavor ? ":" : "", flavor ? flavor : "");
    else if (rc == 1)
        desktop_toast("SIMULATED: %s has no PS5 kernel staged", flavor);
    else
        desktop_toast("STAGE FAILED: %s", detail);
}

static void bc_draw(Win *w)
{
    int x = w->x + 30, yy = w->y + 58;
    int cw = w->w - 60;

    font_draw(FONT_BOLD, "Boot Camp - real volumes on this machine", x, yy, 21,
              g_theme.text_bright);
    font_draw(FONT_UI, S_bc.nvols > 0
              ? "from backend_list_volumes: lsblk on the Linux stage, visible roots on bare FW"
              : "no volumes visible from this context",
              x + cw - 560, yy + 4, 14, g_theme.text_dim);
    yy += 40;

    /* ---- volume table (SM-05 rows) ---- */
    int row_h = 58;
    int shown = 0;
    if (S_bc.scroll > S_bc.nvols - BC_VISIBLE) S_bc.scroll = S_bc.nvols - BC_VISIBLE;
    if (S_bc.scroll < 0) S_bc.scroll = 0;
    for (int i = S_bc.scroll; i < S_bc.nvols && shown < BC_VISIBLE; i++, shown++) {
        const VolumeInfo *v = &S_bc.vols[i];
        RowState st = vol_state(v);
        int ry = yy + shown * row_h;

        gfx_round_rect(x, ry, cw, row_h - 6, 10, RGBA(38, 38, 44, 200));
        font_draw(FONT_MONO, "/dev/", x + 14, ry + 8, 14, g_theme.text_dim);
        font_draw(FONT_BOLD, v->name, x + 58, ry + 6, 17, RGB(220, 230, 240));

        char desc[192];
        psa_snprintf(desc, sizeof(desc), "%s%s%s%s%s",
                     v->fstype[0] ? v->fstype : "fs?",
                     v->label[0]  ? " \xc2\xb7 " : "", v->label,
                     v->size[0]   ? " \xc2\xb7 " : "", v->size);
        font_draw(FONT_UI, desc, x + 58, ry + 28, 14, RGB(150, 175, 200));
        if (v->mounted && v->mountpoint[0] && strcmp(v->mountpoint, "/")) {
            font_draw(FONT_UI, v->mountpoint, x + 58 + font_text_w(FONT_UI, desc, 14) + 16,
                      ry + 28, 14, g_theme.text_dim);
        }

        /* state chip */
        const char *chip = vol_chip(st);
        int chw = font_text_w(FONT_BOLD, chip, 13) + 20;
        int chx = x + cw - chw - 196;
        gfx_round_rect(chx, ry + 8, chw, 24, 6, vol_chip_color(st));
        font_draw(FONT_BOLD, chip, chx + 10, ry + 13, 13, RGB(255, 255, 255));

        /* actions: mount/unmount + stage (never on locked/limited rows) */
        int acts = 0;
        if (st != ROW_LOCKED && st != ROW_LIMITED && st != ROW_SOURCE_ONLY_M) {
            int ax = x + cw - 184;
            int id_m = 710 + i, id_s = 730 + i;
            if (ui_button(id_m, ax, ry + 5, 88, 38,
                          st == ROW_UNMOUNTED ? "MOUNT" : "UNMOUNT", 1)) { }
            if (ui_pressed(id_m)) vol_mount(v, st == ROW_UNMOUNTED);
            acts = 1;
            if (st == ROW_STAGEABLE_L || st == ROW_STAGEABLE_W) {
                if (ui_button(id_s, ax + 96, ry + 5, 88, 38, "STAGE", 1)) { }
                if (ui_pressed(id_s)) vol_stage(v);
            }
        }
        (void)acts;
    }
    if (!S_bc.nvols) {
        font_draw(FONT_UI, "no block devices visible from this context - "
                  "on bare FW userland only /mnt/usb0 and /data exist",
                  x + 8, yy + 8, 15, g_theme.text_dim);
        shown = 1;
    } else if (S_bc.nvols > BC_VISIBLE) {
        font_draw(FONT_UI, "+ more devices (up/down scrolls)", x + 8,
                  yy + BC_VISIBLE * row_h + 2, 13, g_theme.text_dim);
    }
    yy += BC_VISIBLE * row_h + 18;

    /* last stage result, same vocabulary as the NEXUS hub */
    if (S_bc.stage_status[0]) {
        uint32_t sc = S_bc.stage_kind == 1 ? RGB(120, 230, 150)
                    : S_bc.stage_kind == 2 ? RGB(235, 200, 120)
                                           : RGB(235, 130, 120);
        font_draw(FONT_BOLD, S_bc.stage_status, x, yy, 16, sc);
        if (S_bc.stage_detail[0])
            font_draw(FONT_UI, S_bc.stage_detail, x, yy + 22, 14, RGB(140, 170, 200));
    } else if (S_bc.payload[0]) {
        char pl[288];
        psa_snprintf(pl, sizeof(pl), "Linux payload: %s", S_bc.payload);
        font_draw(FONT_UI, pl, x, yy, 15, RGB(150, 200, 160));
    }
    yy += 46;

    /* ---- shell previews (chrome showcase - still cosmetic, still honest) */
    if (ui_button(702, x, yy, 250, 44, "Windows shell preview", 0)) { }
    if (ui_button(703, x + 262, yy, 250, 44, "Linux shell preview", 0)) { }
    if (ui_button(704, x + 524, yy, 250, 44, "macOS shell preview", 0)) { }
    if (ui_button(705, x + 786, yy, 250, 44, "Open NEXUS roster", 0)) { }
    if (ui_pressed(702)) {
        desktop_set_os_target(OS_TARGET_WINDOWS);
        wm_open(WIN_BC_WIN, "Command Prompt - Boot Camp", CHROME_WIN, 520, 260, 880, 480, win_shell_draw);
    }
    if (ui_pressed(703)) {
        desktop_set_os_target(OS_TARGET_LINUX);
        wm_open(WIN_BC_LINUX, "GNOME Terminal - Boot Camp", CHROME_LINUX, 560, 300, 880, 480, linux_shell_draw);
    }
    if (ui_pressed(704)) {
        desktop_set_os_target(OS_TARGET_MACOS);
        desktop_toast("macOS Aqua Slate shell restored");
    }
    if (ui_pressed(705)) app_nexus_open();
    yy += 60;

    font_draw(FONT_UI, "STAGE writes /data/NEXUS/boot-select.json - the NEXUS Linux stage"
                       " (nexus-boot-select.sh) reads it and kexecs. Nothing boots from here.",
              x, yy, 14, g_theme.text_dim);
    font_draw(FONT_UI, "Internal NVMe stays LOCKED BY POLICY (upstream blocks the internal SSD on purpose).",
              x, yy + 20, 14, g_theme.text_dim);
    font_draw(FONT_UI, "Shell previews are theme personas inside the sandbox; real bare-metal work:",
              x, yy + 40, 14, g_theme.text_dim);
    font_draw(FONT_UI, "ps5-hackintosh (macOS) and ps5-linux-loader (Linux).",
              x, yy + 60, 14, g_theme.text_dim);

    if (in_clicked(BTN_DOWN) && S_bc.nvols > BC_VISIBLE) S_bc.scroll++;
    if (in_clicked(BTN_UP)) S_bc.scroll--;
}

static void win_shell_draw(Win *w)
{
    /* Reflects the Windows persona version chosen in NEXUS (default 11). */
    const char *ver = desktop_windows_version_build(desktop_get_windows_version());
    char l1[64], l5[64];
    psa_snprintf(l1, sizeof(l1), "Microsoft Windows [Version %s]", ver);
    psa_snprintf(l5, sizeof(l5), "Microsoft Windows [Version %s]", ver);
    static const char *lines[] = {
        NULL,
        "(c) Microsoft Corporation. All rights reserved.",
        "",
        "C:\\Users\\PS5> ver",
        NULL,
        "C:\\Users\\PS5> dir C:\\",
        " Volume in drive C is Windows-SSD",
        " Directory of C:\\",
        "",
        "10/17/2026  09:14 AM    <DIR>          Program Files",
        "10/17/2026  09:14 AM    <DIR>          Users",
        "10/17/2026  09:14 AM    <DIR>          Windows",
        "",
        "C:\\Users\\PS5>"
    };
    lines[0] = l1;
    lines[4] = l5;
    for (int i = 0; i < (int)(sizeof(lines) / sizeof(lines[0])); i++)
        font_draw(FONT_MONO, lines[i], w->x + 16, w->y + 64 + i * 22, 16, RGB(204, 204, 204));
    if (w == wm_top() && (now_ms() / 500) % 2 == 0)
        gfx_rect(w->x + 16 + font_text_w(FONT_MONO, "C:\\Users\\PS5>", 16) + 4,
                 w->y + 64 + 13 * 22 + 2, 9, 17, RGB(204, 204, 204));
}

static void linux_shell_draw(Win *w)
{
    static const char *lines[] = {
        "ps5@sonoma:~$ uname -a",
        "Linux ps5 6.1.0-ps5 #1 SMP aarch64 GNU/Linux",
        "ps5@sonoma:~$ ls /mnt",
        "usb0  usb1  data",
        "ps5@sonoma:~$ neofetch",
        "       .-.        ps5@sonoma",
        "      (o o)       OS: Debian 12 (bookworm) aarch64",
        "      | O \\       Kernel: 6.1.0-ps5",
        "       \\   \\      Shell: bash 5.2.15",
        "        `~~~'     DE: GNOME 43 (PS5GreenApple chrome)",
        "ps5@sonoma:~$"
    };
    for (int i = 0; i < (int)(sizeof(lines) / sizeof(lines[0])); i++)
        font_draw(FONT_MONO, lines[i], w->x + 16, w->y + 62 + i * 24, 16, RGB(214, 220, 229));
}
