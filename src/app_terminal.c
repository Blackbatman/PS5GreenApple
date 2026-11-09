/* app_terminal.c - real shell terminal (popen) + local builtins */
#include "apps.h"
#include "wm.h"
#include "gfx.h"
#include "font.h"
#include "theme.h"
#include "ui.h"
#include "osk.h"
#include "desktop.h"
#include "sysinfo.h"
#include "common.h"
#include "nexus_boot.h"

#define TERM_ROWS 28
#define TERM_COLS 96
#define OUT_LINES 400

typedef struct {
    char lines[OUT_LINES][TERM_COLS];
    int  head;                /* next write index (ring) */
    int  count;
    char input[256];
} Term;

static Term S_t;
static void term_draw(Win *w);   /* forward decl */

static void term_push_line(const char *s)
{
    char tmp[TERM_COLS];
    /* wrap long lines */
    while (strlen(s) > TERM_COLS - 1) {
        int take = TERM_COLS - 1;
        /* avoid splitting mid-word roughly: back up to space */
        for (int i = take; i > take / 2; i--) if (s[i] == ' ') { take = i; break; }
        memcpy(tmp, s, (size_t)take); tmp[take] = 0;
        psa_strcpy(S_t.lines[S_t.head], sizeof(S_t.lines[S_t.head]), tmp);
        S_t.head = (S_t.head + 1) % OUT_LINES;
        if (S_t.count < OUT_LINES) S_t.count++;
        s += take;
        while (*s == ' ') s++;
    }
    psa_strcpy(S_t.lines[S_t.head], sizeof(S_t.lines[S_t.head]), s);
    S_t.head = (S_t.head + 1) % OUT_LINES;
    if (S_t.count < OUT_LINES) S_t.count++;
}

static void banner(void)
{
    term_push_line("PS5GreenApple shell - builtins + sh via popen()");
    term_push_line("Type 'help' for commands. L1: close keyboard, R1: open keyboard.");
    term_push_line("");
}

/* ---------------- local builtins (work even with -DNO_SHELL) ---------------- */

/* Small apple glyph drawn with the mono font, fastfetch-style. Hand-drawn
 * for this project - no external art, everything is font_draw text. */
static const char *const S_fetch_art[] = {
    "          c.",
    "       .dMMb",
    "     .dMMMMMb",
    "    dMMMMMMMMb",
    "    MMMMMMMMMM:",
    "    MMMMMMMMMMM",
    "    'YMMMMMMP'",
    "      `YMMY'",
};
#define FETCH_ART_ROWS (int)(sizeof(S_fetch_art) / sizeof(S_fetch_art[0]))

static void term_fastfetch(void)
{
    static SysInfo si;
    char up[32];
    sysinfo_collect(&si);
    sysinfo_uptime_str(up, sizeof(up));

    /* info rows built at runtime (rows 0/1 are the user banner) */
    char kv[12][TERM_COLS];
    int n = 0;
    psa_snprintf(kv[n++], TERM_COLS, "OS:       PS5GreenApple " PSA_VERSION " (Sonoma-style userland)");
    psa_snprintf(kv[n++], TERM_COLS, "Host:     Sony PlayStation 5 - AMD Oberon APU");
    psa_snprintf(kv[n++], TERM_COLS, "Kernel:   %s", si.kernel);
    psa_snprintf(kv[n++], TERM_COLS, "Firmware: %s", si.fw);
    psa_snprintf(kv[n++], TERM_COLS, "CPU:      AMD Zen 2 - 8 cores / 16 threads");
    psa_snprintf(kv[n++], TERM_COLS, "GPU:      RDNA1 Cyan Skillfish (1002:13fc), not accessed");
    psa_snprintf(kv[n++], TERM_COLS, "Memory:   16 GB GDDR6 unified @ 448 GB/s");
    psa_snprintf(kv[n++], TERM_COLS, "Network:  Sony Salina GbE (104d:9104)");
    psa_snprintf(kv[n++], TERM_COLS, "Wireless: NXP IW620 Wi-Fi / BT combo");
    psa_snprintf(kv[n++], TERM_COLS, "Display:  %s", si.display);
    psa_snprintf(kv[n++], TERM_COLS, "Shell:    builtins + sh via popen()");
    psa_snprintf(kv[n++], TERM_COLS, "Uptime:   %s", up);

    const int rows = n + 2;                    /* banner rows + info rows */
    for (int i = 0; i < rows; i++) {
        const char *art = (i < FETCH_ART_ROWS) ? S_fetch_art[i] : "";
        const char *txt = "";
        if (i == 0)      txt = "user@ps5greenapple";
        else if (i == 1) txt = "---------------------------";
        else if (i - 2 < n) txt = kv[i - 2];

        char line[TERM_COLS];
        for (int c = 0; c < 26; c++) line[c] = ' ';
        line[26] = 0;
        for (int c = 0; art[c] && c < 26; c++) line[c] = art[c];
        {
            size_t len = strlen(line);
            psa_snprintf(line + len, sizeof(line) - len, "%s", txt);
        }
        term_push_line(line);
    }
    term_push_line("");
}

static void term_hackintosh_note(void)
{
    term_push_line("Want REAL macOS on the PS5 (bare-metal XNU via OpenCore)?");
    term_push_line("See github.com/rodri0x/ps5-hackintosh - a true hackintosh");
    term_push_line("chain for FW 13.42 fat consoles. Their published hardware");
    term_push_line("research (Oberon, Salina, IW620) informed this System Report.");
    term_push_line("PS5GreenApple is the userland sibling: same console, zero");
    term_push_line("kernel access, ships as one ELF.");
    term_push_line("");
}

/* greapple-v2 Patch 4: show the staged boot intent + WHY the last
 * Linux-stage run did (or did not) boot - straight from the selector's
 * own boot-log.txt, so a dead console still tells the truth. */
static void term_nexus_status(void)
{
    char sum[128];
    nexus_status_summary(nexus_data_dir(), sum, sizeof(sum));
    term_push_line("staged intent: ");
    term_push_line(sum);
    char log[1024];
    if (nexus_read_last_status(nexus_data_dir(), log, sizeof(log)) == 0) {
        term_push_line("last Linux-stage decisions (boot-log.txt):");
        /* push each line of the tail individually */
        char *save = NULL;
        for (char *ln = strtok_r(log, "\n", &save); ln;
             ln = strtok_r(NULL, "\n", &save))
            term_push_line(ln);
    } else {
        term_push_line("no boot-log yet - the NEXUS Linux stage has not run");
    }
    term_push_line("");
}

/* returns 1 if the command was handled locally (no popen) */
static int term_builtin(const char *cmd)
{
    while (*cmd == ' ') cmd++;
    if (!strncmp(cmd, "help", 4) && (!cmd[4] || cmd[4] == ' ')) {
        term_push_line("Builtins:");
        term_push_line("  help          this text");
        term_push_line("  fastfetch     system summary with apple art (alias: neofetch)");
        term_push_line("  hackintosh    notes on real bare-metal macOS on PS5");
        term_push_line("  nexus-status  staged boot intent + Linux-stage log");
        term_push_line("  uptime        session uptime");
        term_push_line("  clear         clear the scrollback");
        term_push_line("Everything else runs through sh via popen().");
        term_push_line("");
        return 1;
    }
    if (!strncmp(cmd, "fastfetch", 9) && (!cmd[9] || cmd[9] == ' ')) { term_fastfetch(); return 1; }
    if (!strncmp(cmd, "neofetch", 8) && (!cmd[8] || cmd[8] == ' ')) { term_fastfetch(); return 1; }
    if (!strncmp(cmd, "hackintosh", 10) && (!cmd[10] || cmd[10] == ' ')) { term_hackintosh_note(); return 1; }
    if (!strncmp(cmd, "nexus-status", 12) && (!cmd[12] || cmd[12] == ' ')) { term_nexus_status(); return 1; }
    if (!strncmp(cmd, "uptime", 6) && (!cmd[6] || cmd[6] == ' ')) {
        char up[32];
        term_push_line(sysinfo_uptime_str(up, sizeof(up)));
        term_push_line("");
        return 1;
    }
    if (!strncmp(cmd, "clear", 5) && (!cmd[5] || cmd[5] == ' ')) {
        S_t.head = 0; S_t.count = 0;
        banner();
        return 1;
    }
    return 0;
}

void app_terminal_run(const char *cmd)
{
    if (!cmd || !*cmd) return;
    char prompt[300];
    psa_snprintf(prompt, sizeof(prompt), "PS5:/> %s", cmd);
    term_push_line(prompt);

    if (term_builtin(cmd)) return;

#ifdef NO_SHELL
    term_push_line("shell disabled (built with NO_SHELL)");
#else
    char cmdline[300];
    psa_snprintf(cmdline, sizeof(cmdline), "%s 2>&1", cmd);
    FILE *f = popen(cmdline, "r");
    if (!f) { term_push_line("popen failed"); return; }
    char buf[512];
    int n = 0;
    while (fgets(buf, sizeof(buf), f) && n < 64) {
        size_t l = strlen(buf);
        while (l && (buf[l - 1] == '\n' || buf[l - 1] == '\r')) buf[--l] = 0;
        if (l) { term_push_line(buf); n++; }
    }
    pclose(f);
    if (!n) term_push_line("(no output)");
#endif
    term_push_line("");
}

void app_terminal_open(void)
{
    if (!wm_find(WIN_TERMINAL)) {
        memset(&S_t, 0, sizeof(S_t));
        banner();
        app_terminal_run("uname -a");
        wm_open(WIN_TERMINAL, "Terminal", CHROME_MAC, 360, 130, 1200, 720, term_draw);
    } else {
        wm_raise(wm_find(WIN_TERMINAL));
    }
}

static void term_quick(int id, const char *cmd, int x, int y, int w, int h)
{
    if (ui_button(id, x, y, w, h, cmd, 0)) { /* visual only */ }
    if (ui_pressed(id)) app_terminal_run(cmd);
}

void term_draw(Win *w)
{
    int pad = 20;
    int x = w->x + pad, y = w->y + 58;
    int cw = w->w - 2 * pad;
    int ch = w->h - 58 - 150;

    /* output area */
    gfx_round_rect(x, y, cw, ch, 10, RGB(12, 12, 16));
    gfx_push_clip(x + 1, y + 1, cw - 2, ch - 2);
    int line_h = 21;
    int max_lines = (ch - 16) / line_h;
    int start = S_t.count - max_lines;
    if (start < 0) start = 0;
    for (int i = 0; i < max_lines && start + i < S_t.count; i++) {
        const char *ln = S_t.lines[(S_t.head - S_t.count + start + i + 2 * OUT_LINES) % OUT_LINES];
        uint32_t c = !strncmp(ln, "PS5:/> ", 7) ? RGB(120, 220, 130) : RGB(200, 205, 215);
        font_draw(FONT_MONO, ln, x + 12, y + 10 + i * line_h, 16, c);
    }
    gfx_pop_clip();

    /* quick commands */
    int qy = y + ch + 12;
    term_quick(300, "help",      x,          qy, 110, 38);
    term_quick(301, "fastfetch", x + 118,    qy, 130, 38);
    term_quick(305, "uptime",    x + 256,    qy, 110, 38);
    term_quick(302, "ls",        x + 374,    qy, 110, 38);
    term_quick(303, "sysinfo",   x + 492,    qy, 130, 38);
    term_quick(306, "clear",     x + 630,    qy, 110, 38);

    /* input line */
    int iy = qy + 48;
    gfx_round_rect(x, iy, cw, 44, 10, g_theme.input_bg);
    font_draw(FONT_MONO, "PS5:/>", x + 12, iy + 12, 17, RGB(120, 220, 130));
    font_draw(FONT_MONO, S_t.input, x + 86, iy + 12, 17, RGB(230, 230, 240));
    if (!osk_active()) {
        const char *hint = "X: keyboard";
        font_draw(FONT_UI, hint, x + cw - font_text_w(FONT_UI, hint, 15) - 14, iy + 14, 15, g_theme.text_dim);
    }
    ui_add_hotspot(304, x, iy, cw, 44, "terminal-input");

    if (ui_pressed(304) || (in_clicked(BTN_R1) && !osk_active())) {
        osk_open(S_t.input, sizeof(S_t.input), "Terminal - type a command", OSK_FLAG_ENTER_CLOSES);
    }
    /* command submitted? (keyboard may already be closed by Enter) */
    if (osk_enter_pressed()) {
        char cmd[256];
        psa_strcpy(cmd, sizeof(cmd), S_t.input);
        S_t.input[0] = 0;
        app_terminal_run(cmd);
    }
}
