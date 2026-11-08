/* bootmgr.c - NEXUS Boot Manager engine (see bootmgr.h) */
#include "bootmgr.h"

#include <stdio.h>
#include <stdlib.h>

/* ------------------------------------------------------------------ */
/* Catalog. Statuses are factual as of 2026-11 and kept deliberately   */
/* conservative - see docs/BOOT-MANAGER.md for the full analysis.      */

const BMEntry g_boot_entries[] = {
    /* ---------------- macOS ---------------- */
    {
        "macOS 12 Monterey", "APPLE MACINTOSH (BARE METAL)", BM_MACOS,
        "BARE METAL possible - one boot per jailbreak (FW 13.42 only)",
        "ps5-linux-loader -> Linux -> crash-kexec -> EDK2 UEFI payload -> "
        "OpenCore -> XNU. Needs a Mac to build the disk + EFI, USB SSD, HDMI.",
        "No local ISO; follow kholia/OSX-KVM to run macOS in QEMU/KVM here.",
        NULL,
        "rodri0x/ps5-hackintosh (MIT) + kholia/OSX-KVM"
    },
    /* ---------------- Windows ---------------- */
    {
        "Windows 11", "MICROSOFT WINDOWS (X64)", BM_WINDOWS,
        "NOT BOOTABLE on PS5 - no AMD RDNA1/NVMe drivers exist",
        "No known path: PS5 boot chain is closed and no Windows driver "
        "stack has ever been produced for its hardware.",
        "Boots a real Windows 11 VM from your install ISO (UEFI + virtio).",
        "windows11.iso",
        "QEMU (GPL-2.0) - virtualization only, no PS5 involvement"
    },
    {
        "Windows 10", "MICROSOFT WINDOWS (X64)", BM_WINDOWS,
        "NOT BOOTABLE on PS5 - same driver gap as Windows 11",
        "No known path; see above.",
        "Boots a real Windows 10 VM from your install ISO (UEFI).",
        "windows10.iso",
        "QEMU (GPL-2.0) - virtualization only, no PS5 involvement"
    },
    {
        "Windows 7", "MICROSOFT WINDOWS (LEGACY)", BM_WINDOWS,
        "NOT BOOTABLE on PS5 - same driver gap as Windows 11",
        "No known path; see above.",
        "Boots a real Windows 7 VM from your install ISO (legacy BIOS).",
        "windows7.iso",
        "QEMU (GPL-2.0) - virtualization only, no PS5 involvement"
    },
    /* ---------------- Linux: official ps5-linux-image flavors ------- */
    {
        "CachyOS", "LINUX (ARCH-BASED, GAMING)", BM_LINUX,
        "RUNS on PS5 - official ps5-linux-image flavor (Gamescope + Steam)",
        "Jailbreak -> send ps5-linux-loader.elf to port 9021 -> rest mode -> "
        "wake into the USB distro image built by ps5-linux-image.",
        "Boots a real CachyOS live VM from your ISO.",
        "cachyos.iso",
        "ps5-linux/ps5-linux-image + CachyOS/linux-cachyos"
    },
    {
        "Ubuntu", "LINUX (OFFICIAL PS5 FLAVOR)", BM_LINUX,
        "RUNS on PS5 - official ps5-linux-image flavor",
        "Same chain as CachyOS; the image builder emits an Ubuntu USB image.",
        "Boots a real Ubuntu live VM from your ISO.",
        "ubuntu.iso",
        "ps5-linux/ps5-linux-image"
    },
    {
        "Arch Linux", "LINUX (OFFICIAL PS5 FLAVOR)", BM_LINUX,
        "RUNS on PS5 - official ps5-linux-image flavor",
        "Same chain; this is the image the ps5-hackintosh bring-up uses.",
        "Boots a real Arch live VM from your ISO.",
        "arch.iso",
        "ps5-linux/ps5-linux-image"
    },
    {
        "Fedora", "LINUX (OFFICIAL PS5 FLAVOR)", BM_LINUX,
        "RUNS on PS5 - official ps5-linux-image flavor",
        "Same chain as CachyOS; the image builder emits a Fedora USB image.",
        "Boots a real Fedora live VM from your ISO.",
        "fedora.iso",
        "ps5-linux/ps5-linux-image"
    },
    /* ---------------- Linux: community rebuilds --------------------- */
    {
        "Nobara", "LINUX (FEDORA-BASED, GAMING)", BM_LINUX,
        "COMMUNITY rebuild - not an official ps5-linux-image flavor",
        "Rebuild a Nobara rootfs on top of the ps5-linux kernel via the "
        "image builder; treat as experimental.",
        "Boots a real Nobara live VM from your ISO.",
        "nobara.iso",
        "Nobara-Project/nobara-images"
    },
    {
        "Linux Mint", "LINUX (UBUNTU/DEBIAN-BASED)", BM_LINUX,
        "COMMUNITY rebuild - not an official ps5-linux-image flavor",
        "Rebuild path via the image builder; experimental.",
        "Boots a real Linux Mint live VM from your ISO.",
        "linuxmint.iso",
        "linuxmint/cinnamon + ps5-linux/ps5-linux-image"
    },
    {
        "Omarchy", "LINUX (ARCH-BASED, HYPRLAND)", BM_LINUX,
        "COMMUNITY rebuild - not an official ps5-linux-image flavor",
        "Rebuild path via the image builder; experimental.",
        "Boots a real Omarchy VM from your ISO.",
        "omarchy.iso",
        "omacom/omarchy (MIT)"
    }
};

const int g_boot_entry_count = (int)(sizeof(g_boot_entries) / sizeof(g_boot_entries[0]));

/* ------------------------------------------------------------------ */

#ifndef __PS5__
static void bm_home(char *out, int n)
{
    const char *h = getenv("HOME");
#if defined(_WIN32)
    if (!h || !*h) h = getenv("USERPROFILE");
#endif
    if (!h || !*h) h = ".";
    psa_strcpy(out, (size_t)n, h);
}
#endif /* !__PS5__ */

int bm_iso_path(int idx, char *out, int n)
{
    if (idx < 0 || idx >= g_boot_entry_count || !g_boot_entries[idx].iso)
        return -1;
#if defined(__PS5__)
    psa_snprintf(out, (size_t)n, "%s/iso/%s", PSA_DATA_DIR, g_boot_entries[idx].iso);
#else
    {
        char home[512];
        bm_home(home, (int)sizeof(home));
        psa_snprintf(out, (size_t)n, "%s/PS5GreenApple/ISOs/%s",
                     home, g_boot_entries[idx].iso);
    }
#endif
    return 0;
}

int bm_can_launch(int idx)
{
#if defined(__PS5__)
    (void)idx;
    return 0;                      /* userland payload: never boots anything */
#else
    char path[640];
    if (bm_iso_path(idx, path, (int)sizeof(path)) != 0) return 0;
    return file_exists(path) ? 1 : 0;
#endif
}

void bm_qemu_preview(int idx, char *out, int n)
{
    const BMEntry *e;
    char iso[640];

    out[0] = '\0';
    if (idx < 0 || idx >= g_boot_entry_count) return;
    e = &g_boot_entries[idx];
    if (!e->iso || bm_iso_path(idx, iso, (int)sizeof(iso)) != 0) {
        psa_strcpy(out, (size_t)n, "(no VM for this entry - see ps5_route)");
        return;
    }
#if defined(__PS5__)
    (void)iso;
    psa_strcpy(out, (size_t)n, "(VM launch is available on desktop ports only)");
#elif defined(__APPLE__)
    psa_snprintf(out, (size_t)n,
        "qemu-system-x86_64 -accel hvf -accel tcg -m 4096 -smp 4 "
        "-cdrom \"%s\" -boot d", iso);
#elif defined(_WIN32)
    psa_snprintf(out, (size_t)n,
        "qemu-system-x86_64 -accel whpx -accel tcg -m 4096 -smp 4 "
        "-cdrom \"%s\" -boot d", iso);
#else
    psa_snprintf(out, (size_t)n,
        "qemu-system-x86_64 -accel kvm -accel tcg -m 4096 -smp 4 "
        "-cdrom \"%s\" -boot d", iso);
#endif
}

#if !defined(__PS5__)

/* escape embedded double quotes so the path survives system() quoting */
static void shell_quote(char *out, int n, const char *s)
{
    int o = 0;
    out[o++] = '"';
    for (; *s && o < n - 3; s++) {
        if (*s == '"') { if (o < n - 4) out[o++] = '\\'; }
        out[o++] = *s;
    }
    out[o++] = '"';
    out[o] = '\0';
}

int bm_launch(int idx, char *err, int n)
{
    char cmd[1600], iso_q[680], iso[640];
    const BMEntry *e;
    int rc;

    err[0] = '\0';
    if (idx < 0 || idx >= g_boot_entry_count) {
        psa_strcpy(err, (size_t)n, "invalid entry");
        return -1;
    }
    e = &g_boot_entries[idx];
    if (!e->iso) {
        psa_strcpy(err, (size_t)n,
                   "no ISO workflow for this entry - follow the documented route");
        return -1;
    }
    if (bm_iso_path(idx, iso, (int)sizeof(iso)) != 0) {
        psa_strcpy(err, (size_t)n, "cannot build ISO path");
        return -1;
    }
    if (!file_exists(iso)) {
        psa_snprintf(err, (size_t)n,
                     "ISO not found - place it at %s", iso);
        return -1;
    }

    shell_quote(iso_q, (int)sizeof(iso_q), iso);
    bm_qemu_preview(idx, cmd, (int)sizeof(cmd));

    /* swap the preview's trailing -cdrom argument for the quoted one */
    {
        char final_cmd[1600];
        char *cut = strstr(cmd, "-cdrom \"");
        if (cut) {
            size_t keep = (size_t)(cut - cmd);
            if (keep < sizeof(final_cmd) - 1) {
                memcpy(final_cmd, cmd, keep);
                final_cmd[keep] = '\0';
                psa_snprintf(final_cmd + keep, sizeof(final_cmd) - keep,
                             "-cdrom %s -boot d", iso_q);
                rc = system(final_cmd);
                if (rc == -1) {
                    psa_strcpy(err, (size_t)n, "could not spawn QEMU "
                               "(is qemu-system-x86_64 installed?)");
                    return -1;
                }
                return 0;
            }
        }
    }

    /* fallback: run the preview as-is (no quotes needed -> plain paths) */
    rc = system(cmd);
    if (rc == -1) {
        psa_strcpy(err, (size_t)n, "could not spawn QEMU");
        return -1;
    }
    return 0;
}

#else /* __PS5__ */

int bm_launch(int idx, char *err, int n)
{
    (void)idx;
    psa_strcpy(err, (size_t)n,
               "PS5 userland payload cannot boot OSes - "
               "see docs/BOOT-MANAGER.md for the real chains");
    return -1;
}

#endif /* __PS5__ */
