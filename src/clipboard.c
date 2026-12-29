#include "fw.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* Full Amiga IFF Clipboard support (FTXT + optional AWRT rich attrs, ILBM/PBM graphics,
 * OS DataTypes clipboard picture fallback, multi-unit 0..9, file import/export).
 */

static uint32_t fnv1a(const uint8_t *data, size_t len)
{
    uint32_t h = 2166136261U;
    size_t i;
    for (i = 0; i < len; i++) {
        h ^= (uint32_t)data[i];
        h *= 16777619U;
    }
    return h;
}

static void clip_free_gfx(FwGraphic *g)
{
    if (!g) return;
    free(g->ilbm_raw);
    free(g->argb);
    memset(g, 0, sizeof(*g));
}

static void clip_copy_gfx(FwGraphic *dst, const FwGraphic *src)
{
    clip_free_gfx(dst);
    *dst = *src;
    if (src->ilbm_raw && src->ilbm_raw_len > 0) {
        dst->ilbm_raw = (uint8_t *)malloc(src->ilbm_raw_len);
        if (dst->ilbm_raw) memcpy(dst->ilbm_raw, src->ilbm_raw, src->ilbm_raw_len);
        else dst->ilbm_raw_len = 0;
    } else {
        dst->ilbm_raw = NULL;
        dst->ilbm_raw_len = 0;
    }
    if (src->argb && src->img_w > 0 && src->img_h > 0) {
        size_t nb = (size_t)src->img_w * (size_t)src->img_h * sizeof(uint32_t);
        dst->argb = (uint32_t *)malloc(nb);
        if (dst->argb) memcpy(dst->argb, src->argb, nb);
    } else {
        dst->argb = NULL;
    }
}

/* Build FORM FTXT with CHRS (standard text) + AWRT (AiWiter rich attribute chunk) */
static int build_ftxt_rich(const FwDocument *doc, uint8_t **out, size_t *out_len)
{
    size_t tlen, chrs_pad, awrt_body, awrt_pad, form_payload, pos = 0;
    uint8_t *buf;
    int i, acnt;
    if (!doc || !doc->clip_text || doc->clip_len <= 0) return 0;
    tlen = (size_t)doc->clip_len;
    chrs_pad = tlen & 1U;
    acnt = (doc->clip_attr_defs && doc->clip_attr_count > 0) ? doc->clip_attr_count : 0;
    if (acnt > FW_MAX_ATTRS) acnt = FW_MAX_ATTRS;
    awrt_body = (acnt > 0 && doc->clip_attrs) ? (2U + (size_t)acnt * 10U + 4U + tlen) : 0;
    awrt_pad = awrt_body & 1U;
    form_payload = 4U + (8U + tlen + chrs_pad) + (awrt_body > 0 ? (8U + awrt_body + awrt_pad) : 0);
    buf = (uint8_t *)malloc(8U + form_payload);
    if (!buf) return 0;

    memcpy(buf + pos, "FORM", 4); pos += 4;
    fw_write_be32(buf + pos, (uint32_t)form_payload); pos += 4;
    memcpy(buf + pos, "FTXT", 4); pos += 4;

    memcpy(buf + pos, "CHRS", 4); pos += 4;
    fw_write_be32(buf + pos, (uint32_t)tlen); pos += 4;
    memcpy(buf + pos, doc->clip_text, tlen); pos += tlen;
    if (chrs_pad) buf[pos++] = 0;

    if (awrt_body > 0) {
        memcpy(buf + pos, "AWRT", 4); pos += 4;
        fw_write_be32(buf + pos, (uint32_t)awrt_body); pos += 4;
        fw_write_be16(buf + pos, (uint16_t)acnt); pos += 2;
        for (i = 0; i < acnt; i++) {
            const FwTextAttr *a = &doc->clip_attr_defs[i];
            buf[pos++] = a->font_id;
            buf[pos++] = a->size_pt;
            buf[pos++] = a->leading_pt;
            buf[pos++] = a->style_flags;
            buf[pos++] = a->position;
            buf[pos++] = a->width_pct;
            buf[pos++] = a->case_mode;
            buf[pos++] = a->color_idx;
            buf[pos++] = a->oblique_pct;
            buf[pos++] = 0;
        }
        fw_write_be32(buf + pos, (uint32_t)tlen); pos += 4;
        memcpy(buf + pos, doc->clip_attrs, tlen); pos += tlen;
        if (awrt_pad) buf[pos++] = 0;
    }

    *out = buf;
    *out_len = pos;
    return 1;
}

static int insert_ftxt_awrt(FwDocument *doc, const uint8_t *chrs, size_t chrs_len,
                            const uint8_t *awrt, size_t awrt_len)
{
    int acnt, i;
    uint32_t alen;
    size_t off = 2;
    uint8_t remap[FW_MAX_ATTRS];
    const uint8_t *aids;
    size_t n, run_start = 0;

    if (!chrs || !awrt || awrt_len < 6) return 0;
    acnt = (int)fw_read_be16(awrt);
    if (acnt <= 0 || acnt > FW_MAX_ATTRS || 2 + (size_t)acnt * 10 + 4 > awrt_len) return 0;
    for (i = 0; i < FW_MAX_ATTRS; i++) remap[i] = 0;
    for (i = 0; i < acnt; i++) {
        FwTextAttr a;
        memset(&a, 0, sizeof(a));
        a.font_id     = awrt[off + 0] < FW_MAX_FONTS ? awrt[off + 0] : 0;
        a.size_pt     = (awrt[off + 1] >= 6 && awrt[off + 1] <= 96) ? awrt[off + 1] : 12;
        a.leading_pt  = awrt[off + 2];
        a.style_flags = awrt[off + 3];
        a.position    = awrt[off + 4];
        a.width_pct   = awrt[off + 5] ? awrt[off + 5] : 100;
        a.case_mode   = awrt[off + 6];
        a.color_idx   = awrt[off + 7] < FW_COL_COUNT ? awrt[off + 7] : 0;
        a.oblique_pct = awrt[off + 8];
        remap[i] = (uint8_t)fw_attr_intern(&doc->attrs, &a);
        off += 10;
    }
    alen = fw_read_be32(awrt + off);
    off += 4;
    if (off + alen > awrt_len) return 0;
    aids = awrt + off;
    n = chrs_len < (size_t)alen ? chrs_len : (size_t)alen;

    fw_doc_push_undo(doc);
    if (doc->sel_active) fw_doc_delete_selection(doc);
    for (i = 0; (size_t)i <= n; i++) {
        if ((size_t)i == n || chrs[i] == '\n') {
            int rl = (int)((size_t)i - run_start);
            if (rl > 0) {
                uint8_t *ma = (uint8_t *)malloc((size_t)rl);
                FwSection *sec = &doc->secs[doc->active_sec];
                if (ma) {
                    int k;
                    for (k = 0; k < rl; k++) ma[k] = remap[aids[run_start + (size_t)k]];
                    fw_para_insert_bytes(&sec->paras[doc->cur_para], doc->cur_col,
                                         (const char *)(chrs + run_start), ma, rl);
                    free(ma);
                    doc->cur_col += rl;
                }
            }
            if ((size_t)i < n && chrs[i] == '\n') fw_doc_split_para(doc);
            run_start = (size_t)i + 1;
        }
    }
    doc->modified = 1;
    return 1;
}

int fw_clip_copy(FwApp *app)
{
    FwDocument *doc;
    int unit;
    if (!app) return 0;
    doc = &app->doc;
    unit = (int)(app->prefs.clip_unit % 10);

    if (doc->selected_gfx >= 0 && doc->selected_gfx < doc->gfx_count) {
        const FwGraphic *src = &doc->gfx[doc->selected_gfx];
        clip_copy_gfx(&doc->clip_gfx, src);
        doc->has_clip_gfx = 1;
        doc->clip_len = 0;
        if (src->type == FW_GFX_ILBM) {
            uint8_t *iff = NULL;
            size_t ilen = 0;
            if (src->ilbm_raw && src->ilbm_raw_len > 0) {
                if (fw_plat_clip_write(unit, src->ilbm_raw, src->ilbm_raw_len)) {
                    doc->clip_last_hash = fnv1a(src->ilbm_raw, src->ilbm_raw_len);
                }
            } else if (src->argb && fw_ilbm_encode(src->argb, src->img_w, src->img_h, &iff, &ilen)) {
                if (fw_plat_clip_write(unit, iff, ilen)) {
                    doc->clip_last_hash = fnv1a(iff, ilen);
                }
                free(iff);
            }
        }
        return 1;
    }

    if (!doc->sel_active) return 0;
    fw_doc_copy(doc);
    doc->has_clip_gfx = 0;
    {
        uint8_t *iff = NULL;
        size_t ilen = 0;
        if (build_ftxt_rich(doc, &iff, &ilen)) {
            if (fw_plat_clip_write(unit, iff, ilen)) {
                doc->clip_last_hash = fnv1a(iff, ilen);
            }
            free(iff);
        }
    }
    return doc->clip_len > 0;
}

int fw_clip_cut(FwApp *app)
{
    FwDocument *doc;
    if (!app) return 0;
    doc = &app->doc;
    if (doc->selected_gfx >= 0 && doc->selected_gfx < doc->gfx_count) {
        fw_clip_copy(app);
        fw_doc_delete_graphic(doc, doc->selected_gfx);
        app->dirty_render = 1;
        return 1;
    }
    if (!doc->sel_active) return 0;
    fw_clip_copy(app);
    fw_doc_push_undo(doc);
    fw_doc_delete_selection(doc);
    app->layout.dirty = 1;
    app->dirty_render = 1;
    return 1;
}

static int insert_iff_image(FwApp *app, const uint8_t *iff, size_t len)
{
    uint32_t *argb = NULL;
    int w = 0, h = 0;
    FwGraphic g;
    if (!fw_ilbm_decode(iff, len, &argb, &w, &h)) return 0;
    memset(&g, 0, sizeof(g));
    g.type = FW_GFX_ILBM;
    g.page_idx = (int8_t)app->cur_page;
    g.x = app->doc.setup.margin_left + 120;
    g.y = app->doc.setup.margin_top + app->doc.setup.header_h + 120;
    g.w = w * 10; if (g.w > 3200) g.w = 3200;
    g.h = h * 10; if (g.h > 3200) g.h = 3200;
    g.ilbm_raw = (uint8_t *)malloc(len);
    if (g.ilbm_raw) { memcpy(g.ilbm_raw, iff, len); g.ilbm_raw_len = len; }
    g.argb = argb;
    g.img_w = w;
    g.img_h = h;
    fw_doc_add_graphic(&app->doc, &g);
    app->dirty_render = 1;
    return 1;
}

int fw_clip_paste(FwApp *app, int plain_only)
{
    FwDocument *doc;
    uint8_t *iff = NULL;
    size_t ilen = 0;
    int unit;

    if (!app) return 0;
    doc = &app->doc;
    unit = (int)(app->prefs.clip_unit % 10);

    if (fw_plat_clip_read(unit, &iff, &ilen) && iff && ilen >= 12) {
        if (memcmp(iff, "FORM", 4) == 0 &&
            (memcmp(iff + 8, "ILBM", 4) == 0 || memcmp(iff + 8, "PBM ", 4) == 0)) {
            if (!plain_only && insert_iff_image(app, iff, ilen)) {
                free(iff);
                return 1;
            }
            free(iff);
            return 0;
        }
        if (memcmp(iff, "FORM", 4) == 0 && memcmp(iff + 8, "FTXT", 4) == 0) {
            uint32_t form_len = fw_read_be32(iff + 4);
            uint32_t pos = 12;
            const uint8_t *awrt = NULL;
            size_t awrt_len = 0;
            uint8_t *chrs_all = NULL;
            size_t chrs_len = 0;
            if ((size_t)form_len + 8 > ilen) form_len = (uint32_t)(ilen - 8);
            while (pos + 8 <= (size_t)form_len + 8 && pos + 8 <= ilen) {
                uint32_t clen = fw_read_be32(iff + pos + 4);
                if (pos + 8 + clen > ilen) break;
                if (memcmp(iff + pos, "CHRS", 4) == 0 && clen > 0) {
                    uint8_t *nc = (uint8_t *)realloc(chrs_all, chrs_len + clen + 1);
                    if (nc) {
                        chrs_all = nc;
                        memcpy(chrs_all + chrs_len, iff + pos + 8, clen);
                        chrs_len += clen;
                        chrs_all[chrs_len] = '\0';
                    }
                } else if (memcmp(iff + pos, "AWRT", 4) == 0 && clen > 0) {
                    awrt = iff + pos + 8;
                    awrt_len = clen;
                }
                pos += 8 + clen + (clen & 1U);
            }
            if (chrs_all && chrs_len > 0) {
                if (!plain_only && awrt && insert_ftxt_awrt(doc, chrs_all, chrs_len, awrt, awrt_len)) {
                    free(chrs_all); free(iff);
                    app->layout.dirty = 1; app->dirty_render = 1;
                    return 1;
                }
                if (!plain_only && fnv1a(iff, ilen) == doc->clip_last_hash && doc->clip_len > 0) {
                    free(chrs_all); free(iff);
                    fw_doc_paste(doc);
                    app->layout.dirty = 1; app->dirty_render = 1;
                    return 1;
                }
                fw_insert_ansi_text(doc, (const char *)chrs_all, chrs_len, !plain_only);
                free(chrs_all); free(iff);
                app->layout.dirty = 1; app->dirty_render = 1;
                return 1;
            }
            free(chrs_all);
            free(iff);
            return 0;
        }
        free(iff);
    }

    /* Try native AmigaOS DataTypes clipboard picture */
    if (!plain_only) {
        uint32_t *argb = NULL;
        int w = 0, h = 0;
        if (fw_plat_dt_clip_picture(unit, &argb, &w, &h) && argb) {
            uint8_t *enc = NULL;
            size_t elen = 0;
            FwGraphic g;
            memset(&g, 0, sizeof(g));
            fw_ilbm_encode(argb, w, h, &enc, &elen);
            g.type = FW_GFX_ILBM; g.page_idx = (int8_t)app->cur_page;
            g.x = doc->setup.margin_left + 120;
            g.y = doc->setup.margin_top + doc->setup.header_h + 120;
            g.w = w * 10; if (g.w > 3200) g.w = 3200;
            g.h = h * 10; if (g.h > 3200) g.h = 3200;
            g.ilbm_raw = enc; g.ilbm_raw_len = elen;
            g.argb = argb; g.img_w = w; g.img_h = h;
            fw_doc_add_graphic(doc, &g);
            app->dirty_render = 1;
            return 1;
        }
    }

    /* Fallback to internal graphic clipboard */
    if (!plain_only && doc->has_clip_gfx) {
        FwGraphic g;
        memset(&g, 0, sizeof(g));
        clip_copy_gfx(&g, &doc->clip_gfx);
        g.x += 120;
        g.y += 120;
        fw_doc_add_graphic(doc, &g);
        app->dirty_render = 1;
        return 1;
    }

    /* Fallback to internal text clipboard */
    if (doc->clip_text && doc->clip_len > 0) {
        if (plain_only) fw_insert_ansi_text(doc, doc->clip_text, (size_t)doc->clip_len, 0);
        else fw_doc_paste(doc);
        app->layout.dirty = 1;
        app->dirty_render = 1;
        return 1;
    }
    return 0;
}

void fw_clip_clear(FwApp *app)
{
    if (!app) return;
    free(app->doc.clip_text);
    free(app->doc.clip_attrs);
    free(app->doc.clip_attr_defs);
    app->doc.clip_text = NULL;
    app->doc.clip_attrs = NULL;
    app->doc.clip_attr_defs = NULL;
    app->doc.clip_attr_count = 0;
    app->doc.clip_len = 0;
    clip_free_gfx(&app->doc.clip_gfx);
    app->doc.has_clip_gfx = 0;
    app->doc.clip_last_hash = 0;
    fw_plat_clip_clear((int)(app->prefs.clip_unit % 10));
}

int fw_clip_set_text(FwApp *app, const char *txt)
{
    size_t tlen, pad, fp;
    uint8_t *buf;
    int unit;
    if (!app || !txt) return 0;
    unit = (int)(app->prefs.clip_unit % 10);
    tlen = strlen(txt);
    pad = tlen & 1U;
    fp = 4U + 8U + tlen + pad;
    buf = (uint8_t *)malloc(8U + fp);
    if (!buf) return 0;
    memcpy(buf + 0, "FORM", 4);
    fw_write_be32(buf + 4, (uint32_t)fp);
    memcpy(buf + 8, "FTXT", 4);
    memcpy(buf + 12, "CHRS", 4);
    fw_write_be32(buf + 16, (uint32_t)tlen);
    if (tlen > 0) memcpy(buf + 20, txt, tlen);
    if (pad) buf[20 + tlen] = 0;
    fw_plat_clip_write(unit, buf, 8U + fp);
    free(buf);
    free(app->doc.clip_text);
    free(app->doc.clip_attrs);
    free(app->doc.clip_attr_defs);
    app->doc.clip_text = fw_strdup(txt);
    app->doc.clip_attrs = (uint8_t *)calloc(1, tlen + 1);
    app->doc.clip_attr_defs = NULL;
    app->doc.clip_attr_count = 0;
    app->doc.clip_len = (int)tlen;
    app->doc.has_clip_gfx = 0;
    app->doc.clip_last_hash = 0;
    return 1;
}

int fw_clip_get_text(FwApp *app, char *out, size_t cap)
{
    uint8_t *iff = NULL;
    size_t ilen = 0;
    int unit;
    if (!app || !out || cap == 0) return 0;
    out[0] = '\0';
    unit = (int)(app->prefs.clip_unit % 10);
    if (fw_plat_clip_read(unit, &iff, &ilen) && iff && ilen >= 12 &&
        memcmp(iff, "FORM", 4) == 0 && memcmp(iff + 8, "FTXT", 4) == 0) {
        uint32_t pos = 12;
        size_t o = 0;
        while (pos + 8 <= ilen) {
            uint32_t clen = fw_read_be32(iff + pos + 4);
            if (pos + 8 + clen > ilen) break;
            if (memcmp(iff + pos, "CHRS", 4) == 0 && clen > 0) {
                size_t cp = clen < (cap - 1 - o) ? clen : (cap - 1 - o);
                memcpy(out + o, iff + pos + 8, cp);
                o += cp;
                out[o] = '\0';
            }
            pos += 8 + clen + (clen & 1U);
        }
        free(iff);
        return (int)o;
    }
    free(iff);
    if (app->doc.clip_text) {
        fw_strlcpy(out, app->doc.clip_text, cap);
        return (int)strlen(out);
    }
    return 0;
}

int fw_clip_import_file(FwApp *app, const char *path, char *err, size_t errcap)
{
    FILE *fp;
    long sz;
    uint8_t *buf;
    uint32_t *argb = NULL;
    int w = 0, h = 0, unit;
    if (!app || !path) return 0;
    unit = (int)(app->prefs.clip_unit % 10);
    fp = fopen(path, "rb");
    if (!fp) {
        if (err && errcap) snprintf(err, errcap, "Cannot open %s", path);
        return 0;
    }
    fseek(fp, 0, SEEK_END);
    sz = ftell(fp);
    fseek(fp, 0, SEEK_SET);
    if (sz <= 0 || sz > 16 * 1024 * 1024) { fclose(fp); return 0; }
    buf = (uint8_t *)malloc((size_t)sz + 1);
    if (!buf) { fclose(fp); return 0; }
    if (fread(buf, 1, (size_t)sz, fp) != (size_t)sz) { free(buf); fclose(fp); return 0; }
    buf[sz] = '\0';
    fclose(fp);

    if (sz >= 12 && memcmp(buf, "FORM", 4) == 0) {
        int ok = fw_plat_clip_write(unit, buf, (size_t)sz);
        free(buf);
        return ok;
    }
    if (fw_image_decode_mem(buf, (size_t)sz, &argb, &w, &h)) {
        uint8_t *iff = NULL;
        size_t ilen = 0;
        int ok = 0;
        free(buf);
        if (fw_ilbm_encode(argb, w, h, &iff, &ilen)) {
            ok = fw_plat_clip_write(unit, iff, ilen);
            free(iff);
        }
        free(argb);
        return ok;
    }
    {
        int ok = fw_clip_set_text(app, (const char *)buf);
        free(buf);
        return ok;
    }
}

int fw_clip_export_file(FwApp *app, const char *path, char *err, size_t errcap)
{
    uint8_t *iff = NULL;
    size_t ilen = 0;
    FILE *fp;
    int unit;
    if (!app || !path) return 0;
    unit = (int)(app->prefs.clip_unit % 10);
    if (!fw_plat_clip_read(unit, &iff, &ilen) || !iff || ilen == 0) {
        if (err && errcap) snprintf(err, errcap, "Clipboard unit %d is empty", unit);
        free(iff);
        return 0;
    }
    fp = fopen(path, "wb");
    if (!fp) {
        if (err && errcap) snprintf(err, errcap, "Cannot write %s", path);
        free(iff);
        return 0;
    }
    fwrite(iff, 1, ilen, fp);
    fclose(fp);
    free(iff);
    return 1;
}
