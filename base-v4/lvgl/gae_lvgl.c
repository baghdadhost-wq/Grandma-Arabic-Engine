/* Grandma Arabic Engine - LVGL 9.3 integration (see gae_lvgl.h). */
#include "gae_lvgl.h"
#include <string.h>

int gae_lvgl_prepare(const char *logical, size_t n, char *out, size_t cap, size_t *outn){
    return gae_process_utf8(logical, n, GAE_DIR_AUTO, out, cap, outn);
}

#ifdef GAE_WITH_LVGL
void gae_lvgl_set_label(lv_obj_t *label, const char *logical){
    char buf[512]; size_t ol = 0;
    if (!label || !logical) return;
    /* v3 wrote buf[ol]=0 with ol up to sizeof buf (1-byte overflow): keep room for the NUL */
    if (gae_lvgl_prepare(logical, strlen(logical), buf, sizeof buf - 1u, &ol) != GAE_OK) return;
    buf[ol] = 0;
    lv_obj_set_style_base_dir(label, LV_BASE_DIR_LTR, 0); /* text already visual-ordered */
    lv_label_set_text(label, buf);
}

/* ---- lv_font_t adapter over a gae_fontset_t ---- */
static bool get_dsc(const lv_font_t *lf, lv_font_glyph_dsc_t *d, uint32_t letter, uint32_t next){
    const gae_lv_font_t *f = (const gae_lv_font_t *)lf;
    const gae_bfont_t *bf; const gae_glyph_t *g = gae_fontset_glyph(f->fs, letter, &bf);
    (void)next;
    if (!g) return false;
    d->resolved_font = lf;
    d->adv_w = g->adv;
    d->box_w = g->w; d->box_h = g->h;
    d->ofs_x = g->x;
    d->ofs_y = (int16_t)(g->y - (int)g->h);          /* LVGL: bottom of box above baseline */
    d->format = LV_FONT_GLYPH_FORMAT_A8;
    d->stride = 0;
    d->is_placeholder = 0;
    d->gid.index = letter;
    return true;
}

static const void *get_bitmap(lv_font_glyph_dsc_t *d, lv_draw_buf_t *buf){
    const gae_lv_font_t *f = (const gae_lv_font_t *)d->resolved_font;
    const gae_bfont_t *bf; const gae_glyph_t *g;
    uint32_t stride;
    if (!f || !buf) return NULL;
    g = gae_fontset_glyph(f->fs, d->gid.index, &bf);
    if (!g) return NULL;
    stride = buf->header.stride;
    for (unsigned y = 0; y < g->h; y++) {
        uint8_t *row = buf->data + y * stride;
        for (unsigned x = 0; x < g->w; x++) row[x] = (uint8_t)(gae_glyph_px(bf, g, x, y) * 17u);
    }
    return buf;
}

void gae_lv_font_init(gae_lv_font_t *f, const gae_fontset_t *fs){
    memset(f, 0, sizeof *f);
    f->fs = fs;
    f->font.get_glyph_dsc = get_dsc;
    f->font.get_glyph_bitmap = get_bitmap;
    f->font.line_height = fs->ascent + fs->descent;
    f->font.base_line = fs->descent;
    f->font.underline_position = -2;
    f->font.underline_thickness = 1;
}

/* ---- text object ---- */
typedef struct { lv_layer_t *layer; lv_draw_letter_dsc_t *dsc; int32_t x, y; gae_lv_font_t *lf; lv_color_t col; } walk_t;

static void place_cb(void *u, const gae_placed_t *p){
    walk_t *w = (walk_t *)u;
    if (p->g) {
        /* lv_draw_letter: box.x1 = pt.x - adv/2 + ofs_x ; box.y1 = pt.y - box_h - ofs_y */
        lv_point_t pt;
        int32_t X = w->x + p->x, Y = w->y + p->y;
        pt.x = X - p->g->x + p->g->adv / 2;
        pt.y = Y + (int32_t)p->g->h + (p->g->y - (int32_t)p->g->h);
        w->dsc->unicode = p->cp;
        lv_draw_letter(w->layer, w->dsc, &pt);
    } else {                                   /* missing glyph: hollow box */
        lv_draw_rect_dsc_t r; lv_area_t a;
        lv_draw_rect_dsc_init(&r);
        r.bg_opa = LV_OPA_TRANSP; r.border_width = 1; r.border_color = w->col; r.border_opa = LV_OPA_COVER;
        a.x1 = w->x + p->x; a.y1 = w->y + p->y; a.x2 = a.x1 + p->w - 1; a.y2 = a.y1 + p->h - 1;
        lv_draw_rect(w->layer, &r, &a);
    }
}

static void draw_event(lv_event_t *ev){
    lv_obj_t *obj = lv_event_get_target(ev);
    gae_lv_text_t *st = (gae_lv_text_t *)lv_event_get_user_data(ev);
    lv_layer_t *layer = lv_event_get_layer(ev);
    lv_area_t c; gae_layout_t L; gae_line_t ln; gae_layout_opts_t o;
    lv_draw_letter_dsc_t dsc; walk_t w; int32_t ty = 0, row = 0, h;
    if (!st || !st->text || !st->engine || !st->font) return;
    lv_obj_get_content_coords(obj, &c);
    h = lv_area_get_height(&c);
    o = st->opts;
    o.width = (uint16_t)lv_area_get_width(&c);
    lv_draw_letter_dsc_init(&dsc);
    dsc.font = &st->font->font;
    dsc.color = lv_obj_get_style_text_color(obj, LV_PART_MAIN);
    dsc.opa = lv_obj_get_style_text_opa(obj, LV_PART_MAIN);
    w.layer = layer; w.dsc = &dsc; w.lf = st->font; w.col = dsc.color;
    if (gae_layout_begin(&L, st->engine, st->font->fs, st->text, st->len, &o) != GAE_OK) return;
    while (gae_layout_next(&L, &ln) == 1) {
        int32_t top = ty - st->scroll;
        if (top + ln.height > 0 && top < h) {
            if (row == st->highlight_line) {
                lv_draw_rect_dsc_t r; lv_area_t a;
                lv_draw_rect_dsc_init(&r);
                r.bg_color = dsc.color; r.bg_opa = LV_OPA_COVER; r.radius = 4;
                a.x1 = c.x1; a.x2 = c.x2; a.y1 = c.y1 + top; a.y2 = c.y1 + top + ln.height - 1;
                lv_draw_rect(layer, &r, &a);
                dsc.color = lv_obj_get_style_bg_color(lv_obj_get_screen(obj), LV_PART_MAIN);
            }
            w.x = c.x1; w.y = c.y1 + top + ln.asc;
            gae_layout_walk(&L, &ln, place_cb, &w);
            dsc.color = w.col;
        }
        ty += ln.height; row++;
    }
    st->text_h = ty; st->lines = L.lines;
}

lv_obj_t *gae_lv_text_create(lv_obj_t *parent, gae_lv_text_t *st){
    lv_obj_t *o = lv_obj_create(parent);
    lv_obj_remove_style_all(o);
    lv_obj_remove_flag(o, LV_OBJ_FLAG_SCROLLABLE | LV_OBJ_FLAG_CLICKABLE);
    lv_obj_add_event_cb(o, draw_event, LV_EVENT_DRAW_MAIN, st);
    if (st && st->text && !st->len) st->len = strlen(st->text);
    return o;
}

void gae_lv_text_set(lv_obj_t *obj, const char *utf8){
    lv_event_dsc_t *d = lv_obj_get_event_dsc(obj, 0);
    gae_lv_text_t *st = d ? (gae_lv_text_t *)lv_event_dsc_get_user_data(d) : NULL;
    if (!st) return;
    st->text = utf8; st->len = utf8 ? strlen(utf8) : 0;
    lv_obj_invalidate(obj);
}

void gae_lv_text_scroll_to(lv_obj_t *obj, int32_t y){
    lv_event_dsc_t *d = lv_obj_get_event_dsc(obj, 0);
    gae_lv_text_t *st = d ? (gae_lv_text_t *)lv_event_dsc_get_user_data(d) : NULL;
    if (!st) return;
    st->scroll = y < 0 ? 0 : y;
    lv_obj_invalidate(obj);
}
#endif
