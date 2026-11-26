/* backend_sdl2.c - PS5 (and desktop Linux) SDL2 backend
 *
 * On PS5 the payload-sdk SDL2 port maps a 1920x1080 ARGB8888 surface to
 * SceVideoOut. SDL presents our owned software canvas.
 * DualSense is exposed through SDL_GameController.
 */
#include "common.h"
#include "gfx.h"
#include "nexus_boot.h"
#include <SDL.h>

uint64_t g_vclock = 0;
static SDL_Window *S_win;
static SDL_Surface *S_canvas;
static FILE *S_boot_log;
static int S_presented;
static int S_should_close = 0;
static SDL_GameController *S_pad;
static int S_mouse_down = 0;      /* host mouse left button = touchpad click */

static int btn_map(int b)
{
    switch (b) {
    case SDL_CONTROLLER_BUTTON_A:             return BTN_CROSS;
    case SDL_CONTROLLER_BUTTON_B:             return BTN_CIRCLE;
    case SDL_CONTROLLER_BUTTON_X:             return BTN_SQUARE;
    case SDL_CONTROLLER_BUTTON_Y:             return BTN_TRIANGLE;
    case SDL_CONTROLLER_BUTTON_LEFTSHOULDER:  return BTN_L1;
    case SDL_CONTROLLER_BUTTON_RIGHTSHOULDER: return BTN_R1;
    case SDL_CONTROLLER_BUTTON_START:         return BTN_OPTIONS;
    case SDL_CONTROLLER_BUTTON_BACK:          return BTN_SHARE;
    case SDL_CONTROLLER_BUTTON_GUIDE:         return BTN_PS;
    case SDL_CONTROLLER_BUTTON_TOUCHPAD:      return BTN_TOUCHPAD;
    case SDL_CONTROLLER_BUTTON_LEFTSTICK:     return BTN_L3;
    case SDL_CONTROLLER_BUTTON_RIGHTSTICK:    return BTN_R3;
    default: return 0;
    }
}

/* The PS5 SDL2 port omits the SDL_NumGameControllers() convenience wrapper;
 * emulate it through the canonical joystick enumeration so both host SDL and
 * the console build share one code path. */
static int pad_controller_count(void)
{
    int n = 0;
    int total = SDL_NumJoysticks();
    for (int i = 0; i < total; i++)
        if (SDL_IsGameController(i))
            n++;
    return n;
}

static int report_sdl(const char *call, int result)
{
    FILE *out = S_boot_log ? S_boot_log : stderr;
    if (result < 0) fprintf(out, "%s -> %d | SDL_GetError: %s\n", call, result, SDL_GetError());
    else fprintf(out, "%s -> %d\n", call, result);
    fflush(out);
    return result;
}

int video_init(int argc, char **argv)
{
    (void)argc; (void)argv;
    S_presented = 0;
    S_should_close = 0;
#ifdef __PS5__
    ensure_dir(PSA_DATA_DIR);
    S_boot_log = fopen(PSA_DATA_DIR "/boot.log", "w");
    if (!S_boot_log) perror(PSA_DATA_DIR "/boot.log");
    const Uint32 flags = 0;
#else
    const Uint32 flags = SDL_WINDOW_SHOWN | SDL_WINDOW_ALLOW_HIGHDPI;
#endif
    FILE *out = S_boot_log ? S_boot_log : stderr;
    fputs("Calling SDL_Init\n", out);
    fflush(out);
    if (report_sdl("SDL_Init", SDL_Init(SDL_INIT_VIDEO | SDL_INIT_GAMECONTROLLER)) < 0)
        goto fail;
    fprintf(out, "Calling SDL_CreateWindow(%dx%d, flags=0x%x)\n", PSA_W, PSA_H, (unsigned)flags);
    fflush(out);
    S_win = SDL_CreateWindow("PS5GreenApple - macOS Environment Simulation Port",
                            SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED, PSA_W, PSA_H, flags);
    if (report_sdl("SDL_CreateWindow", S_win ? 0 : -1) < 0) goto fail;
    fputs("Calling SDL_GetWindowSurface\n", out);
    fflush(out);
    if (report_sdl("SDL_GetWindowSurface", SDL_GetWindowSurface(S_win) ? 0 : -1) < 0) goto fail;
    S_canvas = SDL_CreateRGBSurfaceWithFormat(0, PSA_W, PSA_H, 32, SDL_PIXELFORMAT_ARGB8888);
    if (report_sdl("SDL_CreateRGBSurfaceWithFormat", S_canvas ? 0 : -1) < 0) goto fail;
    if (report_sdl("SDL_SetSurfaceBlendMode", SDL_SetSurfaceBlendMode(S_canvas, SDL_BLENDMODE_NONE)) < 0)
        goto fail;
    gfx_init(S_canvas->pixels, PSA_W, PSA_H);
    if (pad_controller_count() > 0) S_pad = SDL_GameControllerOpen(0);
    return 0;

fail:
    video_shutdown();
    return 1;
}

static void poll_pad(void)
{
    int mask = 0;
    if (pad_controller_count() > 0) {
        if (!S_pad) S_pad = SDL_GameControllerOpen(0);
        if (S_pad) {
            for (int b = 0; b < SDL_CONTROLLER_BUTTON_MAX; b++)
                if (SDL_GameControllerGetButton(S_pad, (SDL_GameControllerButton)b))
                    mask |= btn_map(b);
            /* dpad via hat-style buttons */
            if (SDL_GameControllerGetButton(S_pad, SDL_CONTROLLER_BUTTON_DPAD_UP))    mask |= BTN_UP;
            if (SDL_GameControllerGetButton(S_pad, SDL_CONTROLLER_BUTTON_DPAD_DOWN))  mask |= BTN_DOWN;
            if (SDL_GameControllerGetButton(S_pad, SDL_CONTROLLER_BUTTON_DPAD_LEFT))  mask |= BTN_LEFT;
            if (SDL_GameControllerGetButton(S_pad, SDL_CONTROLLER_BUTTON_DPAD_RIGHT)) mask |= BTN_RIGHT;
            /* triggers as buttons */
            if (SDL_GameControllerGetAxis(S_pad, SDL_CONTROLLER_AXIS_TRIGGERLEFT)  > 12000) mask |= BTN_L2;
            if (SDL_GameControllerGetAxis(S_pad, SDL_CONTROLLER_AXIS_TRIGGERRIGHT) > 12000) mask |= BTN_R2;
            /* left stick nudges the pointer. Touch/mouse sources write
             * g_in.mx/my directly in video_poll() and take precedence:
             * the stick only moves the pointer while actually deflected,
             * and always continues from wherever the pointer currently is. */
            int lx = SDL_GameControllerGetAxis(S_pad, SDL_CONTROLLER_AXIS_LEFTX);
            int ly = SDL_GameControllerGetAxis(S_pad, SDL_CONTROLLER_AXIS_LEFTY);
            if (abs(lx) > 4000 || abs(ly) > 4000) {
                int px = g_in.mx + lx / 12000, py = g_in.my + ly / 12000;
                if (px < 0) px = 0;
                if (px >= PSA_W) px = PSA_W - 1;
                if (py < 0) py = 0;
                if (py >= PSA_H) py = PSA_H - 1;
                g_in.mx = px; g_in.my = py;
            }
        }
    }
    g_in.buttons = mask;
}

void video_poll(void)
{
    static uint64_t last = 0;
    uint64_t now = SDL_GetTicks();
    g_vclock = now;

    int prev = g_in.buttons;
    int mask = 0;

    SDL_Event ev;
    while (SDL_PollEvent(&ev)) {
        switch (ev.type) {
        case SDL_QUIT: S_should_close = 1; break;
        case SDL_CONTROLLERDEVICEADDED: if (!S_pad) S_pad = SDL_GameControllerOpen(ev.cdevice.which); break;
        case SDL_CONTROLLERDEVICEREMOVED: if (S_pad) { SDL_GameControllerClose(S_pad); S_pad = NULL; } break;
        case SDL_KEYDOWN: {
            int b = 0;
            switch (ev.key.keysym.sym) {
            case SDLK_RETURN: case SDLK_KP_ENTER: b = BTN_CROSS; break;
            case SDLK_BACKSPACE: case SDLK_ESCAPE: b = BTN_CIRCLE; break;
            case SDLK_s: b = BTN_SQUARE; break;
            case SDLK_t: b = BTN_TRIANGLE; break;
            case SDLK_q: b = BTN_L1; break;
            case SDLK_e: b = BTN_R1; break;
            case SDLK_F1: b = BTN_OPTIONS; break;
            case SDLK_UP: b = BTN_UP; break;
            case SDLK_DOWN: b = BTN_DOWN; break;
            case SDLK_LEFT: b = BTN_LEFT; break;
            case SDLK_RIGHT: b = BTN_RIGHT; break;
            }
            mask |= b;
            break;
        }
        case SDL_MOUSEMOTION:
            /* host mouse drives the pointer (development convenience; on
             * PS5 only the DualSense touchpad / left stick are present) */
            g_in.mx = ev.motion.x; g_in.my = ev.motion.y;
            break;
        case SDL_MOUSEBUTTONDOWN:
            if (ev.button.button == SDL_BUTTON_LEFT) S_mouse_down = 1;
            break;
        case SDL_MOUSEBUTTONUP:
            if (ev.button.button == SDL_BUTTON_LEFT) S_mouse_down = 0;
            break;
        case SDL_CONTROLLERTOUCHPADDOWN:
        case SDL_CONTROLLERTOUCHPADMOTION:
            /* DualSense finger position drives the pointer: 0..1 -> canvas.
             * A tap then lands as BTN_TOUCHPAD, which routes through the
             * desktop coordinate click handler (desktop_handle_click). */
            {
                int tx = (int)(ev.ctouchpad.x * PSA_W), ty = (int)(ev.ctouchpad.y * PSA_H);
                if (tx < 0) tx = 0;
                if (tx >= PSA_W) tx = PSA_W - 1;
                if (ty < 0) ty = 0;
                if (ty >= PSA_H) ty = PSA_H - 1;
                g_in.mx = tx; g_in.my = ty;
            }
            break;
        default: break;
        }
    }
    poll_pad();
    if (S_mouse_down) mask |= BTN_TOUCHPAD;   /* host mouse = touchpad click */
    mask |= g_in.buttons;

    g_in.prev = prev;
    g_in.buttons = mask;
    g_in.clicked = mask & ~prev;
    g_in.released = prev & ~mask;

    /* ~60 fps cap */
    if (now - last < 15) SDL_Delay(15 - (now - last));
    last = now;
}

void video_present(void)
{
    if (!S_win) return;
    SDL_Surface *surface = SDL_GetWindowSurface(S_win);
    if (!surface) {
        report_sdl("SDL_GetWindowSurface (present)", -1);
        S_should_close = 1;
        return;
    }
    const int scaled = surface->w != PSA_W || surface->h != PSA_H;
    int result = scaled ? SDL_BlitScaled(S_canvas, NULL, surface, NULL)
                        : SDL_BlitSurface(S_canvas, NULL, surface, NULL);
    if (result < 0) {
        report_sdl(scaled ? "SDL_BlitScaled" : "SDL_BlitSurface", result);
        S_should_close = 1;
        return;
    }
    if (!S_presented) {
        FILE *out = S_boot_log ? S_boot_log : stderr;
        fputs("Calling first SDL_UpdateWindowSurface\n", out);
        fflush(out);
    }
    result = SDL_UpdateWindowSurface(S_win);
    if (!S_presented || result < 0) report_sdl("SDL_UpdateWindowSurface", result);
    if (result < 0) S_should_close = 1;
    else S_presented = 1;
}

int video_should_close(void) { return S_should_close || g_quit_request; }

void video_shutdown(void)
{
    /* orderly teardown: pad -> framebuffer -> window -> subsystem */
    if (S_pad) { SDL_GameControllerClose(S_pad); S_pad = NULL; }
    if (S_canvas) { SDL_FreeSurface(S_canvas); S_canvas = NULL; }
    if (S_win) { SDL_DestroyWindow(S_win); S_win = NULL; }
    SDL_Quit();
    if (S_boot_log) { fclose(S_boot_log); S_boot_log = NULL; }
}

/* ---- greapple-v2 Patch 3 (SM-05 "Boot Camp Volume Row") ----
 * Two runtime contexts, decided at runtime - no build-time fork:
 *   1. under the ps5-linux-loader guest (or any desktop Linux) a shell
 *      exists: the shared lsblk walker returns the real block devices;
 *   2. bare FW userland has no shell: lsblk yields nothing, so fall back
 *      to stat-probing the visible roots (/mnt/usb0, /mnt/usb1, /data)
 *      and flag each row LIMITED - "no block info in FW userland".
 * Internal NVMe is never probed here: upstream blocks it on purpose. */
static void fw_root_row(const char *alias, const char *path,
                        bootcamp_volume_cb cb, void *user)
{
    VolumeInfo v;
    memset(&v, 0, sizeof(v));
    psa_strcpy(v.name, sizeof(v.name), alias);
    psa_strcpy(v.mountpoint, sizeof(v.mountpoint), path);
    psa_strcpy(v.size, sizeof(v.size), "?");
    v.limited = 1;
    v.mounted = file_exists(path);
    if (v.mounted && cb) cb(&v, user);
}

int backend_list_volumes(bootcamp_volume_cb cb, void *user)
{
    int n = nexus_lsblk_walk(cb, user);       /* context 1: a shell exists */
    if (n > 0) return n;
    fw_root_row("usb0", "/mnt/usb0", cb, user);   /* context 2: bare FW */
    fw_root_row("usb1", "/mnt/usb1", cb, user);
    fw_root_row("data", "/data",     cb, user);
    return file_exists("/mnt/usb0") + file_exists("/mnt/usb1") + file_exists("/data");
}
