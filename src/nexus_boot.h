/* nexus_boot.h - NEXUS boot-intent staging (the greapple-v2 contract)
 *
 * PS5GreenApple v2.1 turns the NEXUS hub into Stage A of the real boot flow:
 * the hub writes /data/NEXUS/boot-select.json (the "boot intent"); the NEXUS
 * Linux stage reads it (bootchain/kexec/nexus-boot-select.sh) and dispatches.
 * The app itself never boots anything - it has no kernel access, and that
 * stays true. See nexus-hub/greapple-v2/README.md (NEXUS-OS) for the spec
 * and agents/state-machines.json SM-01 "Boot Intent Contract" for the
 * machine this code implements.
 *
 * Schema (fixed, version 1 - three writers, one reader):
 *   {"version":1,"target":"macos|windows|linux","flavor":"arch|ubuntu|...",
 *    "staged_at":"YYYY-MM-DD HH:MM:SS","staged_by":"PS5GreenApple v2.1"}
 * "flavor" is only valid (and only present) with target "linux".
 */
#ifndef NEXUS_BOOT_H
#define NEXUS_BOOT_H
#include <stddef.h>
#include "common.h"

#define NEXUS_SELECT_VERSION 1
#define NEXUS_STAGED_BY      "PS5GreenApple v2.1"

/* Root that both stages see. PS5: the shared console storage. Host: a local
 * sandbox dir (env NEXUS_DATA_DIR overrides - used by the shot scripts and
 * the unit tests; never honored on PS5). */
const char *nexus_data_dir(void);

/* Preset base = the boot USB root holding PS5-built kernels, exactly the
 * table chainload-linux.sh consumes: <base>/linux/<flavor>/vmlinuz.
 * PS5: /mnt/usb0 (the Linux-stage convention). Host: ./preset-fixture
 * (env NEXUS_PRESET_BASE overrides), seeded by `make shots`. */
const char *nexus_preset_base(void);

/* ---- the 8-flavor roster. MUST stay in sync with
 * bootchain/kexec/chainload-linux.sh (and the hub UI order in
 * app_nexus.c: Ubuntu, Fedora, Arch, Debian, CachyOS, Nobara, Mint,
 * Omarchy). One source of truth here so both apps agree. ---- */
int         nexus_flavor_count(void);
const char *nexus_flavor_slug(int idx);      /* 0..7 -> "ubuntu".. */
int         nexus_flavor_known(const char *slug);
int         nexus_flavor_preset_present(const char *flavor);
            /* file_exists(<base>/linux/<flavor>/vmlinuz); the same artifact
             * chainload-linux.sh die()s on when missing. */

/* Write <data_dir>/NEXUS/boot-select.json atomically:
 * write boot-select.json.tmp -> fflush -> fsync -> rename. A hub crash
 * mid-write can therefore never leave a half-written intent (SM-01
 * invariant 1), and the previous staged intent survives a failed stage.
 * Returns 0 on success; on failure returns nonzero and fills errbuf. */
int nexus_write_select(const char *data_dir,
                       const char *target, const char *flavor,
                       char *errbuf, size_t errlen);

/* Parsed view of the currently staged intent (if any). */
typedef struct NexusStaged {
    int  present;                /* file exists */
    int  version_ok;             /* version field == NEXUS_SELECT_VERSION */
    int  target_ok;              /* macos | windows | linux */
    int  flavor_ok;              /* non-linux: no flavor needed; linux: known */
    char target[16];
    char flavor[24];
    char staged_at[32];          /* raw "YYYY-MM-DD HH:MM:SS" (UTC) */
    long age_s;                  /* seconds since staged_at (F-C: surfaced) */
} NexusStaged;

/* Returns 0 when a staged intent was read (present==1), 1 when none is
 * staged, <0 on unreadable/corrupt file (errbuf carries the reason).
 * Never executes anything - read-only, like the status line should be. */
int nexus_read_staged(const char *data_dir, NexusStaged *out,
                      char *errbuf, size_t errlen);

/* Tail of <data_dir>/NEXUS/boot-log.txt (written by the Linux-stage
 * selector): the last 8 lines, '\n'-joined, so users can see WHY a boot
 * did not happen. Returns 0 with content, nonzero when no log exists. */
int nexus_read_last_status(const char *data_dir, char *out, size_t outlen);

/* One-line hub summary: "target=linux flavor=omarchy age=34s" or
 * "no intent staged". Used by the NEXUS status line and the terminal
 * `nexus-status` builtin. */
void nexus_status_summary(const char *data_dir, char *out, size_t outlen);

/* ---- real volume enumeration (greapple-v2 Patch 3, SM-05) ----
 * Shared lsblk walker: runs `lsblk -rno NAME,FSTYPE,LABEL,SIZE,MOUNTPOINT`
 * through popen (Linux stage / host), decodes lsblk's \xNN escapes, and
 * calls cb per row. Returns the row count (0 also when lsblk is absent).
 * Each backend decides its own fallback: the dump/host backend has none,
 * the PS5 SDL2 backend falls back to the bare-FW LIMITED roots. */
int  nexus_lsblk_walk(bootcamp_volume_cb cb, void *user);

/* Parse one raw lsblk line (positional fill: NAME always present, fields
 * at the end may be missing, MOUNTPOINT is the trailing "/..." token).
 * Returns 1 when a device row was extracted. Unit-tested. */
int  nexus_parse_lsblk_line(const char *line, VolumeInfo *out);

/* ---- guarded stage: the SM-01 writer path with the app status lines ----
 * One implementation so the NEXUS hub and Boot Camp can never drift apart
 * in what they tell the user. Fills:
 *   status - exactly one of the spec lines:
 *     "STAGED · will boot on next Linux-stage run"
 *     "SIMULATED · this flavor has no PS5 kernel staged"
 *     "STAGE FAILED · check /data writable"
 *   detail - one honest follow-up line (chain note, or the write error).
 * Returns 0 = intent staged, 1 = SIMULATED (nothing written), -1 = failed
 * (nothing written; the previous intent survives untouched). */
int nexus_stage_guarded(const char *target, const char *flavor,
                        char *status, size_t statusn,
                        char *detail, size_t detailn);

#endif /* NEXUS_BOOT_H */
