/*
 * movelist_art.inc  (movelist.c's) The page's pictures, made as the game starts: the frame, the cards, the buttons, the arrows and
 * the letters are drawn here as shapes; the portraits are unpacked from the select screen's textures on the player's own game.
 */
#include <math.h>

#include "movelist_font.inc"

enum { SP_CARD, SP_CARD_H, SP_CARD_ON, SP_ROW, SP_FRAME, SP_FRAME_P, SP_B_Y, SP_B_X, SP_B_B, SP_B_A, SP_B_L1, SP_B_R1, SP_B_L2, SP_B_R2,
       SP_B_ST, SP_B_SE, SP_B_NO, SP_S_Y, SP_S_X, SP_S_B, SP_S_A, SP_S_L1, SP_S_R1, SP_S_L2, SP_S_R2, SP_S_ST, SP_S_SE, SP_S_NO,
       SP_W1, SP_O1 = SP_W1 + 9, SP_TURN = SP_O1 + 9, SP_ANY, SPRITES };
enum { FT_NAME, FT_NAME2, FT_NAME3, FT_LABEL, FT_TITLE, FT_TAG, FT_WORD, FT_HINT, FT_PAGE, FONTS };

static short ml_sprite[SPRITES][4];                                             /* x, y, width and height in the sheet */
static struct { short y, cw, ch, per, pad; unsigned char w[98]; } ml_font[FONTS];   /* its rows in the sheet, a cell's size, cells a row */
static const struct { unsigned char size, sans, gap, edge; uint32_t colour; } ml_face[FONTS] = {    /* edge: a dark blue rim */
    { 50, 0, 2, 3, 0xFFFFFF }, { 36, 0, 1, 2, 0xFFFFFF }, { 22, 0, 1, 0, 0xFFFFFF }, { 24, 0, 2, 0, 0x19F08A }, { 25, 0, 1, 0, 0xFFFFFF },
    { 17, 0, 1, 0, 0xFFEE3A }, { 20, 1, 0, 0, 0xFFFFFF }, { 14, 1, 0, 0, 0xB9B4E8 }, { 25, 0, 1, 0, 0xFFFFFF } };

/* ---- shapes: outlines filled by the nonzero rule, their edges smooth ---- */
typedef struct { float x0, y0, x1, y1; int way; } EDGE;
typedef struct { uint8_t* px; int w, h; } SHEET;     /* RGBA */
typedef struct { int across; float from, to; int n; float at[6]; uint32_t c[6]; } PAINT;     /* a gradient, ARGB */
static EDGE* edge;
static int edges, edge_room;
static float last_x, last_y;

static void line_to(float x, float y) {
    if (y != last_y) {
        if (edges == edge_room) {
            EDGE* more = realloc(edge, sizeof *edge * (size_t)(edge_room + 2048));
            if (!more) return;
            edge = more, edge_room += 2048;
        }
        edge[edges++] = last_y < y ? (EDGE){ last_x, last_y, x, y, 1 } : (EDGE){ x, y, last_x, last_y, -1 };
    }
    last_x = x, last_y = y;
}

static void poly(const float* p, int n) {       /* closed; n points */
    int i;
    last_x = p[n * 2 - 2], last_y = p[n * 2 - 1];
    for (i = 0; i < n; i++) line_to(p[i * 2], p[i * 2 + 1]);
}

static void poly_same(const float* p, int n) {  /* turned so that two of them never cancel out */
    float area = 0, q[8];
    int i;
    for (i = 0; i < n; i++) area += p[i * 2] * p[(i + 1) % n * 2 + 1] - p[(i + 1) % n * 2] * p[i * 2 + 1];
    if (area >= 0) { poly(p, n); return; }
    for (i = 0; i < n; i++) q[i * 2] = p[(n - 1 - i) * 2], q[i * 2 + 1] = p[(n - 1 - i) * 2 + 1];
    poly(q, n);
}

/* corners of radius r; back: the other way round, a hole */
static void box(float x, float y, float w, float h, float r, int back) {
    float p[4 * 9 * 2];
    int i, k, n = 0;
    if (r < 0) r = 0;
    for (k = 0; k < 4; k++) {
        const float cx = k == 0 || k == 3 ? x + w - r : x + r, cy = k < 2 ? y + h - r : y + r;
        for (i = 0; i < 9; i++, n++) {
            const float a = (float)M_PI / 2 * (k + i / 8.0f);
            p[n * 2] = cx + r * cosf(a), p[n * 2 + 1] = cy + r * sinf(a);
        }
    }
    if (back) {
        for (i = 0; i < n / 2; i++) {
            const float a = p[i * 2], b = p[i * 2 + 1];
            p[i * 2] = p[(n - 1 - i) * 2], p[i * 2 + 1] = p[(n - 1 - i) * 2 + 1];
            p[(n - 1 - i) * 2] = a, p[(n - 1 - i) * 2 + 1] = b;
        }
    }
    poly(p, n);
}

static int by_top(const void* a, const void* b) {
    const float d = ((const EDGE*)a)->y0 - ((const EDGE*)b)->y0;
    return d < 0 ? -1 : d > 0;
}

static uint32_t shade(const PAINT* p, float at) {
    float t = (at - p->from) / (p->to - p->from), k;
    uint32_t r = 0;
    int i, s;
    for (i = 0; i < p->n && t >= p->at[i]; i++) { }
    if (i == 0 || i == p->n) return p->c[i ? i - 1 : 0];
    k = p->at[i] > p->at[i - 1] ? (t - p->at[i - 1]) / (p->at[i] - p->at[i - 1]) : 1;
    for (s = 0; s < 32; s += 8) r |= (uint32_t)((p->c[i - 1] >> s & 255) * (1 - k) + (p->c[i] >> s & 255) * k + 0.5f) << s;
    return r;
}

static void over(uint8_t* d, uint32_t c, float cover) {
    const float a = (c >> 24) / 255.0f * cover, b = d[3] / 255.0f * (1 - a), all = a + b;
    if (all <= 0) return;
    d[0] = (uint8_t)(((c >> 16 & 255) * a + d[0] * b) / all + 0.5f);
    d[1] = (uint8_t)(((c >> 8 & 255) * a + d[1] * b) / all + 0.5f);
    d[2] = (uint8_t)(((c & 255) * a + d[2] * b) / all + 0.5f);
    d[3] = (uint8_t)(all * 255 + 0.5f);
}

/* the outlines so far, in the paint; then none */
static void fill(SHEET* s, const PAINT* p) {
    enum { SUB = 8, MOST = 256 };
    static float cover[W + 2];
    EDGE* live[MOST];
    int next = 0, lives = 0, x, y, k, i, j;
    float low = 0;
    if (edges == 0) return;
    qsort(edge, (size_t)edges, sizeof *edge, by_top);
    for (i = 0; i < edges; i++) if (edge[i].y1 > low) low = edge[i].y1;
    for (y = edge[0].y0 > 0 ? (int)edge[0].y0 : 0; y < s->h && y < low; y++) {
        int from = s->w, to = -1;
        for (k = 0; k < SUB; k++) {
            const float sy = y + (k + 0.5f) / SUB;
            struct { float x; int way; } hit[MOST], t;
            int n = 0, in = 0;
            while (next < edges && edge[next].y0 <= sy) {
                if (lives < MOST) live[lives++] = &edge[next];
                next++;
            }
            for (i = j = 0; i < lives; i++) if (live[i]->y1 > sy) live[j++] = live[i];
            lives = j;
            for (i = 0; i < lives; i++) {
                const EDGE* e = live[i];
                t.x = e->x0 + (e->x1 - e->x0) * (sy - e->y0) / (e->y1 - e->y0), t.way = e->way;
                for (j = n++; j > 0 && hit[j - 1].x > t.x; j--) hit[j] = hit[j - 1];
                hit[j] = t;
            }
            for (i = 0; i + 1 < n; i++) {
                float a = hit[i].x, b = hit[i + 1].x;
                in += hit[i].way;
                a = a < 0 ? 0 : a, b = b > s->w ? s->w : b;
                if (!in || b <= a) continue;
                if ((int)a < from) from = (int)a;
                for (x = (int)a; x < b; x++) {
                    const float l = a > x ? a : x, r = b < x + 1 ? b : x + 1;
                    cover[x] += (r - l) / SUB;
                    if (x > to) to = x;
                }
            }
        }
        for (x = from; x <= to; x++) {
            if (cover[x] > 0) over(s->px + (y * s->w + x) * 4, shade(p, p->across ? x + 0.5f : y + 0.5f), cover[x] > 1 ? 1 : cover[x]);
            cover[x] = 0;
        }
    }
    edges = 0;
}

static void flat(SHEET* s, uint32_t rgb) {
    const PAINT p = { 0, 0, 1, 1, { 0 }, { 0xFF000000 | rgb } };
    fill(s, &p);
}

/* ---- letters ---- */
enum { PEN_MOST = 400 };
static void rim(const float* p, int n, float r) {       /* a line along a closed outline, r to each side, its corners sharp */
    int i;
    for (i = 0; i < n; i++) {
        const float *a = p + i * 2, *b = p + (i + 1) % n * 2, *c = p + (i + 2) % n * 2;
        const float u = b[0] - a[0], v = b[1] - a[1], l = sqrtf(u * u + v * v), s = c[0] - b[0], t = c[1] - b[1], m = sqrtf(s * s + t * t);
        float nx, ny, ox, oy, side, dot;
        if (l < 1e-4f) continue;
        nx = -v / l * r, ny = u / l * r;
        poly_same((float[]){ a[0] + nx, a[1] + ny, b[0] + nx, b[1] + ny, b[0] - nx, b[1] - ny, a[0] - nx, a[1] - ny }, 4);
        if (m < 1e-4f) continue;
        ox = -t / m * r, oy = s / m * r;
        side = u * t - v * s > 0 ? -1 : 1, dot = (nx * ox + ny * oy) / (r * r);
        nx *= side, ny *= side, ox *= side, oy *= side;
        if (dot > -0.87f) {     /* as far as four times the line's width */
            const float k = 1 / (1 + dot);
            poly_same((float[]){ b[0], b[1], b[0] + nx, b[1] + ny, b[0] + (nx + ox) * k, b[1] + (ny + oy) * k, b[0] + ox, b[1] + oy }, 4);
        } else {
            poly_same((float[]){ b[0], b[1], b[0] + nx, b[1] + ny, b[0] + ox, b[1] + oy }, 3);
        }
    }
}

/* Anton a little smaller and a good deal wider than it is, for the headings' look; the sans as it is. Its width */
static const float anton_x = 0.873f * 1.2f, anton_y = 0.873f, bolder = 0.014f;
static float letter_w(int sans, int c, float size) {
    return (sans ? sans_data[sans_at[c]] : anton[anton_at[c]] * anton_x) * size / 2048;
}

/* the outlines of letter c, its foot at y; r: only its rim */
static void letter_put(int sans, int c, float size, float x, float y, float r) {
    const short* d = sans ? sans_data + sans_at[c] : anton + anton_at[c];
    const float sx = size / 2048 * (sans ? 1 : anton_x), sy = size / 2048 * (sans ? 1 : anton_y);
    int k, i, j, parts = d[1];
    for (d += 2, k = 0; k < parts; k++) {
        float p[PEN_MOST * 2];
        const int m = *d++;
        int n = 0;
        for (i = 0; i < m && n + 6 < PEN_MOST; i++) {
            const short *a = d + i * 2, *b = d + (i + 1) % m * 2, *z = d + (i + m - 1) % m * 2;
            const float ax = (float)(a[0] >> 1), ay = a[1], bx = (float)(b[0] >> 1), by = b[1], zx = (float)(z[0] >> 1), zy = z[1];
            if (a[0] & 1) {
                p[n * 2] = x + ax * sx, p[n++ * 2 + 1] = y - ay * sy;
            } else {        /* a bend, from the point before or half way to it, to the next one or half way */
                const float fx = z[0] & 1 ? zx : (zx + ax) / 2, fy = z[0] & 1 ? zy : (zy + ay) / 2;
                const float tx = b[0] & 1 ? bx : (bx + ax) / 2, ty = b[0] & 1 ? by : (by + ay) / 2;
                for (j = 1; j < (b[0] & 1 ? 5 : 6); j++) {
                    const float t = j / 5.0f, q = 1 - t;
                    p[n * 2] = x + (q * q * fx + 2 * q * t * ax + t * t * tx) * sx;
                    p[n++ * 2 + 1] = y - (q * q * fy + 2 * q * t * ay + t * t * ty) * sy;
                }
            }
        }
        d += m * 2;
        if (r > 0) rim(p, n, r); else poly(p, n);
    }
}

static float word_w(int sans, const char* s, float size, float gap) {
    float w = 0;
    for (; *s; s++) w += letter_w(sans, *s - 32, size) + gap;
    return w;
}
static void word_put(int sans, const char* s, float size, float gap, float x, float y) {
    for (; *s; s++) {
        letter_put(sans, *s - 32, size, x, y, 0);
        x += letter_w(sans, *s - 32, size) + gap;
    }
}

static int fonts_place(void) {      /* the cells' sizes and the letters' widths; the sheet's height */
    int f, i, y = 0;
    for (f = 0; f < FONTS; f++) {
        const int size = ml_face[f].size;
        ml_font[f].y = (short)y, ml_font[f].pad = (short)(size / 4);
        ml_font[f].cw = (short)(size * 155 / 100 + 6), ml_font[f].ch = (short)(size * 155 / 100 + 4);
        ml_font[f].per = (short)(W / ml_font[f].cw);
        for (i = 0; i < 98; i++) ml_font[f].w[i] = (unsigned char)(letter_w(ml_face[f].sans, i, (float)size) + ml_face[f].gap + 0.5f);
        y += (98 + ml_font[f].per - 1) / ml_font[f].per * ml_font[f].ch;
    }
    return y;
}

static void fonts_draw(SHEET* s) {
    int f, i;
    for (f = 0; f < FONTS; f++) {
        for (i = 0; i < 98; i++) {
            const float size = ml_face[f].size, x = (float)(i % ml_font[f].per * ml_font[f].cw + ml_font[f].pad);
            const float y = ml_font[f].y + i / ml_font[f].per * ml_font[f].ch + floorf(ml_font[f].ch / 2.0f + size * (ml_face[f].sans ? 0.36f : 0.4f));
            if (ml_face[f].edge) {
                letter_put(ml_face[f].sans, i, size, x, y, (ml_face[f].edge == 3 ? 3 : 2.5f) + size * bolder);
                flat(s, 0x0A1C5C);
            }
            letter_put(ml_face[f].sans, i, size, x, y, 0);
            flat(s, ml_face[f].colour);
            if (!ml_face[f].sans) letter_put(0, i, size, x, y, size * bolder), flat(s, ml_face[f].colour);
        }
    }
}

/* ---- the frame and the sprites ---- */
static void frame_draw(SHEET* s) {
    static const PAINT ribbon = { 0, 26, 102, 6, { 5 / 76.0f, 5 / 76.0f, 0.45f, 71 / 76.0f, 71 / 76.0f, 1 },
                                  { 0xFF7A3CF0, 0xFF5FE4FF, 0xFF22A4F4, 0xFF1668E0, 0xFF7A3CF0, 0xFF7A3CF0 } };
    static const PAINT rule = { 1, 0, W, 3, { 0, 0.45f, 1 }, { 0xFFFFE81C, 0xFFFF9A7A, 0xFFFF45E0 } };
    static const PAINT pill = { 0, 716, 756, 4, { 0, 0.5f, 0.55f, 1 }, { 0xFFFFFFFF, 0xFFB9C8BD, 0xFF8FA396, 0xFFDFE8E0 } };
    int i;
    box(0, 0, W, H, 0, 0), flat(s, 0);
    box(0, 26, 612, 76, 0, 0), fill(s, &ribbon);
    for (i = 0; i < 8; i++) {
        PAINT tick = { 0, 0, 1, 1, { 0 }, { 0 } };
        tick.c[0] = (uint32_t)((1 - i * 0.12f) * 255 + 0.5f) << 24 | 0xD8FF5A;
        box(482 + i * 15.0f, 39, 11.0f - i, 50, 0, 0), fill(s, &tick);
    }
    box(0, 160, W, 3, 0, 0), fill(s, &rule);
    for (i = 0; i < 2; i++) {
        const float x = i ? 854 : 20, w = word_w(0, i ? "NEXT" : "PREV", 26, 1), at = x + (150 - w - 26) / 2, a = i ? at + w + 7 : at;
        box(x, 714, 150, 44, 22, 0), flat(s, 0x4B5A50);
        box(x + 2, 716, 146, 40, 20, 0), fill(s, &pill);
        if (i) poly((float[]){ a, 727, a + 18, 736, a, 745 }, 3); else poly((float[]){ a, 736, a + 18, 727, a + 18, 745 }, 3);
        word_put(0, i ? "NEXT" : "PREV", 26, 1, i ? at : at + 26, 745);
        flat(s, 0xE01028);
    }
    box(450, 714, 124, 44, 6, 0), flat(s, 0x8FA396);
    box(452, 716, 120, 40, 4, 0), flat(s, 0x101014);
}

static int sprites_place(void) {
    static const short size[] = { 42, 42, 42, 42, 52, 52, 52, 52, 88, 100, 42, 30, 30, 30, 30, 37, 37, 37, 37, 63, 72, 30 };
    int i, x = 0, y = 0, row = 0;
    for (i = 0; i < SPRITES; i++) {
        int w = 42, h = 42;
        if (i <= SP_CARD_ON) w = 485, h = 110;
        else if (i == SP_ROW) w = 376, h = 66;
        else if (i <= SP_FRAME_P) w = 118, h = 146;
        else if (i <= SP_S_NO) w = size[i - SP_B_Y], h = i < SP_S_Y ? 42 : 30;
        else if (i < SP_TURN) w = h = 35;
        if (x + w > W) x = 0, y += row + 2, row = 0;
        ml_sprite[i][0] = (short)x, ml_sprite[i][1] = (short)y, ml_sprite[i][2] = (short)w, ml_sprite[i][3] = (short)h;
        x += w + 2, row = h > row ? h : row;
    }
    return y + row + 2;
}

static void sprites_draw(SHEET* all) {
    static const uint32_t button[11] = { 0xFF5CC8, 0x35E08C, 0x3FB0FF, 0xFF4636, 0xFFE030, 0xFFE030, 0xB48CFF, 0xB48CFF, 0xE8E8EE, 0xE8E8EE, 0x9098A8 };
    static const char* const label[11] = { "Y", "X", "B", "A", "L1", "R1", "L2", "R2", "START", "SELECT", "?" };
    static const short angle[10] = { 0, 225, 180, 135, 270, 0, 90, 315, 0, 45 };
    int i, k;
    for (i = 0; i < SPRITES; i++) {
        const float x = ml_sprite[i][0], y = ml_sprite[i][1], w = ml_sprite[i][2], h = ml_sprite[i][3];
        if (i == SP_CARD || i == SP_CARD_H) {
            const PAINT head = { 0, y + 3, y + 45, 2, { 0, 1 }, { i == SP_CARD ? 0xFF7B6CF0 : 0xFFFF3FB4, i == SP_CARD ? 0xFF4A30B4 : 0xFFC00F6A } };
            box(x, y, w, h, 6, 0), flat(all, i == SP_CARD ? 0x6A5AE0 : 0xFF3FB4);
            box(x + 3, y + 3, w - 6, h - 6, 3, 0), flat(all, 0x0B0912);
            box(x + 3, y + 3, w - 6, 20, 3, 0), fill(all, &head);
            box(x + 3, y + 10, w - 6, 35, 0, 0), fill(all, &head);
        } else if (i == SP_ROW) {
            const PAINT bar = { 1, x, x + 310, 2, { 0, 1 }, { 0xFF3A1290, 0xFF7A2EE0 } };
            const PAINT rule = { 1, x + 16, x + 310, 3, { 0, 0.45f, 1 }, { 0xFFFFE81C, 0xFFFF9A7A, 0xFFFF45E0 } };
            poly((float[]){ x, y, x + 310, y, x + 310, y + 32, x + 16, y + 32 }, 4), fill(all, &bar);
            box(x + 16, y + 32, 294, 5, 0, 0), fill(all, &rule);
            box(x + 310, y, 66, 66, 0, 0), flat(all, 0x35D8F4);
            box(x + 313, y + 3, 60, 60, 0, 0), flat(all, 0);
        } else if (i <= SP_FRAME_P) {
            const float r = i == SP_CARD_ON ? 6 : 3;
            box(x, y, w, h, r, 0), box(x + 5, y + 5, w - 10, h - 10, r - 5, 1);
            flat(all, i == SP_CARD_ON ? 0xD8FF5A : i == SP_FRAME ? 0x35D8F4 : 0x7A2EE0);
        } else if (i <= SP_S_NO) {
            const int small = i >= SP_S_Y;
            const char* t;
            float r, f;
            k = (i - SP_B_Y) % 11, t = label[k];
            r = strlen(t) < 3 ? h / 2 : 8;
            f = strlen(t) < 2 ? (small ? 18 : 26) : strlen(t) == 2 ? (small ? 14 : 21) : (small ? 12 : 18);
            box(x, y, w, h, r, 0), flat(all, 0xFFFFFF);
            box(x + 2, y + 2, w - 4, h - 4, r - 2, 0), flat(all, button[k]);
            word_put(1, t, f, 0, x + (w - word_w(1, t, f, 0)) / 2, y + floorf(h / 2 + f * 0.3465f + 0.5f));
            flat(all, 0x08060C);
        } else if (i < SP_TURN) {
            static const float shape[14] = { 17.5f, 1.5f, 31, 16.5f, 22.8f, 16.5f, 22.8f, 33, 12.2f, 33, 12.2f, 16.5f, 4, 16.5f };
            const int way = (i - SP_W1) % 9 + 1;
            float p[14];
            for (k = 0; k < 7; k++) {
                const float a = angle[way] * (float)M_PI / 180, u = shape[k * 2] - 17.5f, v = shape[k * 2 + 1] - 17.5f;
                p[k * 2] = x + 17.5f + u * cosf(a) - v * sinf(a), p[k * 2 + 1] = y + 17.5f + u * sinf(a) + v * cosf(a);
            }
            if (way == 5) box(x + 10.5f, y + 10.5f, 14, 14, 7, 0); else poly(p, 7);
            flat(all, i < SP_O1 ? 0xFFFFFF : 0xFFE030);
        } else if (i == SP_TURN) {
            float p[2 * 50];
            for (k = 0; k < 25; k++) {      /* from the top, clockwise, to a little before it */
                const float a = (-90 + 302.2f * k / 24) * (float)M_PI / 180;
                p[k * 2] = x + 21 + 18.5f * cosf(a), p[k * 2 + 1] = y + 21 + 18.5f * sinf(a);
                p[98 - k * 2] = x + 21 + 13.5f * cosf(a), p[99 - k * 2] = y + 21 + 13.5f * sinf(a);
            }
            poly(p, 50), flat(all, 0xFFFFFF);
            poly((float[]){ x + 18.75f, y, x + 12, y + 5, x + 21, y + 13, x + 21, y }, 4), flat(all, 0xFFFFFF);
        } else {
            static const float tip[4][6] = { { 21, 0, 28, 9, 14, 9 }, { 21, 42, 28, 33, 14, 33 }, { 0, 21, 9, 14, 9, 28 }, { 42, 21, 33, 14, 33, 28 } };
            int j;
            for (k = 0; k < 4; k++) {
                float p[6];
                for (j = 0; j < 6; j++) p[j] = tip[k][j] + (j & 1 ? y : x);
                poly(p, 3), flat(all, 0xFFFFFF);
            }
            box(x + 17, y + 17, 8, 8, 0, 0), flat(all, 0xFFFFFF);
        }
    }
}

/* ---- the portraits: SELTEX, the same pack on the arcade's ROM and the Dreamcast's disc ---- */
enum { FACES = 58, BIG_W = 108, BIG_H = 136, SMALL = 60, PAGES = 15 * 65536 };    /* four faces a page of 256 by 256 */

static int unpack(const uint16_t* s, size_t words, uint16_t* d, int room) {     /* the game's Meltw, kept inside both */
    const uint16_t* end = s + words;
    int n = 0, bit = 0, flag = 0, back, len;
    while (s < end && n < room) {
        if (!bit) { flag = *s++, bit = 0x8000; continue; }
        if (flag & bit) {
            back = *s++;
            if (back >> 11) len = back >> 11, back &= 0x7FF;
            else if (s < end) len = *s++;
            else break;
            if ((!back && !len) || back > n) break;
            for (; len > 0 && n < room; len--, n++) d[n] = back ? d[n - back] : 0;
        } else {
            d[n++] = *s++;
        }
        bit >>= 1;
    }
    return n;
}

static float lanczos(float x) {
    x = fabsf(x) * (float)M_PI;
    return x < 1e-4f ? 1 : x >= 3 * (float)M_PI ? 0 : 3 * sinf(x) * sinf(x / 3) / (x * x);
}

/* a picture w0 by h0 of three colours made w by h */
static void resize(const uint8_t* s, int w0, int h0, uint8_t* d, int w, int h) {
    static float mid[BIG_W * 80 * 3];
    int pass, i, j, k, c;
    for (pass = 0; pass < 2; pass++) {
        const int from = pass ? h0 : w0, to = pass ? h : w, lines = pass ? w : h0;
        const float step = (float)from / to, wide = step > 1 ? step : 1;
        for (i = 0; i < to; i++) {
            const float at = (i + 0.5f) * step - 0.5f;
            const int a = (int)ceilf(at - 3 * wide), b = (int)floorf(at + 3 * wide);
            float way[16], sum = 0;
            for (k = a; k <= b; k++) sum += way[k - a] = lanczos((k - at) / wide);
            for (j = 0; j < lines; j++) {
                for (c = 0; c < 3; c++) {
                    float v = 0;
                    for (k = a; k <= b; k++) {
                        const int q = k < 0 ? 0 : k >= from ? from - 1 : k;
                        v += way[k - a] * (pass ? mid[(q * w + j) * 3 + c] : s[(j * w0 + q) * 3 + c]);
                    }
                    v /= sum;
                    if (pass) d[(i * w + j) * 3 + c] = v <= 0 ? 0 : v >= 255 ? 255 : (uint8_t)(v + 0.5f);
                    else mid[(j * w + i) * 3 + c] = v;
                }
            }
        }
    }
}

static int spread(int v) {      /* its bits to every second place */
    int r = 0, b;
    for (b = 0; b < 8; b++) r |= (v >> b & 1) << 2 * b;
    return r;
}

static int faces_make(const uint8_t* pack, size_t size) {
    uint16_t* tex = calloc(PAGES, 2);
    uint8_t *big = malloc(FACES * BIG_W * BIG_H * 3), *small = malloc(FACES * SMALL * SMALL * 3);
    int no, x, y, ok = tex && big && small && unpack((const uint16_t*)(const void*)pack, size / 2, tex, PAGES) == PAGES;
    for (no = 0; ok && no < FACES; no++) {
        uint8_t one[64 * 80 * 3], *o = one;
        for (y = 24; y < 104; y++) {
            for (x = 0; x < 64; x++, o += 3) {
                const int v = tex[(no >> 2) * 65536 + (spread((no & 3) * 64 + x) << 1 | spread(255 - y))];
                o[0] = (uint8_t)((v >> 11) * 255 / 31), o[1] = (uint8_t)((v >> 5 & 63) * 255 / 63), o[2] = (uint8_t)((v & 31) * 255 / 31);
            }
        }
        resize(one, 64, 80, big + no * BIG_W * BIG_H * 3, BIG_W, BIG_H);
        resize(one + 10 * 64 * 3, 64, 64, small + no * SMALL * SMALL * 3, SMALL, SMALL);
    }
    free(tex);
    if (!ok) { free(big); free(small); return 0; }
    g_big = big, g_small = small;
    return 1;
}

/* everything; pack: the select screen's textures, or NULL: the list without portraits */
static int art_make(const uint8_t* pack, size_t size) {
    SHEET frame = { calloc(W * H, 4), W, H }, sprites = { NULL, W, 0 }, fonts = { NULL, W, 0 };
    int i;
    sprites.h = sprites_place(), fonts.h = fonts_place();
    sprites.px = calloc((size_t)(W * sprites.h), 4), fonts.px = calloc((size_t)(W * fonts.h), 4);
    if (!frame.px || !sprites.px || !fonts.px) { free(frame.px); free(sprites.px); free(fonts.px); return 0; }
    frame_draw(&frame), sprites_draw(&sprites), fonts_draw(&fonts);
    free(edge), edge = NULL, edge_room = 0;
    for (i = 0; i < W * H * 4; i += 4) {        /* as the screen takes it */
        const uint8_t* p = frame.px + i;
        const uint32_t v = (uint32_t)p[0] << 16 | (uint32_t)p[1] << 8 | p[2];
        memcpy(frame.px + i, &v, 4);
    }
    g_frame = (const uint32_t*)(const void*)frame.px, g_sprites = sprites.px, g_fonts = fonts.px;
    if (pack) faces_make(pack, size);
    return 1;
}
