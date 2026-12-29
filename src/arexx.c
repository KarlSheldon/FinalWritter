#include "fw.h"

#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* ARexx command processor.
 * Returns ARexx RC values: 0=OK, 5=Warning, 10=Failed, 20=Bad Args, 100=Unknown.
 */
static void trim_inplace(char *s)
{
    int len = (int)strlen(s);
    while (len > 0 && isspace((unsigned char)s[len - 1])) s[--len] = '\0';
    if (len > 0) {
        char *p = s;
        while (*p && isspace((unsigned char)*p)) p++;
        if (p != s) memmove(s, p, strlen(p) + 1);
    }
}

static void strip_quotes(char *s)
{
    size_t n = strlen(s);
    if (n >= 2 && ((s[0] == '"' && s[n - 1] == '"') || (s[0] == '\'' && s[n - 1] == '\''))) {
        memmove(s, s + 1, n - 2);
        s[n - 2] = '\0';
    }
}

int fw_arexx_exec(FwApp *app, const char *cmd_line, char *reply, size_t reply_cap)
{
    char buf[512], cmd[64], arg[448];
    char *sp;
    char err[128] = "";

    if (reply && reply_cap) reply[0] = '\0';
    if (!app || !cmd_line) return 20;
    fw_strlcpy(buf, cmd_line, sizeof(buf));
    trim_inplace(buf);
    if (!buf[0]) return 0;
    if (strncmp(buf, "/*", 2) == 0) return 0;

    sp = strpbrk(buf, " \t");
    if (sp) {
        *sp++ = '\0';
        fw_strlcpy(cmd, buf, sizeof(cmd));
        fw_strlcpy(arg, sp, sizeof(arg));
        trim_inplace(arg);
    } else {
        fw_strlcpy(cmd, buf, sizeof(cmd));
        arg[0] = '\0';
    }

    if (fw_strcasecmp(cmd, "ADDRESS") == 0 || fw_strcasecmp(cmd, "OPTIONS") == 0) {
        return 0;
    }
    if (fw_strcasecmp(cmd, "NEW") == 0) {
        fw_exec_command(app, FW_CMD_NEW);
        return 0;
    }
    if (fw_strcasecmp(cmd, "OPEN") == 0) {
        strip_quotes(arg);
        if (!arg[0]) { fw_exec_command(app, FW_CMD_OPEN); return 0; }
        if (!fw_load_document_auto(&app->doc, arg, err, sizeof(err))) {
            if (reply && reply_cap) fw_strlcpy(reply, err, reply_cap);
            return 10;
        }
        fw_layout_compute(&app->layout, &app->doc);
        app->dirty_render = 1;
        fw_ui_sync_chrome(app);
        return 0;
    }
    if (fw_strcasecmp(cmd, "SAVE") == 0 || fw_strcasecmp(cmd, "SAVEAS") == 0) {
        const char *target = arg;
        strip_quotes(arg);
        if (!target[0]) target = app->doc.filename;
        fw_layout_compute(&app->layout, &app->doc);
        if (!fw_save_document_auto(&app->doc, &app->layout, target, &app->prefs, err, sizeof(err))) {
            if (reply && reply_cap) fw_strlcpy(reply, err, reply_cap);
            return 10;
        }
        return 0;
    }
    if (fw_strcasecmp(cmd, "EXPORTASCII") == 0) {
        strip_quotes(arg);
        if (!arg[0]) return 20;
        return fw_export_ascii(&app->doc, arg, app->prefs.ascii_wrap_cols, err, sizeof(err)) ? 0 : 10;
    }
    if (fw_strcasecmp(cmd, "EXPORTPS") == 0 || fw_strcasecmp(cmd, "PRINT") == 0) {
        strip_quotes(arg);
        if (!arg[0]) { fw_exec_command(app, FW_CMD_PRINT); return 0; }
        fw_layout_compute(&app->layout, &app->doc);
        return fw_export_ps(&app->doc, &app->layout, arg, err, sizeof(err)) ? 0 : 10;
    }
    if (fw_strcasecmp(cmd, "EXPORTPDF") == 0) {
        strip_quotes(arg);
        if (!arg[0]) return 20;
        fw_layout_compute(&app->layout, &app->doc);
        return fw_export_pdf(&app->doc, &app->layout, arg, err, sizeof(err)) ? 0 : 10;
    }
    if (fw_strcasecmp(cmd, "EXPORTDOCX") == 0 || fw_strcasecmp(cmd, "SAVEDOCX") == 0) {
        strip_quotes(arg);
        if (!arg[0]) return 20;
        return fw_export_docx(&app->doc, arg, err, sizeof(err)) ? 0 : 10;
    }
    if (fw_strcasecmp(cmd, "EXPORTRTF") == 0 || fw_strcasecmp(cmd, "SAVERTF") == 0) {
        strip_quotes(arg);
        if (!arg[0]) return 20;
        return fw_export_rtf(&app->doc, arg, err, sizeof(err)) ? 0 : 10;
    }
    if (fw_strcasecmp(cmd, "EXPORTODT") == 0 || fw_strcasecmp(cmd, "SAVEODT") == 0) {
        strip_quotes(arg);
        if (!arg[0]) return 20;
        return fw_export_odt(&app->doc, arg, err, sizeof(err)) ? 0 : 10;
    }
    if (fw_strcasecmp(cmd, "EXPORTHTML") == 0 || fw_strcasecmp(cmd, "SAVEHTML") == 0) {
        strip_quotes(arg);
        if (!arg[0]) return 20;
        return fw_export_html(&app->doc, arg, err, sizeof(err)) ? 0 : 10;
    }
    if (fw_strcasecmp(cmd, "EXPORTMD") == 0 || fw_strcasecmp(cmd, "SAVEMD") == 0) {
        strip_quotes(arg);
        if (!arg[0]) return 20;
        return fw_export_markdown(&app->doc, arg, err, sizeof(err)) ? 0 : 10;
    }
    if (fw_strcasecmp(cmd, "EXPORTGUIDE") == 0 || fw_strcasecmp(cmd, "SAVEGUIDE") == 0) {
        strip_quotes(arg);
        if (!arg[0]) return 20;
        return fw_export_amigaguide(&app->doc, arg, err, sizeof(err)) ? 0 : 10;
    }
    if (fw_strcasecmp(cmd, "EXPORTCSV") == 0) {
        strip_quotes(arg);
        if (!arg[0]) return 20;
        return fw_export_csv(&app->doc, arg, err, sizeof(err)) ? 0 : 10;
    }
    if (fw_strcasecmp(cmd, "IMPORT") == 0) {
        strip_quotes(arg);
        if (!arg[0]) return 20;
        if (!fw_import_any_file(app, arg, 1, err, sizeof(err))) {
            if (reply && reply_cap) fw_strlcpy(reply, err, reply_cap);
            return 10;
        }
        fw_layout_compute(&app->layout, &app->doc);
        fw_ui_sync_chrome(app);
        return 0;
    }
    if (fw_strcasecmp(cmd, "IMPORTTEXT") == 0) {
        strip_quotes(arg);
        if (!arg[0]) return 20;
        if (!fw_import_text_at_cursor(&app->doc, arg, err, sizeof(err))) {
            if (reply && reply_cap) fw_strlcpy(reply, err, reply_cap);
            return 10;
        }
        fw_layout_compute(&app->layout, &app->doc);
        app->dirty_render = 1;
        return 0;
    }
    if (fw_strcasecmp(cmd, "IMPORTGFX") == 0) {
        strip_quotes(arg);
        if (!arg[0]) return 20;
        if (!fw_import_graphic_file(app, arg, err, sizeof(err))) {
            if (reply && reply_cap) fw_strlcpy(reply, err, reply_cap);
            return 10;
        }
        return 0;
    }
    if (fw_strcasecmp(cmd, "IMPORTTABLE") == 0) {
        strip_quotes(arg);
        if (!arg[0]) return 20;
        if (!fw_import_table_file(&app->doc, arg, err, sizeof(err))) {
            if (reply && reply_cap) fw_strlcpy(reply, err, reply_cap);
            return 10;
        }
        fw_layout_compute(&app->layout, &app->doc);
        app->dirty_render = 1;
        return 0;
    }
    if (fw_strcasecmp(cmd, "TYPE") == 0) {
        strip_quotes(arg);
        fw_doc_insert_text(&app->doc, arg);
        fw_layout_compute(&app->layout, &app->doc);
        app->dirty_render = 1;
        return 0;
    }
    if (fw_strcasecmp(cmd, "NEWLINE") == 0) {
        fw_doc_split_para(&app->doc);
        fw_layout_compute(&app->layout, &app->doc);
        app->dirty_render = 1;
        return 0;
    }
    if (fw_strcasecmp(cmd, "DELETE") == 0) { fw_doc_delete_char(&app->doc); app->layout.dirty = 1; return 0; }
    if (fw_strcasecmp(cmd, "CUT") == 0) { fw_exec_command(app, FW_CMD_CUT); return 0; }
    if (fw_strcasecmp(cmd, "COPY") == 0) { fw_exec_command(app, FW_CMD_COPY); return 0; }
    if (fw_strcasecmp(cmd, "PASTE") == 0) { fw_exec_command(app, FW_CMD_PASTE); return 0; }
    if (fw_strcasecmp(cmd, "PASTEPLAIN") == 0) { fw_exec_command(app, FW_CMD_PASTE_PLAIN); return 0; }
    if (fw_strcasecmp(cmd, "CLIPUNIT") == 0) {
        int u = atoi(arg);
        if (u < 0 || u > 9) return 20;
        app->prefs.clip_unit = (uint8_t)u;
        if (reply && reply_cap) snprintf(reply, reply_cap, "UNIT %d", u);
        return 0;
    }
    if (fw_strcasecmp(cmd, "CLIPCOPYTEXT") == 0) {
        strip_quotes(arg);
        return fw_clip_set_text(app, arg) ? 0 : 10;
    }
    if (fw_strcasecmp(cmd, "CLIPGETTEXT") == 0) {
        if (reply && reply_cap) fw_clip_get_text(app, reply, reply_cap);
        return 0;
    }
    if (fw_strcasecmp(cmd, "CLIPIMPORT") == 0) {
        strip_quotes(arg);
        if (!arg[0]) return 20;
        if (!fw_clip_import_file(app, arg, err, sizeof(err))) {
            if (reply && reply_cap) fw_strlcpy(reply, err, reply_cap);
            return 10;
        }
        return 0;
    }
    if (fw_strcasecmp(cmd, "CLIPEXPORT") == 0) {
        strip_quotes(arg);
        if (!arg[0]) return 20;
        if (!fw_clip_export_file(app, arg, err, sizeof(err))) {
            if (reply && reply_cap) fw_strlcpy(reply, err, reply_cap);
            return 10;
        }
        return 0;
    }
    if (fw_strcasecmp(cmd, "CLIPCLEAR") == 0) { fw_exec_command(app, FW_CMD_CLIP_CLEAR); return 0; }
    if (fw_strcasecmp(cmd, "COPYAPPEND") == 0) { return fw_clip_copy_append(app) ? 0 : 5; }
    if (fw_strcasecmp(cmd, "CUTAPPEND") == 0) { return fw_clip_cut_append(app) ? 0 : 5; }
    if (fw_strcasecmp(cmd, "PASTESTYLE") == 0) { return fw_clip_paste_style(app) ? 0 : 5; }
    if (fw_strcasecmp(cmd, "PASTETABLE") == 0) { return fw_clip_paste_table(app) ? 0 : 5; }
    if (fw_strcasecmp(cmd, "PASTESMART") == 0) { return fw_clip_paste_smart(app) ? 0 : 5; }
    if (fw_strcasecmp(cmd, "COPYAS") == 0) {
        int mode = -1;
        strip_quotes(arg);
        if (fw_strcasecmp(arg, "PLAIN") == 0 || fw_strcasecmp(arg, "TXT") == 0) mode = FW_COPY_AS_PLAIN;
        else if (fw_strcasecmp(arg, "HTML") == 0) mode = FW_COPY_AS_HTML;
        else if (fw_strcasecmp(arg, "MD") == 0 || fw_strcasecmp(arg, "MARKDOWN") == 0) mode = FW_COPY_AS_MD;
        else if (fw_strcasecmp(arg, "RTF") == 0) mode = FW_COPY_AS_RTF;
        else return 20;
        return fw_clip_copy_as(app, mode) ? 0 : 5;
    }
    if (fw_strcasecmp(cmd, "CLIPINFO") == 0) {
        int u = arg[0] ? atoi(arg) : (int)(app->prefs.clip_unit % 10);
        if (u < 0 || u > 9) return 20;
        if (reply && reply_cap) fw_clip_unit_summary(u, reply, reply_cap);
        return 0;
    }
    if (fw_strcasecmp(cmd, "CLIPHIST") == 0) {
        if (reply && reply_cap) {
            snprintf(reply, reply_cap, "HIST %d", app->clip_hist_count);
            if (app->clip_hist_count > 0) {
                char extra[80];
                snprintf(extra, sizeof(extra), " [%s%s] %.32s",
                         app->clip_hist[0].pinned ? "P:" : "",
                         fw_clip_kind_tag(app->clip_hist[0].kind),
                         app->clip_hist[0].preview);
                if (strlen(reply) + strlen(extra) < reply_cap) strcat(reply, extra);
            }
        }
        return 0;
    }
    if (fw_strcasecmp(cmd, "CLIPPASTEHIST") == 0) {
        int idx = -1, plain = 0;
        char opt[16] = "";
        if (sscanf(arg, "%d %15s", &idx, opt) < 1 || idx < 0) return 20;
        if (opt[0] && fw_strcasecmp(opt, "PLAIN") == 0) plain = 1;
        return fw_clip_hist_paste(app, idx, plain) ? 0 : 10;
    }
    if (fw_strcasecmp(cmd, "CLIPPIN") == 0) {
        if (!arg[0]) return 20;
        return fw_clip_hist_toggle_pin(app, atoi(arg)) ? 0 : 10;
    }
    if (fw_strcasecmp(cmd, "CLIPDELHIST") == 0) {
        if (!arg[0]) return 20;
        return fw_clip_hist_delete(app, atoi(arg)) ? 0 : 10;
    }
    if (fw_strcasecmp(cmd, "CLIPCLEARHIST") == 0) {
        strip_quotes(arg);
        fw_clip_hist_clear(app, fw_strcasecmp(arg, "ALL") == 0 ? 0 : 1);
        return 0;
    }
    if (fw_strcasecmp(cmd, "COPYUNIT") == 0) {
        int u = atoi(arg);
        if (!arg[0] || u < 0 || u > 9) return 20;
        return fw_clip_copy_unit(app, u) ? 0 : 5;
    }
    if (fw_strcasecmp(cmd, "PASTEUNIT") == 0) {
        int u = -1, plain = 0;
        char opt[16] = "";
        if (sscanf(arg, "%d %15s", &u, opt) < 1 || u < 0 || u > 9) return 20;
        if (opt[0] && fw_strcasecmp(opt, "PLAIN") == 0) plain = 1;
        return fw_clip_paste_unit(app, u, plain) ? 0 : 5;
    }
    if (fw_strcasecmp(cmd, "CLIPMANAGER") == 0) {
        fw_exec_command(app, FW_CMD_CLIP_MANAGER);
        return 0;
    }
    if (fw_strcasecmp(cmd, "SELECTALL") == 0) { fw_exec_command(app, FW_CMD_SELECT_ALL); return 0; }
    if (fw_strcasecmp(cmd, "INSERTDATE") == 0) { fw_exec_command(app, FW_CMD_INSERT_DATE); return 0; }
    if (fw_strcasecmp(cmd, "INSERTTIME") == 0) { fw_exec_command(app, FW_CMD_INSERT_TIME); return 0; }
    if (fw_strcasecmp(cmd, "INSERTPAGEBREAK") == 0) { fw_exec_command(app, FW_CMD_INSERT_PB); return 0; }
    if (fw_strcasecmp(cmd, "OPENFONT") == 0) {
        int fid;
        strip_quotes(arg);
        if (!arg[0]) return 20;
        fid = fw_fonts_open_file(arg);
        if (fid < 0) {
            if (reply && reply_cap) snprintf(reply, reply_cap, "Cannot open font: %s", arg);
            return 10;
        }
        if (reply && reply_cap) snprintf(reply, reply_cap, "FONT %d %s", fid, fw_fonts_name(fid));
        app->dirty_render = 1;
        return 0;
    }
    if (fw_strcasecmp(cmd, "WBFONT") == 0) {
        char fname[96] = "";
        int sz = 0, fid;
        const char *p = arg;
        size_t i = 0;
        while (*p && isspace((unsigned char)*p)) p++;
        if (*p == '"') {
            p++;
            while (*p && *p != '"' && i < sizeof(fname) - 1) fname[i++] = *p++;
            if (*p == '"') p++;
        } else {
            while (*p && !isspace((unsigned char)*p) && i < sizeof(fname) - 1) fname[i++] = *p++;
        }
        fname[i] = '\0';
        while (*p && isspace((unsigned char)*p)) p++;
        if (*p) sz = atoi(p);
        if (!fname[0]) return 20;
        fid = fw_fonts_open_amiga(fname, sz);
        if (fid < 0) {
            if (reply && reply_cap) snprintf(reply, reply_cap, "Cannot open Workbench font: %s", fname);
            return 10;
        }
        {
            FwTextAttr a;
            uint32_t mask = FW_AMASK_FONT;
            memset(&a, 0, sizeof(a));
            a.font_id = (uint8_t)fid;
            if (sz >= 6 && sz <= 96) {
                a.size_pt = (uint8_t)sz;
                mask |= FW_AMASK_SIZE;
            }
            fw_doc_apply_attr_to_sel(&app->doc, &a, (int)mask);
            fw_layout_compute(&app->layout, &app->doc);
            app->dirty_render = 1;
        }
        if (reply && reply_cap) snprintf(reply, reply_cap, "WBFONT %d %s", fid, fw_fonts_name(fid));
        return 0;
    }
    if (fw_strcasecmp(cmd, "FONT") == 0) {
        int fid = -1;
        strip_quotes(arg);
        if (fw_strcasecmp(arg, "SoftSerif") == 0 || fw_strcasecmp(arg, "Serif") == 0) fid = FW_FONT_SOFTSERIF;
        else if (fw_strcasecmp(arg, "SoftSans") == 0 || fw_strcasecmp(arg, "Sans") == 0) fid = FW_FONT_SOFTSANS;
        else if (fw_strcasecmp(arg, "Topaz") == 0) fid = FW_FONT_TOPAZ;
        else if (fw_strcasecmp(arg, "Courier") == 0) fid = FW_FONT_COURIER;
        else fid = fw_fonts_find_by_name(arg);
        if (fid < 0) return 20;
        {
            FwTextAttr a;
            memset(&a, 0, sizeof(a));
            a.font_id = (uint8_t)fid;
            fw_doc_apply_attr_to_sel(&app->doc, &a, FW_AMASK_FONT);
            fw_layout_compute(&app->layout, &app->doc);
            app->dirty_render = 1;
        }
        return 0;
    }
    if (fw_strcasecmp(cmd, "FONTSIZE") == 0) {
        int pt = atoi(arg);
        FwTextAttr a;
        if (pt < 6 || pt > 96) return 20;
        memset(&a, 0, sizeof(a));
        a.size_pt = (uint8_t)pt;
        fw_doc_apply_attr_to_sel(&app->doc, &a, FW_AMASK_SIZE);
        fw_layout_compute(&app->layout, &app->doc);
        app->dirty_render = 1;
        return 0;
    }
    if (fw_strcasecmp(cmd, "STYLE") == 0) {
        if (fw_strcasecmp(arg, "BOLD") == 0) fw_exec_command(app, FW_CMD_STYLE_BOLD);
        else if (fw_strcasecmp(arg, "ITALIC") == 0) fw_exec_command(app, FW_CMD_STYLE_ITALIC);
        else if (fw_strcasecmp(arg, "UNDERLINE") == 0) fw_exec_command(app, FW_CMD_STYLE_UNDER);
        else if (fw_strcasecmp(arg, "NORMAL") == 0) fw_exec_command(app, FW_CMD_STYLE_NORMAL);
        else return 20;
        return 0;
    }
    if (fw_strcasecmp(cmd, "ALIGN") == 0) {
        if (fw_strcasecmp(arg, "LEFT") == 0) fw_exec_command(app, FW_CMD_ALIGN_LEFT);
        else if (fw_strcasecmp(arg, "CENTER") == 0) fw_exec_command(app, FW_CMD_ALIGN_CENTER);
        else if (fw_strcasecmp(arg, "RIGHT") == 0) fw_exec_command(app, FW_CMD_ALIGN_RIGHT);
        else if (fw_strcasecmp(arg, "FULL") == 0) fw_exec_command(app, FW_CMD_ALIGN_FULL);
        else return 20;
        return 0;
    }
    if (fw_strcasecmp(cmd, "SPACING") == 0) {
        if (fw_strcasecmp(arg, "1") == 0 || fw_strcasecmp(arg, "SINGLE") == 0) fw_exec_command(app, FW_CMD_SPACE_SINGLE);
        else if (fw_strcasecmp(arg, "1.5") == 0) fw_exec_command(app, FW_CMD_SPACE_15);
        else if (fw_strcasecmp(arg, "2") == 0 || fw_strcasecmp(arg, "DOUBLE") == 0) fw_exec_command(app, FW_CMD_SPACE_DOUBLE);
        else return 20;
        return 0;
    }
    if (fw_strcasecmp(cmd, "APPLYSTYLE") == 0) {
        int i;
        strip_quotes(arg);
        for (i = 0; i < app->doc.style_count; i++) {
            if (fw_strcasecmp(app->doc.styles[i].name, arg) == 0) {
                fw_doc_apply_style(&app->doc, i);
                fw_layout_compute(&app->layout, &app->doc);
                app->dirty_render = 1;
                return 0;
            }
        }
        return 10;
    }
    if (fw_strcasecmp(cmd, "FIND") == 0) {
        int p, c;
        strip_quotes(arg);
        if (!arg[0]) return 20;
        if (fw_doc_find(&app->doc, arg, app->doc.cur_para, app->doc.cur_col, 0, &p, &c)) {
            app->doc.sel_active = 1;
            app->doc.sel_para = p; app->doc.sel_col = c;
            app->doc.cur_para = p; app->doc.cur_col = c + (int)strlen(arg);
            if (reply && reply_cap) snprintf(reply, reply_cap, "FOUND %d:%d", p, c);
            return 0;
        }
        return 5;
    }
    if (fw_strcasecmp(cmd, "REPLACE") == 0) {
        /* Format: REPLACE "old" "new" */
        char s1[128] = "", s2[128] = "";
        const char *p = arg;
        int i = 0, cnt;
        if (*p == '"') {
            p++;
            while (*p && *p != '"' && i < 127) s1[i++] = *p++;
            if (*p == '"') p++;
        } else {
            while (*p && !isspace((unsigned char)*p) && i < 127) s1[i++] = *p++;
        }
        s1[i] = '\0';
        while (*p && isspace((unsigned char)*p)) p++;
        i = 0;
        if (*p == '"') {
            p++;
            while (*p && *p != '"' && i < 127) s2[i++] = *p++;
        } else {
            while (*p && !isspace((unsigned char)*p) && i < 127) s2[i++] = *p++;
        }
        s2[i] = '\0';
        if (!s1[0]) return 20;
        cnt = fw_doc_replace_all(&app->doc, s1, s2, 0);
        fw_layout_compute(&app->layout, &app->doc);
        app->dirty_render = 1;
        if (reply && reply_cap) snprintf(reply, reply_cap, "REPLACED %d", cnt);
        return cnt > 0 ? 0 : 5;
    }
    if (fw_strcasecmp(cmd, "SORT") == 0) {
        fw_doc_sort_paras(&app->doc, fw_strcasecmp(arg, "DESC") == 0);
        fw_layout_compute(&app->layout, &app->doc);
        app->dirty_render = 1;
        return 0;
    }
    if (fw_strcasecmp(cmd, "GOTOPAGE") == 0) {
        int pg = atoi(arg);
        if (pg < 1) pg = 1;
        if (pg > app->layout.page_count) pg = app->layout.page_count;
        app->cur_page = pg - 1;
        app->dirty_render = 1;
        return 0;
    }
    if (fw_strcasecmp(cmd, "VIEW") == 0) {
        if (fw_strcasecmp(arg, "FITWIDTH") == 0 || fw_strcasecmp(arg, "FIT-WIDTH") == 0) {
            app->fit_mode = FW_FIT_WIDTH;
            app->dirty_render = 1;
            return 0;
        }
        if (fw_strcasecmp(arg, "FITPAGE") == 0 || fw_strcasecmp(arg, "FIT-PAGE") == 0) {
            app->fit_mode = FW_FIT_PAGE;
            app->dirty_render = 1;
            return 0;
        }
        {
            int z = atoi(arg);
            if (z < 25 || z > 400) return 20;
            app->fit_mode = FW_FIT_NONE;
            app->zoom_pct = z;
            app->dirty_render = 1;
            return 0;
        }
    }
    if (fw_strcasecmp(cmd, "DPI") == 0) {
        int dx = 0, dy = 0;
        int parsed = sscanf(arg, "%d %d", &dx, &dy);
        if (parsed < 1 || dx < 36 || dx > 288) return 20;
        if (parsed < 2 || dy < 36 || dy > 288) dy = dx;
        app->prefs.screen_dpi_x = dx;
        app->prefs.screen_dpi_y = dy;
        app->dirty_render = 1;
        return 0;
    }
    if (fw_strcasecmp(cmd, "TOOLBAR") == 0) {
        char which[32] = "", mode[32] = "";
        int parsed = sscanf(arg, "%31s %31s", which, mode);
        int set_val = -1; /* -1=toggle, 0=off, 1=on */
        if (parsed < 2) return 20;
        if (fw_strcasecmp(which, "TABBED") == 0) {
            if (fw_strcasecmp(mode, "ON") == 0 || fw_strcasecmp(mode, "SHOW") == 0 || strcmp(mode, "1") == 0)
                app->prefs.tabbed_toolbars = 1;
            else if (fw_strcasecmp(mode, "OFF") == 0 || fw_strcasecmp(mode, "HIDE") == 0 || strcmp(mode, "0") == 0)
                app->prefs.tabbed_toolbars = 0;
            else if (fw_strcasecmp(mode, "TOGGLE") == 0)
                app->prefs.tabbed_toolbars = !app->prefs.tabbed_toolbars;
            else return 20;
            app->dirty_render = 1;
            fw_ui_sync_chrome(app);
            return 0;
        }
        if (fw_strcasecmp(which, "TAB") == 0) {
            if (fw_strcasecmp(mode, "ACTION") == 0) fw_exec_command(app, FW_CMD_TB_TAB_ACTION);
            else if (fw_strcasecmp(mode, "FORMAT") == 0) fw_exec_command(app, FW_CMD_TB_TAB_FORMAT);
            else if (fw_strcasecmp(mode, "DRAW") == 0 || fw_strcasecmp(mode, "DRAWING") == 0) fw_exec_command(app, FW_CMD_TB_TAB_DRAW);
            else return 20;
            return 0;
        }
        if (fw_strcasecmp(mode, "ON") == 0 || fw_strcasecmp(mode, "SHOW") == 0 || strcmp(mode, "1") == 0) set_val = 1;
        else if (fw_strcasecmp(mode, "OFF") == 0 || fw_strcasecmp(mode, "HIDE") == 0 || strcmp(mode, "0") == 0) set_val = 0;
        else if (fw_strcasecmp(mode, "TOGGLE") == 0) set_val = -1;
        else return 20;
        if (fw_strcasecmp(which, "ACTION") == 0) {
            app->prefs.show_tb_action = (uint8_t)(set_val < 0 ? !app->prefs.show_tb_action : set_val);
        } else if (fw_strcasecmp(which, "FORMAT") == 0) {
            app->prefs.show_tb_format = (uint8_t)(set_val < 0 ? !app->prefs.show_tb_format : set_val);
        } else if (fw_strcasecmp(which, "DRAW") == 0 || fw_strcasecmp(which, "DRAWING") == 0) {
            app->prefs.show_tb_draw = (uint8_t)(set_val < 0 ? !app->prefs.show_tb_draw : set_val);
        } else if (fw_strcasecmp(which, "ALL") == 0) {
            uint8_t v = (uint8_t)(set_val < 0 ? !(app->prefs.show_tb_action && app->prefs.show_tb_format && app->prefs.show_tb_draw) : set_val);
            app->prefs.show_tb_action = v;
            app->prefs.show_tb_format = v;
            app->prefs.show_tb_draw = v;
        } else {
            return 20;
        }
        app->dirty_render = 1;
        fw_ui_sync_chrome(app);
        return 0;
    }
    if (fw_strcasecmp(cmd, "STATISTICS") == 0 || fw_strcasecmp(cmd, "STATS") == 0) {
        FwDocStats st;
        fw_layout_compute(&app->layout, &app->doc);
        fw_doc_compute_stats(&app->doc, &app->layout, &st);
        if (reply && reply_cap) {
            snprintf(reply, reply_cap, "Pages=%d Paras=%d Lines=%d Words=%d Chars=%d Graphics=%d",
                     st.pages, st.paragraphs, st.lines, st.words, st.chars_with_spaces, st.graphics);
        }
        return 0;
    }
    if (fw_strcasecmp(cmd, "SPELLCHECK") == 0) {
        int p, c, l;
        char w[64];
        if (!app->dict.loaded) fw_spell_load_default(&app->dict);
        if (fw_spell_find_next(&app->dict, &app->doc, 0, 0, &p, &c, &l, w, sizeof(w))) {
            if (reply && reply_cap) snprintf(reply, reply_cap, "MISS %s %d:%d", w, p, c);
            return 5;
        }
        if (reply && reply_cap) fw_strlcpy(reply, "OK", reply_cap);
        return 0;
    }
    if (fw_strcasecmp(cmd, "LIVESPELL") == 0) {
        if (fw_strcasecmp(arg, "ON") == 0 || strcmp(arg, "1") == 0) {
            app->prefs.live_spell = 1;
            app->spell_marks_active = 0;
        } else if (fw_strcasecmp(arg, "OFF") == 0 || strcmp(arg, "0") == 0) {
            app->prefs.live_spell = 0;
            app->spell_marks_active = 0;
        } else if (fw_strcasecmp(arg, "TOGGLE") == 0 || !arg[0]) {
            fw_exec_command(app, FW_CMD_TOGGLE_LIVE_SPELL);
            if (reply && reply_cap) snprintf(reply, reply_cap, "%s", app->prefs.live_spell ? "ON" : "OFF");
            return 0;
        } else {
            return 20;
        }
        app->dirty_render = 1;
        fw_ui_sync_chrome(app);
        if (reply && reply_cap) snprintf(reply, reply_cap, "%s", app->prefs.live_spell ? "ON" : "OFF");
        return 0;
    }
    if (fw_strcasecmp(cmd, "CHECKINLINE") == 0) {
        int cnt;
        fw_exec_command(app, FW_CMD_SPELL_CHECK_NOW);
        cnt = fw_spell_count_errors(&app->dict, &app->doc);
        if (reply && reply_cap) snprintf(reply, reply_cap, "ISSUES %d", cnt);
        return cnt > 0 ? 5 : 0;
    }
    if (fw_strcasecmp(cmd, "CLEARSPELL") == 0) {
        fw_exec_command(app, FW_CMD_SPELL_CLEAR_MARKS);
        if (reply && reply_cap) fw_strlcpy(reply, "OK", reply_cap);
        return 0;
    }
    if (fw_strcasecmp(cmd, "QUIT") == 0) {
        app->running = 0;
        return 0;
    }

    if (reply && reply_cap) snprintf(reply, reply_cap, "Unknown ARexx command: %s", cmd);
    return 100;
}

int fw_arexx_run_script(FwApp *app, const char *path, char *summary, size_t summary_cap)
{
    FILE *fp = fopen(path, "r");
    char line[512];
    int ran = 0, last_rc = 0;
    if (!fp) {
        if (summary && summary_cap) snprintf(summary, summary_cap, "Cannot open script %s", path);
        return 10;
    }
    while (fgets(line, sizeof(line), fp)) {
        char rep[160];
        trim_inplace(line);
        if (!line[0] || strncmp(line, "/*", 2) == 0) continue;
        last_rc = fw_arexx_exec(app, line, rep, sizeof(rep));
        ran++;
        if (last_rc >= 10) {
            fclose(fp);
            if (summary && summary_cap) snprintf(summary, summary_cap, "Script error RC=%d: %s", last_rc, rep);
            return last_rc;
        }
    }
    fclose(fp);
    if (summary && summary_cap) snprintf(summary, summary_cap, "ARexx ran %d cmd(s), RC=%d", ran, last_rc);
    return last_rc;
}
