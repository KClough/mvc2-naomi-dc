/*
 * movelist.c  The RG DS Plus's lower screen: the command list of the fighter on point, with both partners beside it.
 *
 * The game's thread only copies a few numbers after each frame (movelist_frame). A thread of its own, at a low priority,
 * draws a page when those change or the screen is touched, and shows it with one page flip; between changes it sleeps.
 * The moves are the game's own command tables (movelist_data.inc), the pictures made at the start (movelist_art.inc).
 */
#if defined(PORT_RGDS) || defined(MOVELIST_TEST)
#ifndef _GNU_SOURCE
#define _GNU_SOURCE     /* pipe2 */
#endif

#include <errno.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

typedef struct { const char *name, *cmd, *note; unsigned char level, air, form; } ML_MOVE;
typedef struct { int id; const char* name; const ML_MOVE* moves; int n; const char *type[3], *assist[3], *team[3]; } ML_CHAR;
#include "movelist_data.inc"

enum { W = 1024, H = 768, CHARS = sizeof ml_chars / sizeof ml_chars[0] };
enum { M_LP, M_HP, M_A1, M_LK, M_HK, M_A2, M_START, MAPS };

/* what the page is made from */
typedef struct {
    signed char who[3], assist[3], out[3], form[3];     /* by place in the team: 0 on point; who -1: no fight */
    unsigned char map[MAPS];                            /* each action's button: 0 Y, 1 X, 2 B, 3 A, 4 L1 ... */
} ML_STATE;

static uint32_t page_px[W * H];
static const uint32_t* g_frame;
static const uint8_t *g_sprites, *g_fonts, *g_big, *g_small;      /* no portraits found: the last two NULL */
static ML_STATE st;
static int view, page, pages = 1;

#include "movelist_art.inc"

/* ---- drawing ---- */

static void blend(const uint8_t* src, int src_w, int sx, int sy, int w, int h, int x, int y) {
    int i, j;
    if (x < 0) { sx -= x, w += x, x = 0; }
    if (x + w > W) w = W - x;
    if (y < 0 || y + h > H) return;
    for (j = 0; j < h; j++) {
        const uint8_t* s = src + ((sy + j) * src_w + sx) * 4;
        uint32_t* d = page_px + (y + j) * W + x;
        for (i = 0; i < w; i++, s += 4, d++) {
            uint32_t a = s[3];
            if (a == 255) {
                *d = (uint32_t)s[0] << 16 | s[1] << 8 | s[2];
            } else if (a != 0) {
                uint32_t rb = *d & 0xFF00FF, g = *d & 0xFF00, k = 256 - a - (a >> 7);
                uint32_t srb = (uint32_t)s[0] << 16 | s[2], sg = (uint32_t)s[1] << 8;
                a = 256 - k;
                *d = ((srb * a + rb * k) >> 8 & 0xFF00FF) | ((sg * a + g * k) >> 8 & 0xFF00);
            }
        }
    }
}

static int sprite(int n, int x, int y) {
    const short* s = ml_sprite[n];
    blend(g_sprites, W, s[0], s[1], s[2], s[3], x, y);
    return s[2];
}

static void photo(const uint8_t* src, int w, int h, int x, int y, int dim) {
    int i, j;
    for (j = 0; src && j < h; j++) {
        uint32_t* d = page_px + (y + j) * W + x;
        for (i = 0; i < w; i++, src += 3) {
            d[i] = dim ? (uint32_t)(src[0] / 3) << 16 | (src[1] / 3) << 8 | src[2] / 3 : (uint32_t)src[0] << 16 | src[1] << 8 | src[2];
        }
    }
}

/* a letter's place in the sheets: ASCII, then alpha, beta and gamma as \1 \2 \3 */
static int letter(char c) { return c >= 32 && c < 127 ? c - 32 : c >= 1 && c <= 3 ? 94 + c : 0; }

static int text_w(int f, const char* s) {
    int w = 0;
    for (; *s; s++) w += ml_font[f].w[letter(*s)];
    return w;
}

/* y is the middle of the line */
static int text(int f, int x, int y, const char* s) {
    for (; *s; s++) {
        int c = letter(*s);
        blend(g_fonts, W, c % ml_font[f].per * ml_font[f].cw, ml_font[f].y + c / ml_font[f].per * ml_font[f].ch,
              ml_font[f].cw, ml_font[f].ch, x - ml_font[f].pad, y - ml_font[f].ch / 2);
        x += ml_font[f].w[c];
    }
    return x;
}

static const char* upper(const char* s) {
    static char b[64];
    int i;
    for (i = 0; s[i] && i < 63; i++) b[i] = s[i] >= 'a' && s[i] <= 'z' ? s[i] - 32 : s[i];
    b[i] = 0;
    return b;
}

/* ---- a command: digits the stick's ways (as on a number pad), L H l h the punches and kicks, a b the assists, S start,
   @ a full turn, * any way, / either, + together, | or, "words", a space a gap ---- */

static int command(const char* s, int x, int mid, int draw, int gap) {
    int last = 0, held = 0;
    for (; *s; s++) {
        int c = *s, n = -1;
        if (c == '"') {
            char one[40];
            int i = 0;
            for (s++; *s && *s != '"'; s++) one[i++] = *s;
            one[i] = 0;
            held = !strncmp(one, "hold ", 5) && s[1] >= '1' && s[1] <= '9';
            x = draw ? text(FT_WORD, x, mid, one) : x + text_w(FT_WORD, one);
            continue;
        }
        if (c == ' ') { x += gap; last = 0; continue; }
        if (c == '/' || c == '+' || c == '|') {
            const char* t = c == '|' ? " or " : c == '/' ? "/" : "+";
            x += gap / 3;
            x = (draw ? text(FT_WORD, x, mid, t) : x + text_w(FT_WORD, t)) + gap / 3;
            continue;
        }
        if (c >= '1' && c <= '9') {
            n = (held || c == last ? SP_O1 : SP_W1) + c - '1';
            held = 0, last = c;
            if (draw) sprite(n, x, mid - 17);
            x += 35 + gap / 2;
            continue;
        }
        n = c == 'L' ? M_LP : c == 'H' ? M_HP : c == 'l' ? M_LK : c == 'h' ? M_HK : c == 'a' ? M_A1 : c == 'b' ? M_A2 : c == 'S' ? M_START : -1;
        n = c == '@' ? SP_TURN : c == '*' ? SP_ANY : n < 0 ? SP_B_NO : SP_B_Y + st.map[n];
        if (draw) sprite(n, x, mid - 21);
        x += ml_sprite[n][2];
    }
    return x;
}

/* the i-th place of a page: two across, four down */
static void card_at(int i, int* x, int* y) { *x = i & 1 ? 519 : 20, *y = 176 + (i >> 1) * 130; }

static void card(int i, int hyper, const char* title, const char* tag, const char* cmd, const char* note) {
    int x, y, gap = 12, end;
    card_at(i, &x, &y);
    sprite(hyper ? SP_CARD_H : SP_CARD, x, y);
    text(FT_TITLE, x + 17, y + 23, title);
    if (tag[0]) text(FT_TAG, x + 472 - text_w(FT_TAG, tag), y + 23, tag);
    if (!cmd) {
        text(FT_WORD, x + 17, y + 76, note);
        return;
    }
    while ((end = command(cmd, x + 17, y + 76, 0, gap)) > x + 472 && gap > 3) gap -= 3;
    command(cmd, x + 17, y + 76, 1, gap);
    if (note[0]) text(FT_HINT, x + 470 - text_w(FT_HINT, note), y + 92, note);
}

static const ML_CHAR* find(int id) {
    int i;
    for (i = 0; i < CHARS; i++) if (ml_chars[i].id == id) return &ml_chars[i];
    return NULL;
}

/* the portraits follow the ROM's own order: three numbers share one face */
static int face(int id) { return id < 0x19 ? id : id < 0x1b ? 0x18 : id - 2; }

static const char greek[3][4] = { "\1 ", "\2 ", "\3 " };

static int moves_of(const ML_CHAR* c, int form, const ML_MOVE** list) {
    int i, n = 0;
    for (i = 0; i < c->n; i++) if (!c->moves[i].form || c->moves[i].form == (form ? 2 : 1)) list[n++] = &c->moves[i];
    return n;
}

static void page_team(void) {
    card(0, 0, "Change to partner 1", "", "L+l", "");
    card(1, 0, "Change to partner 2", "", "H+h", "");
    card(2, 0, "Call partner 1", "", "\"tap \"a", "");
    card(3, 0, "Call partner 2", "", "\"tap \"b", "");
    card(4, 1, "Snapback", "LEVEL 1", "236 a/b", "forces a change");
    card(5, 1, "Variable Counter", "LEVEL 1", "412 a/b", "while guarding");
    card(6, 1, "Team Hyper Combo", "LEVEL 1-3", "a+b", "");
    card(7, 0, "Super Jump", "", "28", "");
}

static void page_assist(const ML_CHAR* c, int chosen) {
    int i, x, y;
    char t[64];
    for (i = 0; i < 3; i++) {
        snprintf(t, sizeof t, "%s%s", greek[i], c->type[i]);
        card(i * 2, 0, t, i == chosen ? "YOUR PICK" : "", NULL, c->assist[i]);
        card(i * 2 + 1, 1, "Team hyper", i == chosen ? "YOUR PICK" : "", NULL, c->team[i]);
        if (i == chosen) {
            card_at(i * 2, &x, &y), sprite(SP_CARD_ON, x, y);
            card_at(i * 2 + 1, &x, &y), sprite(SP_CARD_ON, x, y);
        }
    }
    card(6, 1, "Delayed Hyper Combo", "LEVEL 1", NULL, "A partner's hyper during yours");
    card(7, 0, "Dash", "", "66 \" or \"L+H", "");
}

/* one of the two others: who he is, his assist and its button */
static void row(int no, int k) {
    const ML_CHAR* c = find(st.who[k]);
    int x = 632, y = 8 + no * 74, a = st.assist[k];
    char t[48];
    if (!c) return;
    sprite(SP_ROW, x, y);
    photo(g_small ? g_small + face(c->id) * 60 * 60 * 3 : NULL, 60, 60, x + 313, y + 3, st.out[k]);
    text(FT_NAME3, x + 26, y + 16, upper(c->name));
    if (st.out[k]) { text(FT_TAG, x + 30, y + 53, "K.O."); return; }
    if (k == 0) { text(FT_TAG, x + 30, y + 53, "ON POINT"); return; }
    sprite(SP_S_Y + st.map[k == 1 ? M_A1 : M_A2], x + 20, y + 38);
    snprintf(t, sizeof t, "%s%s", greek[a], upper(c->type[a]));
    text(FT_TAG, x + 66, y + 53, t);
}

static void draw(void) {
    const ML_MOVE* list[40];
    const ML_CHAR* c = st.who[0] >= 0 ? find(st.who[view]) : NULL;
    const char* label = "TEAM CONTROLS";
    int i, n = 0, mp = 0, f;
    char t[24];
    if (!c) {       /* no match: black */
        memset(page_px, 0, sizeof page_px);
        page = 0, pages = 1;
        return;
    }
    memcpy(page_px, g_frame, sizeof page_px);
    if (c) {
        n = moves_of(c, st.form[view], list);
        mp = (n + 7) / 8;
    }
    pages = c ? mp + 2 : 1;
    page = page < 0 ? pages - 1 : page >= pages ? 0 : page;
    if (c) {
        const char* name = upper(c->name);
        photo(g_big ? g_big + face(c->id) * 108 * 136 * 3 : NULL, 108, 136, 25, 11, st.out[view]);
        sprite(view == 0 ? SP_FRAME : SP_FRAME_P, 20, 6);
        f = text_w(FT_NAME, name) <= 318 ? FT_NAME : text_w(FT_NAME2, name) <= 322 ? FT_NAME2 : FT_NAME3;
        text(f, 152, 64, name);
        label = page < mp ? "COMMAND LIST" : page == mp ? "ASSISTS" : label;
        text(FT_LABEL, 154, 133, label);
        if (view) text(FT_LABEL, 154 + text_w(FT_LABEL, label) + 20, 133, "- PARTNER");
        for (i = 0, n = 0; i < 3; i++) if (i != view) row(n++, i);
        n = moves_of(c, st.form[view], list);
    }
    if (page < mp) {
        for (i = 0; i < 8 && page * 8 + i < n; i++) {
            const ML_MOVE* m = list[page * 8 + i];
            static const char* const airs[3] = { "", "AIR OK", "AIR ONLY" };
            snprintf(t, sizeof t, "%s%s%s", airs[m->air], m->level > 1 && m->air ? "  " : "", m->level > 1 ? "LEVEL 3" : "");
            card(i, m->level, m->name, t, m->cmd, m->note);
        }
    } else if (page == mp && c) {
        page_assist(c, st.assist[view]);
    } else {
        page_team();
    }
    snprintf(t, sizeof t, "%d / %d", page + 1, pages);
    text(FT_PAGE, (W - text_w(FT_PAGE, t)) / 2, 736, t);
}

/* a finger came down: 1 when the page changes */
static int touched(int x, int y) {
    int i, n;
    if (y >= 690) {
        if (pages < 2 || (x > 400 && x < 624)) return 0;
        page += x < W / 2 ? -1 : 1;
        return 1;
    }
    if (y < 158 && st.who[0] >= 0) {
        if (x < 620) {
            if (!view) return 0;
            view = 0, page = 0;
            return 1;
        }
        for (i = 0, n = 0; i < 3; i++) {
            if (i != view && (y >= 79) == n++) {
                view = i, page = 0;
                return 1;
            }
        }
    }
    return 0;
}

#ifdef MOVELIST_TEST
/* movelist_test SELTEX-or-"-" OUT: every page's width checked, a few pages written as PPM */
static void put(const char* dir, const char* n) {
    char p[300];
    FILE* f;
    int i;
    draw();
    snprintf(p, sizeof p, "%s/%s.ppm", dir, n);
    f = fopen(p, "wb");
    fprintf(f, "P6 %d %d 255\n", W, H);
    for (i = 0; i < W * H; i++) { uint8_t c[3] = { page_px[i] >> 16, page_px[i] >> 8, page_px[i] }; fwrite(c, 1, 3, f); }
    fclose(f);
}
int main(int c, char** v) {
    static const ML_STATE a = { { 0x2c, 0x2a, 0x34 }, { 1, 0, 0 }, { 0 }, { 0 }, { 1, 0, 5, 3, 2, 7, 8 } };
    int i, j, k;
    static uint8_t pack[1700000];
    FILE* f = c > 2 ? fopen(v[1], "rb") : NULL;
    size_t size = f ? fread(pack, 1, sizeof pack, f) : 0;
    clock_t t = clock();
    if (c < 3 || !art_make(size ? pack : NULL, size)) return 1;
    printf("made in %.0f ms, portraits %s\n", (clock() - t) * 1000.0 / CLOCKS_PER_SEC, g_big ? "yes" : "no");
    if (c > 3) { f = fopen(v[3], "wb"); fwrite(g_sprites, W * 4, 452, f); fwrite(g_fonts, W * 4, 2254, f); fclose(f); }
    st = a;
    for (i = 0; i < CHARS; i++) {
        const ML_CHAR* m = &ml_chars[i];
        for (j = 0; j < m->n; j++) {
            static const char* const airs[3] = { "", "AIR OK", "AIR ONLY" };
            const ML_MOVE* o = &m->moves[j];
            int w = command(o->cmd, 17, 0, 0, 3), r = text_w(FT_TITLE, o->name) + (o->air ? text_w(FT_TAG, airs[o->air]) + 20 : 0) + (o->level > 1 ? text_w(FT_TAG, "LEVEL 3  ") + 10 : 0);
            if (w > 472 || r > 455) printf("too wide: %s %s: %d %d\n", m->name, o->name, w, r);
            if (o->note[0] && w + text_w(FT_HINT, o->note) > 465) printf("note: %s %s\n", m->name, o->name);
        }
        for (k = 0; k < 3; k++) {
            if (text_w(FT_WORD, m->assist[k]) > 450 || text_w(FT_WORD, m->team[k]) > 450) printf("assist text: %s\n", m->name);
            if (text_w(FT_TAG, m->type[k]) > 200) printf("type: %s %d\n", m->name, text_w(FT_TAG, m->type[k]));
        }
        if (text_w(FT_NAME2, upper(m->name)) > 322) printf("name 3: %s\n", m->name);
        if (text_w(FT_NAME3, upper(m->name)) > 270) printf("row name: %s %d\n", m->name, text_w(FT_NAME3, upper(m->name)));
    }
    put(v[2], "1"); page = 1; put(v[2], "2"); page = 2; put(v[2], "3");
    touched(900, 120); st.out[1] = 1; put(v[2], "4");
    view = page = 0; st.out[1] = 0; st.who[0] = 0x1e; st.who[1] = 0x38; st.who[2] = 0x25; put(v[2], "5");
    st.who[0] = 0x04; st.who[1] = 0x2f; st.who[2] = 0x39; put(v[2], "6");
    view = 1; put(v[2], "7"); view = 0; st.who[0] = -1; put(v[2], "8");
    return 0;
}
#else

#include <fcntl.h>
#include <poll.h>
#include <pthread.h>
#include <sys/ioctl.h>
#include <sys/mman.h>
#include <sys/resource.h>
#include <sys/syscall.h>
#include <unistd.h>
#include <drm/drm.h>
#include <drm/drm_mode.h>
#include <linux/input.h>

#include "sdl_front.h"
#include "naomi_host.h"
#include "naomi_state.h"
#include "input_sdl.h"
#include "movelist.h"

static int drm = -1, wake[2] = { -1, -1 }, touch = -1, running, shown_on = -1;
static uint32_t crtc, con;
static struct drm_mode_modeinfo mode;
static struct drm_mode_crtc before;
static struct { uint32_t handle, pitch, fb; size_t size; uint8_t* map; } buf[2];
static int back, set;
static char light[200];
static char light_was[16];
static pthread_t thread;
static pthread_mutex_t lock = PTHREAD_MUTEX_INITIALIZER;
static ML_STATE next_st;                /* under lock */
static volatile int on = 1, leave, game_up;
static uint8_t* pack;                   /* for the portraits; the list's thread frees it */
static size_t pack_size;

static int io(unsigned long req, void* arg) {
    int r;
    do r = ioctl(drm, req, arg); while (r < 0 && (errno == EINTR || errno == EAGAIN));
    return r;
}

/* the lower panel: BANANA_BOTTOM's connector, or DSI-1, with the display controller the kernel gives it */
static int find_panel(void) {
    uint32_t ids[16], crtcs[8], encs[8];
    struct drm_mode_card_res r;
    const char* name = getenv("BANANA_BOTTOM") ? getenv("BANANA_BOTTOM") : "DSI-1";
    uint32_t want = strncmp(name, "DSI-", 4) == 0 ? (uint32_t)atoi(name + 4) : 1;
    unsigned i, j;
    memset(&r, 0, sizeof r);
    r.connector_id_ptr = (uintptr_t)ids, r.count_connectors = 16;
    r.crtc_id_ptr = (uintptr_t)crtcs, r.count_crtcs = 8;
    if (io(DRM_IOCTL_MODE_GETRESOURCES, &r) < 0) return 0;
    for (i = 0; i < r.count_connectors && i < 16; i++) {
        struct drm_mode_modeinfo modes[32];
        struct drm_mode_get_connector c;
        struct drm_mode_get_encoder e;
        memset(&c, 0, sizeof c);
        c.connector_id = ids[i];
        c.modes_ptr = (uintptr_t)modes, c.count_modes = 32;
        c.encoders_ptr = (uintptr_t)encs, c.count_encoders = 8;
        if (io(DRM_IOCTL_MODE_GETCONNECTOR, &c) < 0 || c.connector_type != DRM_MODE_CONNECTOR_DSI ||
            c.connector_type_id != want || !c.count_modes || modes[0].hdisplay != W || modes[0].vdisplay != H) {
            continue;
        }
        con = c.connector_id, mode = modes[0];
        memset(&e, 0, sizeof e);
        e.encoder_id = c.encoder_id;
        if (c.encoder_id && io(DRM_IOCTL_MODE_GETENCODER, &e) == 0) crtc = e.crtc_id;
        /* none yet: one its encoder can use that shows nothing now (the game's own is showing) */
        for (j = 0; !crtc && c.count_encoders && j < r.count_crtcs && j < 8; j++) {
            struct drm_mode_crtc k;
            memset(&e, 0, sizeof e);
            e.encoder_id = encs[0];
            memset(&k, 0, sizeof k);
            k.crtc_id = crtcs[j];
            if (io(DRM_IOCTL_MODE_GETENCODER, &e) == 0 && (e.possible_crtcs >> j & 1) &&
                io(DRM_IOCTL_MODE_GETCRTC, &k) == 0 && !k.mode_valid) {
                crtc = crtcs[j];
            }
        }
        return crtc != 0;
    }
    return 0;
}

static int make_buffers(void) {
    int i;
    for (i = 0; i < 2; i++) {
        struct drm_mode_create_dumb d;
        struct drm_mode_map_dumb m;
        struct drm_mode_fb_cmd f;
        memset(&d, 0, sizeof d);
        d.width = W, d.height = H, d.bpp = 32;
        if (io(DRM_IOCTL_MODE_CREATE_DUMB, &d) < 0) return 0;
        buf[i].handle = d.handle, buf[i].pitch = d.pitch, buf[i].size = d.size;
        memset(&m, 0, sizeof m);
        m.handle = d.handle;
        if (io(DRM_IOCTL_MODE_MAP_DUMB, &m) < 0) return 0;
        buf[i].map = mmap(NULL, d.size, PROT_READ | PROT_WRITE, MAP_SHARED, drm, (off_t)m.offset);
        if (buf[i].map == MAP_FAILED) { buf[i].map = NULL; return 0; }
        memset(&f, 0, sizeof f);
        f.width = W, f.height = H, f.pitch = d.pitch, f.bpp = 32, f.depth = 24, f.handle = d.handle;
        if (io(DRM_IOCTL_MODE_ADDFB, &f) < 0) return 0;
        buf[i].fb = f.fb_id;
    }
    return 1;
}

static int set_crtc(uint32_t fb, const struct drm_mode_modeinfo* m, uint32_t x, uint32_t y) {
    struct drm_mode_crtc c;
    memset(&c, 0, sizeof c);
    c.crtc_id = crtc, c.fb_id = fb, c.x = x, c.y = y;
    if (fb) c.set_connectors_ptr = (uintptr_t)&con, c.count_connectors = 1, c.mode = *m, c.mode_valid = 1;
    return io(DRM_IOCTL_MODE_SETCRTC, &c);
}

static void show_page(void) {
    int y, i;
    for (y = 0; y < H; y++) memcpy(buf[back].map + y * buf[back].pitch, page_px + y * W, W * 4);
    if (!set) {
        if (set_crtc(buf[back].fb, &mode, 0, 0) < 0) { host_log("move list: the lower screen refused (%s)", strerror(errno)); return; }
        set = 1;
    } else {
        struct drm_mode_crtc_page_flip p;
        memset(&p, 0, sizeof p);
        p.crtc_id = crtc, p.fb_id = buf[back].fb;       /* no event asked for: SDL reads this device's events */
        for (i = 0; io(DRM_IOCTL_MODE_PAGE_FLIP, &p) < 0; i++) {
            if (errno != EBUSY || i == 20) { host_log("move list: a flip refused (%s)", strerror(errno)); return; }
            usleep(5000);
        }
        usleep(17000);      /* the other one is free once this one shows */
    }
    back ^= 1;
}

static void light_set(const char* v) {
    int fd = light[0] ? open(light, O_WRONLY | O_CLOEXEC) : -1;
    if (fd < 0) return;
    if (write(fd, v, strlen(v)) < 0) host_log("move list: backlight (%s)", strerror(errno));
    close(fd);
}

/* the menu puts the lower light out for a program of one screen, and leaves its path */
static void light_find(void) {
    FILE* f = fopen("/run/banana/panel-off", "r");
    char p[160] = "";
    if (!f) f = fopen("/run/banana/backlight-bottom", "r");     /* not put out by the menu: the path is there all the same */
    if (!f) return;
    if (fgets(p, sizeof p, f)) p[strcspn(p, "\n")] = 0;
    fclose(f);
    if (strncmp(p, "/sys/class/backlight/", 21) || strstr(p, "..")) return;
    snprintf(light, sizeof light, "%s/bl_power", p);
    f = fopen(light, "r");
    if (!f || !fgets(light_was, sizeof light_was, f)) light[0] = 0;
    if (f) fclose(f);
}

static float touch_w = W, touch_h = H;
static int finger_x, finger_y;
/* where the first finger was last: a new touch at that very place isn't told again */
static int touch_was(int fd, int code) {
    struct { uint32_t code; int32_t at[1]; } slot = { (uint32_t)code, { 0 } };
    return ioctl(fd, EVIOCGMTSLOTS(sizeof slot), &slot) < 0 ? 0 : slot.at[0];
}
static void touch_open(void) {
    int i;
    for (i = 0; i < 32; i++) {
        char p[32], name[128] = "";
        struct input_absinfo a;
        int fd;
        snprintf(p, sizeof p, "/dev/input/event%d", i);
        fd = open(p, O_RDONLY | O_CLOEXEC | O_NONBLOCK);
        if (fd < 0) continue;
        if (ioctl(fd, EVIOCGNAME(sizeof name), name) >= 0 && strstr(name, "Goodix")) {
            if (ioctl(fd, EVIOCGABS(ABS_MT_POSITION_X), &a) >= 0 && a.maximum > 1) touch_w = (float)((a.maximum + 1) / 2 * 2);
            if (ioctl(fd, EVIOCGABS(ABS_MT_POSITION_Y), &a) >= 0 && a.maximum > 1) touch_h = (float)((a.maximum + 1) / 2 * 2);
            ioctl(fd, EVIOCGRAB, 1);    /* ours alone: no mouse for the game's menu */
            finger_x = touch_was(fd, ABS_MT_POSITION_X), finger_y = touch_was(fd, ABS_MT_POSITION_Y);
            touch = fd;
            return;
        }
        close(fd);
    }
}

/* the touches since the last look: 1 when one of them turns the page */
static int touch_read(void) {
    static int down;
    struct input_event e;
    int r = 0;
    while (read(touch, &e, sizeof e) == (ssize_t)sizeof e) {
        if (e.type == EV_ABS && e.code == ABS_MT_POSITION_X) finger_x = e.value;
        else if (e.type == EV_ABS && e.code == ABS_MT_POSITION_Y) finger_y = e.value;
        else if (e.type == EV_ABS && e.code == ABS_MT_TRACKING_ID && e.value >= 0) down = 1;
        else if (e.type == EV_SYN && e.code == SYN_REPORT && down) {
            down = 0;
            r |= on && touched((int)(finger_x * W / touch_w), (int)(finger_y * H / touch_h));
        }
    }
    return r;
}

static void* run(void* arg) {
    Uint64 t;
    int i;
    (void)arg;
    setpriority(PRIO_PROCESS, (id_t)syscall(SYS_gettid), 15);
    t = SDL_GetPerformanceCounter();
    i = art_make(pack, pack_size);
    free(pack), pack = NULL;
    if (!i) { host_log("move list: no memory"); return NULL; }
    host_log("move list: pictures made in %d ms, %s portraits", (int)((SDL_GetPerformanceCounter() - t) * 1000 / SDL_GetPerformanceFrequency()), g_big ? "with" : "no");
    while (!game_up && !leave) usleep(50000);      /* the game has its own screen and controller first */
    if (leave) return NULL;
    if (!find_panel()) { host_log("move list: no lower screen"); return NULL; }
    before.crtc_id = crtc;
    io(DRM_IOCTL_MODE_GETCRTC, &before);
    if (!make_buffers()) { host_log("move list: no display memory (%s)", strerror(errno)); return NULL; }
    light_find();
    touch_open();
    host_log("move list: on the lower screen%s", touch >= 0 ? ", with touch" : "");
    while (!leave) {
        struct pollfd p[2] = { { wake[0], POLLIN, 0 }, { touch, POLLIN, 0 } };
        ML_STATE now;
        int fresh = 0;
        char c[16];
        pthread_mutex_lock(&lock);
        now = next_st;
        pthread_mutex_unlock(&lock);
        if (memcmp(&now, &st, sizeof st) || shown_on != on) {
            if (now.who[0] != st.who[0]) view = page = 0;       /* another on point: his list, from its start */
            st = now;
            fresh = 1;
        }
        if (touch >= 0) fresh |= touch_read();
        if (fresh) {
            if (on) draw(); else memset(page_px, 0, sizeof page_px);
            show_page();
            if (shown_on != on) light_set(on ? "0" : light_was);
            shown_on = on;
            continue;       /* what changed meanwhile */
        }
        poll(p, touch >= 0 ? 2 : 1, -1);
        if (p[0].revents & POLLIN) while (read(wake[0], c, sizeof c) > 0) { }
    }
    return NULL;
}

static void rouse(void) {
    if (wake[1] >= 0 && write(wake[1], "", 1) < 0) { /* full: it is awake already */ }
}

/* the button the player has for an action, as printed on the handheld */
static int button_of(int pl, int action) {
    int i;
    for (i = 0; i < MAX_BINDINGS && bindings[pl][action][i].type != BIND_NONE; i++) {
        const BINDING* b = &bindings[pl][action][i];
        if (b->type == BIND_BUTTON) {
            switch (b->code) {
            /* its mapping (gamecontrollerdb.txt: a:b1,b:b0,x:b2,y:b3) keeps the printed letters */
            case SDL_GAMEPAD_BUTTON_NORTH: return 0;
            case SDL_GAMEPAD_BUTTON_WEST: return 1;
            case SDL_GAMEPAD_BUTTON_EAST: return 2;
            case SDL_GAMEPAD_BUTTON_SOUTH: return 3;
            case SDL_GAMEPAD_BUTTON_LEFT_SHOULDER: return 4;
            case SDL_GAMEPAD_BUTTON_RIGHT_SHOULDER: return 5;
            case SDL_GAMEPAD_BUTTON_START: return 8;
            case SDL_GAMEPAD_BUTTON_BACK: return 9;
            }
        } else if (b->type == BIND_AXIS) {
            if (b->code == SDL_GAMEPAD_AXIS_LEFT_TRIGGER) return 6;
            if (b->code == SDL_GAMEPAD_AXIS_RIGHT_TRIGGER) return 7;
        }
    }
    return 10;
}

/* after each of the game's frames, on its thread: a copy of a few numbers, and the other thread woken when they changed */
void movelist_frame(void) {
    static ML_STATE last;
    static const int acts[MAPS] = { 4, 5, 6, 7, 8, 9, 10 };     /* input_actions' b1 to b6 and start */
    static int tick;
    const HOST_PROGRAM* p = board_program();
    ML_STATE s;
    HOST_FIGHT f;
    int i, side = 0;
    static int log = -1;
    if (log < 0) log = getenv("MVC2_MOVELOG") != NULL;
    if (!game_up) game_up = tick >= 30;
    if (log && p != NULL && p->fight != NULL) {     /* tests: the moves the one on point starts */
        static int was = 255;
        static unsigned n;
        n++;
        memset(&f, 0, sizeof f);
        p->fight(&f);
        for (i = 0; f.scene == HOST_SCENE_FIGHT && f.fight && i < 3; i++) {
            const HOST_FIGHTER* w = &f.team[0].pl[i];
            if (w->team_no == 0 && w->sp != was) {
                was = w->sp;
                if (was != 255) host_log("move: frame %u, character %02x, move %d", n, w->pl_type, was);
            }
        }
    }
    if (++tick % 4 || !running || !on || p == NULL || p->fight == NULL) return;      /* 15 times a second */
    memset(&f, 0, sizeof f);
    p->fight(&f);
    memset(&s, 0, sizeof s);
    s.who[0] = s.who[1] = s.who[2] = -1;
    if (f.fight && f.scene == HOST_SCENE_FIGHT) {
        if (f.team[0].cpu && !f.team[1].cpu) side = 1;
        for (i = 0; i < 3; i++) {
            const HOST_FIGHTER* w = &f.team[side].pl[i];
            int n = w->team_no;
            if (n < 0 || n > 2) continue;
            s.who[n] = (signed char)w->load_type, s.assist[n] = (signed char)(w->assist >= 0 && w->assist < 3 ? w->assist : 0);
            s.out[n] = w->vital <= 0, s.form[n] = w->form != 0;
        }
        if (s.who[0] < 0 || s.who[1] < 0 || s.who[2] < 0) return;       /* while two of them change places */
    }       /* anything but the player's match: who stays -1, and the screen black */
    for (i = 0; i < MAPS; i++) s.map[i] = (unsigned char)button_of(side, acts[i]);
    if (memcmp(&s, &last, sizeof s) == 0) return;
    last = s;
    pthread_mutex_lock(&lock);
    next_st = s;
    pthread_mutex_unlock(&lock);
    rouse();
}

/* the select screen's textures, still packed: on the arcade's ROM, or the Dreamcast's SELTEX.BIN. Read on the game's thread, before
   its first frame, as the readers are the game's own */
static void pack_read(void) {
    enum { ARC_AT = 0x21E7C60, ARC_SIZE = 1592000 };
    long n = ARC_SIZE;
    pack = malloc(ARC_SIZE);
    if (!pack) return;
    if (board_program() == &dc_program) n = dc_gd_read_file("SELTEX.BIN", pack, ARC_SIZE);
    else if (!naomi_rom_read(ARC_AT, pack, ARC_SIZE)) n = -1;
    if (n > 0) { pack_size = (size_t)n; return; }
    free(pack), pack = NULL;
}

/* SDL's window is up: its display device is shared, as only one program may drive the screens */
void movelist_start(SDL_Window* w) {
    const char* c = config_get("move_list");
    if (running) return;
    on = !(c != NULL && strcmp(c, "off") == 0);
    drm = (int)SDL_GetNumberProperty(SDL_GetWindowProperties(w), SDL_PROP_WINDOW_KMSDRM_DRM_FD_NUMBER, -1);
    drm = drm >= 0 ? dup(drm) : -1;     /* the same open device, and ours to keep if the window is made anew */
    if (drm < 0 || pipe2(wake, O_NONBLOCK | O_CLOEXEC) < 0) { host_log("move list: no display device"); return; }
    memset(&next_st, 0, sizeof next_st);
    next_st.who[0] = next_st.who[1] = next_st.who[2] = -1;
    for (c = NULL; next_st.map[0] == 0 && c == NULL; c = "") {
        static const int acts[MAPS] = { 4, 5, 6, 7, 8, 9, 10 };
        int i;
        for (i = 0; i < MAPS; i++) next_st.map[i] = (unsigned char)button_of(0, acts[i]);
    }
    leave = 0;
    if (!g_frame) pack_read();
    running = pthread_create(&thread, NULL, run, NULL) == 0;
}

void movelist_stop(void) {
    int i;
    if (!running) return;
    running = 0, leave = 1;
    rouse();
    pthread_join(thread, NULL);
    if (set) set_crtc(before.mode_valid ? before.fb_id : 0, &before.mode, before.x, before.y);
    for (i = 0; i < 2; i++) {
        struct drm_mode_destroy_dumb d = { buf[i].handle };
        if (buf[i].fb) io(DRM_IOCTL_MODE_RMFB, &buf[i].fb);
        if (buf[i].map) munmap(buf[i].map, buf[i].size);
        if (buf[i].handle) io(DRM_IOCTL_MODE_DESTROY_DUMB, &d);
    }
    if (touch >= 0) close(touch);
    if (light[0]) light_set(light_was);
}

const char* movelist_word(void) { return on ? "ON" : "OFF"; }

void movelist_turn(void) {
    on = !on;
    config_set("move_list", on ? "on" : "off");
    rouse();
}
#endif
#endif
