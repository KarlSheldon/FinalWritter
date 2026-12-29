#include "fw.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* Clean-room big-endian IFF FORM ILBM decoder (uncompressed & ByteRun1 PackBits,
 * 1..8 bitplanes with CMAP palette or 24-bit planar).
 */
int fw_ilbm_decode(const uint8_t *data, size_t len, uint32_t **out_argb, int *out_w, int *out_h)
{
    uint32_t form_len, pos;
    int w = 0, h = 0, nplanes = 0, masking = 0, comp = 0;
    const uint8_t *cmap = NULL;
    size_t cmap_len = 0;
    const uint8_t *body = NULL;
    size_t body_len = 0;
    size_t row_bytes, plane_stride, needed;
    uint8_t *raw = NULL;
    uint32_t *argb = NULL;
    int y, x, p;

    if (!data || len < 12) return 0;
    if (memcmp(data, "FORM", 4) != 0 || memcmp(data + 8, "ILBM", 4) != 0) return 0;
    form_len = fw_read_be32(data + 4);
    if ((size_t)form_len + 8 > len) form_len = (uint32_t)(len - 8);

    pos = 12;
    while (pos + 8 <= (size_t)form_len + 8 && pos + 8 <= len) {
        const uint8_t *id = data + pos;
        uint32_t clen = fw_read_be32(data + pos + 4);
        const uint8_t *cdata = data + pos + 8;
        if (pos + 8 + clen > len) break;
        if (memcmp(id, "BMHD", 4) == 0 && clen >= 16) {
            w = (int)fw_read_be16(cdata + 0);
            h = (int)fw_read_be16(cdata + 2);
            nplanes = (int)cdata[8];
            masking = (int)cdata[9];
            comp = (int)cdata[10];
        } else if (memcmp(id, "CMAP", 4) == 0) {
            cmap = cdata;
            cmap_len = clen;
        } else if (memcmp(id, "BODY", 4) == 0) {
            body = cdata;
            body_len = clen;
        }
        pos += 8 + clen + (clen & 1U);
    }

    if (w <= 0 || h <= 0 || w > 4096 || h > 4096 || !body || nplanes <= 0 || nplanes > 24) {
        return 0;
    }

    row_bytes = (size_t)(((w + 15) / 16) * 2);
    plane_stride = row_bytes * (size_t)(nplanes + (masking == 1 ? 1 : 0));
    needed = plane_stride * (size_t)h;
    raw = (uint8_t *)calloc(1, needed);
    if (!raw) return 0;

    if (comp == 0) {
        size_t copy_n = body_len < needed ? body_len : needed;
        memcpy(raw, body, copy_n);
    } else if (comp == 1) {
        size_t si = 0, di = 0;
        while (di < needed && si < body_len) {
            int8_t n = (int8_t)body[si++];
            if (n >= 0) {
                size_t cnt = (size_t)n + 1;
                if (si + cnt > body_len) cnt = body_len - si;
                if (di + cnt > needed) cnt = needed - di;
                memcpy(raw + di, body + si, cnt);
                si += cnt;
                di += cnt;
            } else if (n != -128) {
                size_t cnt = (size_t)(1 - (int)n);
                uint8_t val = (si < body_len) ? body[si++] : 0;
                if (di + cnt > needed) cnt = needed - di;
                memset(raw + di, val, cnt);
                di += cnt;
            }
        }
    } else {
        free(raw);
        return 0;
    }

    argb = (uint32_t *)malloc((size_t)w * (size_t)h * sizeof(uint32_t));
    if (!argb) { free(raw); return 0; }

    for (y = 0; y < h; y++) {
        const uint8_t *row_base = raw + (size_t)y * plane_stride;
        for (x = 0; x < w; x++) {
            int byte_idx = x >> 3;
            int bit_mask = 0x80 >> (x & 7);
            if (nplanes == 24) {
                uint32_t r = 0, g = 0, b = 0;
                for (p = 0; p < 8; p++) {
                    if (row_base[(size_t)p * row_bytes + (size_t)byte_idx] & bit_mask) r |= (1U << p);
                    if (row_base[(size_t)(p + 8) * row_bytes + (size_t)byte_idx] & bit_mask) g |= (1U << p);
                    if (row_base[(size_t)(p + 16) * row_bytes + (size_t)byte_idx] & bit_mask) b |= (1U << p);
                }
                argb[(size_t)y * (size_t)w + (size_t)x] = 0xFF000000U | (r << 16) | (g << 8) | b;
            } else {
                uint32_t idx = 0;
                uint32_t r, g, b;
                for (p = 0; p < nplanes; p++) {
                    if (row_base[(size_t)p * row_bytes + (size_t)byte_idx] & bit_mask) {
                        idx |= (1U << p);
                    }
                }
                if (cmap && (size_t)(idx * 3 + 2) < cmap_len) {
                    r = cmap[idx * 3 + 0];
                    g = cmap[idx * 3 + 1];
                    b = cmap[idx * 3 + 2];
                } else {
                    uint32_t denom = (1U << nplanes) - 1U;
                    uint32_t v = denom ? (idx * 255U) / denom : 0;
                    r = g = b = v;
                }
                argb[(size_t)y * (size_t)w + (size_t)x] = 0xFF000000U | (r << 16) | (g << 8) | b;
            }
        }
    }

    free(raw);
    *out_argb = argb;
    *out_w = w;
    *out_h = h;
    return 1;
}

int fw_ilbm_load_file(const char *path, uint8_t **out_raw, size_t *out_raw_len,
                      uint32_t **out_argb, int *out_w, int *out_h)
{
    FILE *fp;
    long sz;
    uint8_t *buf;
    int ok;
    if (!path || !*path) return 0;
    fp = fopen(path, "rb");
    if (!fp) return 0;
    fseek(fp, 0, SEEK_END);
    sz = ftell(fp);
    fseek(fp, 0, SEEK_SET);
    if (sz <= 12 || sz > 16 * 1024 * 1024) { fclose(fp); return 0; }
    buf = (uint8_t *)malloc((size_t)sz);
    if (!buf) { fclose(fp); return 0; }
    if (fread(buf, 1, (size_t)sz, fp) != (size_t)sz) {
        free(buf);
        fclose(fp);
        return 0;
    }
    fclose(fp);
    ok = fw_ilbm_decode(buf, (size_t)sz, out_argb, out_w, out_h);
    if (!ok) {
        free(buf);
        return 0;
    }
    if (out_raw) {
        *out_raw = buf;
        if (out_raw_len) *out_raw_len = (size_t)sz;
    } else {
        free(buf);
    }
    return 1;
}
