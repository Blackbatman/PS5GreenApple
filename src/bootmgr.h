/* bootmgr.h - NEXUS Boot Manager: chain-load catalog + desktop VM launcher
 *
 * What this module IS:
 *   - a data-driven catalog of operating systems the NEXUS hub can talk
 *     about, with an HONEST status per platform, and
 *   - on desktop ports (macOS / Windows / Linux builds), a launcher that
 *     spawns a real local QEMU virtual machine from a user-provided ISO.
 *
 * What this module IS NOT:
 *   - it never reboots, chain-loads or otherwise boots any OS on the PS5.
 *     PS5GreenApple is an unprivileged userland payload; booting another
 *     OS requires the kernel-level chains documented in docs/BOOT-MANAGER.md
 *     (ps5-linux-loader for Linux, rodri0x/ps5-hackintosh for bare-metal
 *     macOS). The catalog describes those chains and credits them.
 */
#ifndef BOOTMGR_H
#define BOOTMGR_H

#include "common.h"

typedef enum {
    BM_MACOS = 0,
    BM_WINDOWS,
    BM_LINUX
} BMKind;

typedef struct BMEntry {
    const char *name;         /* "CachyOS"                               */
    const char *family;       /* "LINUX (ARCH-BASED)"                    */
    BMKind      kind;
    const char *ps5_status;   /* honest one-liner for the PS5 column     */
    const char *ps5_route;    /* how people actually run it on a PS5     */
    const char *desktop_hint; /* what the desktop launcher does          */
    const char *iso;          /* expected ISO filename, NULL = no VM     */
    const char *credit;       /* the repo that makes this possible       */
} BMEntry;

extern const BMEntry g_boot_entries[];
extern const int     g_boot_entry_count;

/* Where an ISO for entry `idx` is expected. Desktop ports:
 *   $HOME (or %USERPROFILE%) /PS5GreenApple/ISOs/<iso>
 * PS5 (display only): /data/PS5GreenApple/iso/<iso>
 * Returns 0 on success. */
int bm_iso_path(int idx, char *out, int n);

/* 1 when this port can actually spawn a VM for `idx`
 * (host build + entry has an ISO + the ISO file exists). */
int bm_can_launch(int idx);

/* Build (not run) the qemu command line for `idx`. */
void bm_qemu_preview(int idx, char *out, int n);

/* Spawn the VM (desktop ports only). Returns 0 when the command was
 * handed to the OS, -1 with a reason in `err` otherwise. On PS5 this
 * always returns -1 with a clear "desktop ports only" reason. */
int bm_launch(int idx, char *err, int n);

#endif /* BOOTMGR_H */
