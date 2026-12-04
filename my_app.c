/* My App - Made in shadebox.net */
#include <furi.h>
#include <furi_hal.h>
#include <gui/gui.h>
#include <input/input.h>
#include <notification/notification_messages.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>

#define FZ_FN __attribute__((unused))
#define NITEMS 2
#define APPID "my_app"

static const uint8_t img_0[] = {
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00
};

static FuriMutex* g_mutex;
static FuriMessageQueue* g_queue;
static ViewPort* g_vp;
static NotificationApp* g_notif;
static volatile bool g_running = true;
static int g_screen = 0;
static int g_focus = 0;
static int g_depth = 0;
static uint32_t g_t0;
static FZ_FN uint32_t g_sw;
static FZ_FN bool g_down[6];
static FZ_FN int g_lastkey = 0;
static FZ_FN float g_master = 1.0f;
static int fz_dummy FZ_FN;
static void fz_reset_vars(void) {
}
static int ix[NITEMS], iy[NITEMS];
static bool iv[NITEMS];
static bool itset[NITEMS];
static char itext[NITEMS][48];
static const int16_t init_x[NITEMS] = {40, 34};
static const int16_t init_y[NITEMS] = {8, 32};
static const int16_t iw[NITEMS] = {48, 60};
static const int16_t ih[NITEMS] = {9, 14};
static const bool init_v[NITEMS] = {true, true};

static const char* fz_item_text(int k, char* buf, size_t n) {
    if(itset[k]) return itext[k];
    switch(k) {
    case 0: return "Click Me";
    case 1: return "Button";
    default: return "";
    }
}

static void fz_open(int s);
static void fz_dispatch(InputEvent* e);
static FZ_FN int fz_clamp(int v, int lo, int hi) { return v < lo ? lo : (v > hi ? hi : v); }
static FZ_FN int fz_abs(int v) { return v < 0 ? -v : v; }
static FZ_FN int fz_map(int v, int a, int b, int c, int d) { return (b == a) ? c : c + (int)(((int64_t)(v - a) * (d - c)) / (b - a)); }
static FZ_FN int fz_rand(int lo, int hi) {
    if(hi < lo) { int t = lo; lo = hi; hi = t; }
    return lo + (int)(furi_hal_random_get() % (uint32_t)(hi - lo + 1));
}
static FZ_FN bool fz_hit(int a, int b) {
    return ix[a] < ix[b] + iw[b] && ix[b] < ix[a] + iw[a] && iy[a] < iy[b] + ih[b] && iy[b] < iy[a] + ih[a];
}

static void fz_wait(int ms) {
    uint32_t end = furi_get_tick() + (uint32_t)(ms > 0 ? ms : 0);
    view_port_update(g_vp);
    furi_mutex_release(g_mutex);
    do {
        InputEvent ev;
        if(furi_message_queue_get(g_queue, &ev, 5) == FuriStatusOk) {
            furi_mutex_acquire(g_mutex, FuriWaitForever);
            if(g_depth < 3) {
                g_depth++;
                fz_dispatch(&ev);
                g_depth--;
            }
            furi_mutex_release(g_mutex);
        }
    } while(g_running && furi_get_tick() < end);
    furi_mutex_acquire(g_mutex, FuriWaitForever);
}
static FZ_FN void fz_pump(void) { fz_wait(15); }

static FZ_FN void fz_tone(int hz, int vol, int ms) {
    if(hz < 20 || vol <= 0) { fz_wait(ms); return; }
    if(furi_hal_speaker_acquire(500)) {
        furi_hal_speaker_start((float)hz, (float)fz_clamp(vol, 0, 100) / 100.0f * g_master);
        fz_wait(ms);
        furi_hal_speaker_stop();
        furi_hal_speaker_release();
    } else {
        fz_wait(ms);
    }
}
static FZ_FN int fz_note(int note, int oct) { return (int)(440.0f * powf(2.0f, ((float)(12 * (oct + 1) + note) - 69.0f) / 12.0f)); }
static FZ_FN void fz_sweep(int f1, int f2, int vol, int ms) {
    for(int i = 0; i < 16; i++) fz_tone(f1 + (f2 - f1) * i / 15, vol, ms / 16);
}
static FZ_FN void fz_melody(const char* s, int ms, int vol) {
    while(*s && g_running) {
        int n = -1;
        while(*s == ' ') s++;
        if(!*s) break;
        switch(*s) {
        case 'C': n = 0; break;
        case 'D': n = 2; break;
        case 'E': n = 4; break;
        case 'F': n = 5; break;
        case 'G': n = 7; break;
        case 'A': n = 9; break;
        case 'B': n = 11; break;
        case 'R': n = -2; break;
        default: break;
        }
        s++;
        if(n >= 0) {
            int oct = 4;
            if(*s == '#') { n++; s++; }
            if(*s >= '0' && *s <= '9') { oct = *s - '0'; s++; }
            fz_tone(fz_note(n, oct), vol, ms);
        } else {
            while(*s && *s != ' ') s++;
            fz_wait(ms);
        }
    }
}
static FZ_FN void fz_led(int r, int g, int b) {
    notification_message(g_notif, &sequence_reset_rgb);
    if(r) notification_message(g_notif, &sequence_set_red_255);
    if(g) notification_message(g_notif, &sequence_set_green_255);
    if(b) notification_message(g_notif, &sequence_set_blue_255);
}

static void sc_0(void) {
    for(int b1 = 0; b1 < (1); b1++) {
        fz_led(0, 0, 1);
        fz_wait((150));
        fz_led(0, 0, 0);
        fz_wait((150));
    }
    notification_message(g_notif, &sequence_single_vibro);
    fz_open(1);
}

static const int btns_0[] = {1};

static void fz_fix_focus(const int* b, int n) {
    if(n <= 0) { g_focus = -1; return; }
    for(int i = 0; i < n; i++) {
        int k = (g_focus + i + n) % n;
        if(iv[b[k]]) { g_focus = k; return; }
    }
    g_focus = -1;
}
static void fz_nav(const int* b, int n, int dir) {
    if(n <= 0 || g_focus < 0) return;
    for(int i = 1; i <= n; i++) {
        int k = (g_focus + dir * i + n * 2) % n;
        if(iv[b[k]]) { g_focus = k; return; }
    }
}

static uint32_t g_tick_t = 0;
static void fz_open(int s) {
    g_screen = s;
    g_focus = 0;
    g_tick_t = furi_get_tick();
    switch(s) {
    case 0:
        fz_fix_focus(btns_0, 1);
        break;
    case 1:
        break;
    default:
        break;
    }
}

static void fz_ticks(void) {
    uint32_t now = furi_get_tick();
    switch(g_screen) {
    default:
        break;
    }
    UNUSED(now);
}

static void fz_key(int k, int kind) {
    switch(g_screen) {
    case 0:
        if(kind == 0 && k == 0) fz_nav(btns_0, 1, -1);
        if(kind == 0 && k == 1) fz_nav(btns_0, 1, 1);
        if(kind == 0 && k == 4 && g_focus >= 0) {
            switch(btns_0[g_focus]) {
            case 1: sc_0(); break;
            default: break;
            }
        }
        if(k == 5 && kind == 0) g_running = false;
        fz_fix_focus(btns_0, 1);
        break;
    case 1:
        if(k == 5 && kind == 0) fz_open(0);
        break;
    default:
        break;
    }
}

static void fz_dispatch(InputEvent* e) {
    int k = -1;
    if(e->key == InputKeyUp) k = 0;
    else if(e->key == InputKeyDown) k = 1;
    else if(e->key == InputKeyLeft) k = 2;
    else if(e->key == InputKeyRight) k = 3;
    else if(e->key == InputKeyOk) k = 4;
    else if(e->key == InputKeyBack) k = 5;
    if(k < 0) return;
    if(e->type == InputTypePress) { g_down[k] = true; g_lastkey = k; fz_key(k, 0); }
    else if(e->type == InputTypeRepeat && k != 5) fz_key(k, 0);
    else if(e->type == InputTypeLong) fz_key(k, 1);
    else if(e->type == InputTypeRelease) { g_down[k] = false; fz_key(k, 2); }
}

static void app_draw(Canvas* canvas, void* ctx) {
    UNUSED(ctx);
    char buf[48];
    furi_mutex_acquire(g_mutex, FuriWaitForever);
    canvas_clear(canvas);
    canvas_set_color(canvas, ColorBlack);
    canvas_set_font(canvas, FontSecondary);
    switch(g_screen) {
    case 0:
        if(iv[0]) {
            canvas_set_font(canvas, FontSecondary);
            canvas_draw_str(canvas, ix[0], iy[0] + 8, fz_item_text(0, buf, sizeof(buf)));
            canvas_set_font(canvas, FontSecondary);
        }
        if(iv[1]) {
            if(g_focus == 0) {
                canvas_draw_rbox(canvas, ix[1], iy[1], 60, 14, 3);
                canvas_set_color(canvas, ColorWhite);
                canvas_draw_str_aligned(canvas, ix[1] + 30, iy[1] + 8, AlignCenter, AlignCenter, fz_item_text(1, buf, sizeof(buf)));
                canvas_set_color(canvas, ColorBlack);
            } else {
                canvas_draw_rframe(canvas, ix[1], iy[1], 60, 14, 3);
                canvas_draw_str_aligned(canvas, ix[1] + 30, iy[1] + 8, AlignCenter, AlignCenter, fz_item_text(1, buf, sizeof(buf)));
            }
        }
        break;
    case 1:
        break;
    default:
        break;
    }
    furi_mutex_release(g_mutex);
}

static void app_input(InputEvent* event, void* ctx) {
    FuriMessageQueue* queue = ctx;
    furi_message_queue_put(queue, event, FuriWaitForever);
}

int32_t my_app_main(void* p) {
    UNUSED(p);
    g_mutex = furi_mutex_alloc(FuriMutexTypeNormal);
    g_queue = furi_message_queue_alloc(16, sizeof(InputEvent));
    g_notif = furi_record_open(RECORD_NOTIFICATION);
    g_t0 = furi_get_tick();
    g_sw = g_t0;
    for(int i = 0; i < NITEMS; i++) { ix[i] = init_x[i]; iy[i] = init_y[i]; iv[i] = init_v[i]; }

    g_vp = view_port_alloc();
    view_port_draw_callback_set(g_vp, app_draw, NULL);
    view_port_input_callback_set(g_vp, app_input, g_queue);
    Gui* gui = furi_record_open(RECORD_GUI);
    gui_add_view_port(gui, g_vp, GuiLayerFullscreen);

    furi_mutex_acquire(g_mutex, FuriWaitForever);
    fz_open(0);
    furi_mutex_release(g_mutex);

    InputEvent event;
    while(g_running) {
        if(furi_message_queue_get(g_queue, &event, 10) == FuriStatusOk) {
            furi_mutex_acquire(g_mutex, FuriWaitForever);
            fz_dispatch(&event);
            furi_mutex_release(g_mutex);
        }
        furi_mutex_acquire(g_mutex, FuriWaitForever);
        fz_ticks();
        furi_mutex_release(g_mutex);
        view_port_update(g_vp);
    }

    notification_message(g_notif, &sequence_reset_rgb);
    gui_remove_view_port(gui, g_vp);
    view_port_free(g_vp);
    furi_record_close(RECORD_GUI);
    furi_record_close(RECORD_NOTIFICATION);
    furi_message_queue_free(g_queue);
    furi_mutex_free(g_mutex);
    return 0;
}
