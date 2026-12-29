#include "fw.h"

#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void test_doc_editing_and_undo(void)
{
    FwDocument doc;
    FwTextAttr a;
    int p0, c0, p1, c1;
    fw_doc_init(&doc);
    fw_doc_insert_text(&doc, "Hello Amiga 68060 world!");
    assert(doc.secs[FW_SEC_BODY].count == 1);
    assert(doc.secs[FW_SEC_BODY].paras[0].len == 24);

    /* Appendix A cursor moves */
    fw_doc_move_cursor(&doc, FW_MOVE_DOC_START, 0);
    assert(doc.cur_para == 0 && doc.cur_col == 0);
    fw_doc_move_cursor(&doc, FW_MOVE_WORD_RIGHT, 1);
    assert(fw_doc_get_sel(&doc, &p0, &c0, &p1, &c1));
    assert(p0 == 0 && c0 == 0 && c1 >= 5);

    /* Bold toggle on selection */
    memset(&a, 0, sizeof(a));
    a.style_flags = FW_STYLE_BOLD;
    fw_doc_apply_attr_to_sel(&doc, &a, FW_AMASK_STYLE | FW_AMASK_TOGGLE);
    assert(doc.attrs.items[doc.secs[FW_SEC_BODY].paras[0].attr_ids[0]].style_flags & FW_STYLE_BOLD);

    /* Cut & Paste */
    fw_doc_cut(&doc);
    assert(doc.clip_len >= 5);
    fw_doc_move_cursor(&doc, FW_MOVE_DOC_END, 0);
    fw_doc_paste(&doc);
    assert(doc.secs[FW_SEC_BODY].paras[0].len == 24);

    /* Undo & Split para inheriting ruler */
    doc.secs[FW_SEC_BODY].paras[0].fmt.align = FW_ALIGN_CENTER;
    fw_doc_split_para(&doc);
    assert(doc.secs[FW_SEC_BODY].count == 2);
    assert(doc.secs[FW_SEC_BODY].paras[1].fmt.align == FW_ALIGN_CENTER);
    assert(fw_doc_undo(&doc));
    assert(doc.secs[FW_SEC_BODY].count == 1);

    /* Sort */
    fw_doc_clear(&doc);
    fw_doc_insert_text(&doc, "Zebra\nApple\nMango");
    fw_doc_sort_paras(&doc, 0);
    assert(strcmp(doc.secs[FW_SEC_BODY].paras[0].text, "Apple") == 0);
    assert(strcmp(doc.secs[FW_SEC_BODY].paras[2].text, "Zebra") == 0);

    /* Outline promote/demote */
    fw_doc_outline_step(&doc, 2);
    assert(doc.secs[FW_SEC_BODY].paras[0].fmt.outline_level == 2);
    fw_doc_outline_step(&doc, -1);
    assert(doc.secs[FW_SEC_BODY].paras[0].fmt.outline_level == 1);

    fw_doc_free(&doc);
    printf("PASS: document editing, selection, undo, Appendix A nav, sort, outline\n");
}

static void test_layout_and_pagination(void)
{
    FwDocument doc;
    FwLayout lay;
    int pg = 0, line_no = 0, p = 0, c = 0;
    int32_t cx = 0, cy = 0, ch = 0;
    int i;

    fw_doc_init(&doc);
    fw_layout_init(&lay);
    doc.setup.columns = 2;
    for (i = 0; i < 6; i++) {
        fw_doc_insert_text(&doc, "AiWiter performs proportional word wrapping with full justification and soft hyphenation across snaking columns. ");
    }
    doc.secs[FW_SEC_BODY].paras[0].fmt.align = FW_ALIGN_FULL;
    doc.secs[FW_SEC_BODY].paras[0].fmt.hyphen_on = 1;
    doc.secs[FW_SEC_BODY].paras[0].fmt.tab_count = 1;
    doc.secs[FW_SEC_BODY].paras[0].fmt.tabs[0].pos_dp = 1440;
    doc.secs[FW_SEC_BODY].paras[0].fmt.tabs[0].align = FW_TAB_DECIMAL;
    fw_doc_split_para(&doc);
    doc.secs[FW_SEC_BODY].paras[1].fmt.page_break_before = 1;
    fw_doc_insert_text(&doc, "Page two content.");
    fw_layout_compute(&lay, &doc);
    assert(lay.line_count >= 5);
    assert(lay.page_count >= 1);
    assert(fw_layout_pos_to_point(&lay, &doc, FW_SEC_BODY, 0, 10, &pg, &cx, &cy, &ch, &line_no));
    assert(fw_layout_point_to_pos(&lay, &doc, FW_SEC_BODY, pg, cx + 10, cy + 20, &p, &c));
    assert(p == 0);
    fw_layout_free(&lay);
    fw_doc_free(&doc);
    printf("PASS: proportional layout, columns, justification, page breaks, hit-testing\n");
}

static void test_ilbm_and_formats(void)
{
    FwDocument doc, doc2;
    FwLayout lay;
    uint8_t *raw = NULL;
    size_t rlen = 0;
    uint32_t *argb = NULL;
    int w = 0, h = 0, recs = 0;
    char err[128] = "";
    FILE *fp;
    char hdr[64] = "";

    /* Decode generated Sailboat.iff & AmigaCheck.iff */
    assert(fw_ilbm_load_file("support/ClipArt/Sailboat.iff", &raw, &rlen, &argb, &w, &h));
    assert(w == 160 && h == 140 && argb != NULL);
    free(raw); free(argb);
    assert(fw_ilbm_load_file("support/ClipArt/AmigaCheck.iff", NULL, NULL, &argb, &w, &h));
    assert(w == 88 && h == 88 && argb != NULL);
    free(argb);

    /* Load Welcome.fw SWRT & round-trip */
    fw_doc_init(&doc);
    fw_doc_init(&doc2);
    fw_layout_init(&lay);
    assert(fw_load_swrt(&doc, "support/Documents/Welcome.fw", err, sizeof(err)));
    assert(doc.gfx_count == 2);
    assert(doc.gfx[0].type == FW_GFX_ILBM && doc.gfx[0].img_w == 160);
    assert(fw_save_swrt(&doc, "/tmp/fw_test_rt.fw", NULL, err, sizeof(err)));
    assert(fw_load_swrt(&doc2, "/tmp/fw_test_rt.fw", err, sizeof(err)));
    assert(doc2.gfx_count == 2);
    assert(doc2.secs[FW_SEC_BODY].count == doc.secs[FW_SEC_BODY].count);

    /* Export FTXT, ASCII, RTF, PostScript */
    fw_layout_compute(&lay, &doc);
    assert(fw_export_ftxt(&doc, "/tmp/fw_test.ftxt", err, sizeof(err)));
    assert(fw_import_ftxt(&doc2, "/tmp/fw_test.ftxt", err, sizeof(err)));
    assert(fw_export_ascii(&doc, "/tmp/fw_test.txt", 72, err, sizeof(err)));
    assert(fw_export_rtf(&doc, "/tmp/fw_test.rtf", err, sizeof(err)));
    assert(fw_export_ps(&doc, &lay, "/tmp/fw_test.ps", err, sizeof(err)));
    fp = fopen("/tmp/fw_test.ps", "r");
    assert(fp != NULL);
    assert(fgets(hdr, sizeof(hdr), fp) != NULL);
    assert(strncmp(hdr, "%!PS-Adobe-2.0", 14) == 0);
    fclose(fp);

    /* Print Merge */
    assert(fw_load_swrt(&doc, "support/Documents/MailMergeTemplate.fw", err, sizeof(err)));
    assert(fw_print_merge(&doc, "support/Documents/Contacts.csv", "/tmp/fw_test_merge.txt", 0, &recs, err, sizeof(err)));
    assert(recs == 3);

    fw_layout_free(&lay);
    fw_doc_free(&doc);
    fw_doc_free(&doc2);
    printf("PASS: IFF ILBM decode, SWRT round-trip, FTXT/ASCII/RTF/PS exports, Mail Merge\n");
}

static void test_spell_thesaurus_arexx(void)
{
    FwApp app;
    char sug[8][48];
    char syn[8][48];
    char rep[160];
    int sc, tc;

    fw_app_init(&app);
    assert(fw_spell_load_default(&app.dict));
    assert(fw_spell_check_word(&app.dict, "document"));
    assert(!fw_spell_check_word(&app.dict, "documnt"));
    sc = fw_spell_suggest(&app.dict, "documnt", sug, 8);
    assert(sc > 0 && strcmp(sug[0], "document") == 0);
    tc = fw_thesaurus_lookup(&app.dict, "document", syn, 8);
    assert(tc >= 3);

    assert(fw_arexx_exec(&app, "TYPE \"Hello ARexx Amiga\"", rep, sizeof(rep)) == 0);
    assert(fw_arexx_exec(&app, "STYLE BOLD", rep, sizeof(rep)) == 0);
    assert(fw_arexx_exec(&app, "ALIGN CENTER", rep, sizeof(rep)) == 0);
    assert(fw_arexx_exec(&app, "REPLACE \"Amiga\" \"68060\"", rep, sizeof(rep)) == 0);
    assert(fw_arexx_exec(&app, "STATISTICS", rep, sizeof(rep)) == 0);
    assert(strstr(rep, "Words=3") != NULL);
    assert(fw_arexx_exec(&app, "BOGUSCMD", rep, sizeof(rep)) == 100);

    fw_app_free(&app);
    printf("PASS: speller, Damerau-Levenshtein suggestions, thesaurus, ARexx processor\n");
}

static void test_render_dual_toolbar_modes(void)
{
    FwApp app;
    char err[128] = "";
    fw_app_init(&app);
    assert(fw_load_swrt(&app.doc, "support/Documents/Welcome.fw", err, sizeof(err)));
    app.win_w = 800; app.win_h = 600;

    /* Fallback mode (built-in top & left toolbars) */
    app.native_toolbar_active = 0;
    fw_render(&app);
    assert(app.fb != NULL && app.hit_count >= 25);

    /* Native toolbar.library v47 mode (no duplicate inner toolbars) */
    app.native_toolbar_active = 1;
    fw_render(&app);
    assert(app.fb != NULL && app.hit_count >= 15);
    assert(fw_exec_command(&app, FW_CMD_STYLE_BOLD) == 1);
    assert(fw_exec_command(&app, FW_CMD_VIEW_150) == 1);
    assert(app.zoom_pct == 150);

    fw_app_free(&app);
    printf("PASS: WYSIWYG render in fallback & toolbar.library v47 modes\n");
}

static void test_outline_fonts(void)
{
    FwApp app;
    FwDocument doc2;
    FwTextAttr a;
    FwGlyphBitmap gb;
    FwFontInfo fi;
    int id_serif, id_sans, id_otf, id_if;
    int has_aa = 0, i;
    int32_t kv;
    char err[128] = "";
    char rep[160] = "";
    FILE *fp;
    char rtf_buf[2048];
    size_t n;

    fw_app_init(&app);
    id_serif = fw_fonts_open_file("support/Fonts/LiberationSerif.ttf");
    id_sans  = fw_fonts_open_file("support/Fonts/LiberationSans.ttf");
    id_otf   = fw_fonts_open_file("support/Fonts/Loma.otf");
    id_if    = fw_fonts_open_file("support/Fonts/SoftTimes.otag");
    assert(id_serif >= 4 && id_sans >= 4 && id_otf >= 4 && id_if >= 4);

    assert(fw_fonts_get_info(id_serif, &fi) && fi.kind == FW_FONTTYPE_TRUETYPE && fi.num_glyphs > 100);
    assert(fw_fonts_get_info(id_sans, &fi)  && fi.kind == FW_FONTTYPE_TRUETYPE && fi.num_glyphs > 100);
    assert(fw_fonts_get_info(id_otf, &fi)   && fi.kind == FW_FONTTYPE_OPENTYPE && fi.num_glyphs > 50);
    assert(fw_fonts_get_info(id_if, &fi)    && fi.kind == FW_FONTTYPE_INTELLIFONT && fi.num_glyphs >= 95);

    /* Render glyphs & verify anti-aliased intermediate coverage values */
    fw_default_attr(&a);
    a.size_pt = 24;
    a.font_id = (uint8_t)id_serif;
    assert(fw_fonts_render_glyph(&a, 'A', 100, &gb) && gb.alpha && gb.width > 4 && gb.height > 4);
    for (i = 0; i < gb.width * gb.height; i++) {
        if (gb.alpha[i] > 0 && gb.alpha[i] < 255) { has_aa = 1; break; }
    }
    assert(has_aa);

    has_aa = 0;
    a.font_id = (uint8_t)id_otf;
    assert(fw_fonts_render_glyph(&a, 'S', 100, &gb) && gb.alpha && gb.width > 4 && gb.height > 4);
    for (i = 0; i < gb.width * gb.height; i++) {
        if (gb.alpha[i] > 0 && gb.alpha[i] < 255) { has_aa = 1; break; }
    }
    assert(has_aa);

    has_aa = 0;
    a.font_id = (uint8_t)id_if;
    assert(fw_fonts_render_glyph(&a, 'A', 100, &gb) && gb.alpha && gb.width > 4 && gb.height > 4);
    for (i = 0; i < gb.width * gb.height; i++) {
        if (gb.alpha[i] > 0 && gb.alpha[i] < 255) { has_aa = 1; break; }
    }
    assert(has_aa);

    /* Verify Intellifont pair kerning on ('A','V') */
    kv = fw_fonts_kern_dp(&a, 'A', 'V');
    assert(kv < 0);

    /* Load FontShowcase.fw, round-trip SWRT FONT chunk, check RTF fonttbl */
    assert(fw_load_swrt(&app.doc, "support/Documents/FontShowcase.fw", err, sizeof(err)));
    assert(fw_save_swrt(&app.doc, "/tmp/fw_test_fonts.fw", NULL, err, sizeof(err)));
    fw_doc_init(&doc2);
    assert(fw_load_swrt(&doc2, "/tmp/fw_test_fonts.fw", err, sizeof(err)));
    assert(doc2.secs[FW_SEC_BODY].count == app.doc.secs[FW_SEC_BODY].count);
    assert(fw_export_rtf(&app.doc, "/tmp/fw_test_fonts.rtf", err, sizeof(err)));
    fp = fopen("/tmp/fw_test_fonts.rtf", "r");
    assert(fp != NULL);
    n = fread(rtf_buf, 1, sizeof(rtf_buf) - 1, fp);
    rtf_buf[n] = '\0';
    fclose(fp);
    assert(strstr(rtf_buf, "SoftTimes") != NULL);
    assert(strstr(rtf_buf, "Loma") != NULL);
    assert(strstr(rtf_buf, "Liberation Serif") != NULL);
    fw_doc_free(&doc2);

    /* ARexx OPENFONT & FONT */
    assert(fw_arexx_exec(&app, "OPENFONT \"support/Fonts/LiberationSerif.ttf\"", rep, sizeof(rep)) == 0);
    assert(fw_arexx_exec(&app, "FONT \"SoftTimes\"", rep, sizeof(rep)) == 0);
    assert(fw_fonts_is_outline((int)app.doc.cur_attr.font_id));

    /* Render FontShowcase.fw to check no crashes & valid framebuffer */
    app.win_w = 800; app.win_h = 600;
    fw_render(&app);
    assert(app.fb != NULL);

    fw_app_free(&app);
    printf("PASS: outline fonts (TTF/OTF-CFF/Intellifont), AA coverage, kerning, SWRT FONT chunk, RTF, ARexx\n");
}

static void test_scaling_pdf_docx_rtf(void)
{
    FwApp app;
    FwPrefs p1, p2;
    char err[256], rep[256];
    uint8_t *buf;
    size_t sz, i;
    FILE *fp;
    int has_image = 0, has_page = 0, has_eof = 0, has_xref = 0;
    char rtf_buf[32768];
    size_t n;

    fw_app_init(&app);
    assert(fw_load_swrt(&app.doc, "support/Documents/Welcome.fw", err, sizeof(err)));
    fw_layout_compute(&app.layout, &app.doc);
    app.win_w = 800;
    app.win_h = 600;

    /* 1. Zoom bounds, Fit-Width, Fit-Page, DPI & AGA non-square aspect math */
    app.prefs.screen_dpi_x = 96;
    app.prefs.screen_dpi_y = 96;
    app.zoom_pct = 100;
    assert(fw_dp_to_px_x(&app, 720) == 96);
    assert(fw_dp_to_px_y(&app, 720) == 96);
    assert(fw_px_to_dp_x(&app, 96) == 720);
    assert(fw_px_to_dp_y(&app, 96) == 720);

    app.prefs.screen_dpi_x = 72;
    app.prefs.screen_dpi_y = 36; /* AGA non-laced 2:1 aspect */
    assert(fw_dp_to_px_x(&app, 720) == 72);
    assert(fw_dp_to_px_y(&app, 720) == 36);
    assert(fw_px_to_dp_y(&app, 36) == 720);

    app.prefs.screen_dpi_x = 144;
    app.prefs.screen_dpi_y = 144;
    app.fit_mode = FW_FIT_WIDTH;
    fw_app_apply_fit_zoom(&app);
    assert(app.zoom_pct >= 25 && app.zoom_pct <= 400);

    app.prefs.screen_dpi_x = 72;
    app.prefs.screen_dpi_y = 72;
    app.fit_mode = FW_FIT_PAGE;
    fw_app_apply_fit_zoom(&app);
    assert(app.zoom_pct >= 25 && app.zoom_pct <= 400);

    /* Render across zoom modes, DPI, and horizontal scroll panning */
    app.fit_mode = FW_FIT_NONE;
    app.zoom_pct = 50;  fw_render(&app); assert(app.fb != NULL);
    app.zoom_pct = 150; app.scroll_x = 120; fw_render(&app); assert(app.fb != NULL);
    app.zoom_pct = 200; fw_render(&app); assert(app.fb != NULL);
    app.prefs.screen_dpi_x = 96; app.prefs.screen_dpi_y = 96;
    app.fit_mode = FW_FIT_WIDTH; fw_render(&app); assert(app.fb != NULL);
    app.zoom_pct = 25; app.fit_mode = FW_FIT_NONE; fw_render(&app); assert(app.fb != NULL);
    app.zoom_pct = 400; fw_render(&app); assert(app.fb != NULL);
    app.prefs.screen_dpi_x = 72; app.prefs.screen_dpi_y = 72;
    app.zoom_pct = 100; app.scroll_x = 0;

    /* Prefs persistence for screen_dpi_x/y */
    memset(&p1, 0, sizeof(p1));
    p1.screen_dpi_x = 120;
    p1.screen_dpi_y = 96;
    assert(fw_save_prefs(&p1, "/tmp/fw_test_dpi.prefs"));
    memset(&p2, 0, sizeof(p2));
    assert(fw_load_prefs(&p2, "/tmp/fw_test_dpi.prefs"));
    assert(p2.screen_dpi_x == 120 && p2.screen_dpi_y == 96);

    /* 2. PDF 1.4 export on Welcome.fw & FontShowcase.fw */
    assert(fw_export_pdf(&app.doc, &app.layout, "/tmp/fw_test_welcome.pdf", err, sizeof(err)));
    fp = fopen("/tmp/fw_test_welcome.pdf", "rb");
    assert(fp != NULL);
    fseek(fp, 0, SEEK_END);
    sz = (size_t)ftell(fp);
    fseek(fp, 0, SEEK_SET);
    assert(sz > 1000);
    buf = (uint8_t *)malloc(sz + 1);
    assert(buf != NULL);
    assert(fread(buf, 1, sz, fp) == sz);
    buf[sz] = '\0';
    fclose(fp);
    assert(memcmp(buf, "%PDF-1.4", 8) == 0);
    for (i = 0; i < sz; i++) {
        if (i + 15 <= sz && memcmp(buf + i, "/Subtype /Image", 15) == 0) has_image = 1;
        if (i + 12 <= sz && memcmp(buf + i, "/Type /Page", 11) == 0 && buf[i + 11] != 's') has_page = 1;
        if (i + 4 <= sz && memcmp(buf + i, "xref", 4) == 0) has_xref = 1;
        if (i + 5 <= sz && memcmp(buf + i, "%%EOF", 5) == 0) has_eof = 1;
    }
    assert(has_image && has_page && has_xref && has_eof);
    free(buf);

    /* 3. DOCX export & auto-save */
    assert(fw_export_docx(&app.doc, "/tmp/fw_test_welcome.docx", err, sizeof(err)));
    assert(fw_save_document_auto(&app.doc, &app.layout, "/tmp/fw_test_auto.docx", &app.prefs, err, sizeof(err)));
    assert(strcmp(app.doc.filename, "/tmp/fw_test_auto.docx") == 0);
    assert(app.doc.modified == 0);
    fp = fopen("/tmp/fw_test_auto.docx", "rb");
    assert(fp != NULL);
    assert(fgetc(fp) == 'P' && fgetc(fp) == 'K' && fgetc(fp) == 3 && fgetc(fp) == 4);
    fclose(fp);

    /* 4. Enhanced RTF export & auto-save */
    assert(fw_export_rtf(&app.doc, "/tmp/fw_test_enhanced.rtf", err, sizeof(err)));
    assert(fw_save_document_auto(&app.doc, &app.layout, "/tmp/fw_test_auto.rtf", &app.prefs, err, sizeof(err)));
    assert(strcmp(app.doc.filename, "/tmp/fw_test_auto.rtf") == 0);
    fp = fopen("/tmp/fw_test_enhanced.rtf", "r");
    assert(fp != NULL);
    n = fread(rtf_buf, 1, sizeof(rtf_buf) - 1, fp);
    rtf_buf[n] = '\0';
    fclose(fp);
    assert(strstr(rtf_buf, "{\\rtf1") != NULL);
    assert(strstr(rtf_buf, "{\\fonttbl") != NULL);
    assert(strstr(rtf_buf, "{\\colortbl") != NULL);
    assert(strstr(rtf_buf, "{\\header") != NULL);
    assert(strstr(rtf_buf, "\\paperw") != NULL);
    assert(strstr(rtf_buf, "\\cf") != NULL);
    assert(strstr(rtf_buf, "\\ul") != NULL);

    /* 5. FontShowcase.fw PDF */
    assert(fw_load_swrt(&app.doc, "support/Documents/FontShowcase.fw", err, sizeof(err)));
    fw_layout_compute(&app.layout, &app.doc);
    assert(fw_export_pdf(&app.doc, &app.layout, "/tmp/fw_test_fonts.pdf", err, sizeof(err)));

    /* 6. ARexx commands */
    assert(fw_arexx_exec(&app, "VIEW FITWIDTH", rep, sizeof(rep)) == 0);
    assert(app.fit_mode == FW_FIT_WIDTH);
    assert(fw_arexx_exec(&app, "VIEW 150", rep, sizeof(rep)) == 0);
    assert(app.fit_mode == FW_FIT_NONE && app.zoom_pct == 150);
    assert(fw_arexx_exec(&app, "DPI 96", rep, sizeof(rep)) == 0);
    assert(app.prefs.screen_dpi_x == 96 && app.prefs.screen_dpi_y == 96);
    assert(fw_arexx_exec(&app, "EXPORTPDF \"/tmp/fw_test_arexx.pdf\"", rep, sizeof(rep)) == 0);
    assert(fw_arexx_exec(&app, "SAVEDOCX \"/tmp/fw_test_arexx.docx\"", rep, sizeof(rep)) == 0);
    assert(fw_arexx_exec(&app, "SAVERTF \"/tmp/fw_test_arexx.rtf\"", rep, sizeof(rep)) == 0);

    fw_app_free(&app);
    printf("PASS: scaling (25-400%%, Fit, DPI, AGA, HScroll), PDF 1.4, DOCX OOXML, enhanced RTF, ARexx\n");
}

static void test_top_toolbars_and_toggles(void)
{
    FwApp app;
    FwPrefs p1, p2;
    char rep[128];
    int base_h;

    fw_app_init(&app);
    app.win_w = 800;
    app.win_h = 600;
    app.native_toolbar_active = 0;

    /* Default: all 3 top toolbars visible, vertical ruler only (no side toolbar!) */
    assert(app.prefs.show_tb_action == 1);
    assert(app.prefs.show_tb_format == 1);
    assert(app.prefs.show_tb_draw == 1);
    fw_render(&app);
    assert(app.canvas_x == 20);
    assert(app.canvas_y == 28 + 26 + 28 + 20);
    base_h = app.canvas_h;

    /* Hide Action Toolbar (-28 px) */
    fw_exec_command(&app, FW_CMD_TOGGLE_TB_ACTION);
    assert(app.prefs.show_tb_action == 0);
    fw_render(&app);
    assert(app.canvas_y == 26 + 28 + 20);
    assert(app.canvas_h == base_h + 28);

    /* Hide Format Toolbar (-26 px) */
    fw_exec_command(&app, FW_CMD_TOGGLE_TB_FORMAT);
    assert(app.prefs.show_tb_format == 0);
    fw_render(&app);
    assert(app.canvas_y == 28 + 20);
    assert(app.canvas_h == base_h + 28 + 26);

    /* Hide Drawing Toolbar (-28 px) */
    fw_exec_command(&app, FW_CMD_TOGGLE_TB_DRAW);
    assert(app.prefs.show_tb_draw == 0);
    fw_render(&app);
    assert(app.canvas_y == 20);
    assert(app.canvas_h == base_h + 28 + 26 + 28);

    /* Show All & Hide All */
    fw_exec_command(&app, FW_CMD_TB_SHOW_ALL);
    fw_render(&app);
    assert(app.canvas_y == 102);
    assert(app.canvas_h == base_h);

    fw_exec_command(&app, FW_CMD_TB_HIDE_ALL);
    fw_render(&app);
    assert(app.canvas_y == 20);

    /* ARexx TOOLBAR commands */
    assert(fw_arexx_exec(&app, "TOOLBAR ALL ON", rep, sizeof(rep)) == 0);
    assert(app.prefs.show_tb_action && app.prefs.show_tb_format && app.prefs.show_tb_draw);
    assert(fw_arexx_exec(&app, "TOOLBAR DRAW OFF", rep, sizeof(rep)) == 0);
    assert(app.prefs.show_tb_draw == 0 && app.prefs.show_tb_action == 1 && app.prefs.show_tb_format == 1);
    assert(fw_arexx_exec(&app, "TOOLBAR FORMAT OFF", rep, sizeof(rep)) == 0);
    assert(app.prefs.show_tb_format == 0 && app.prefs.show_tb_action == 1);
    assert(fw_arexx_exec(&app, "TOOLBAR ALL ON", rep, sizeof(rep)) == 0);
    assert(app.prefs.show_tb_action && app.prefs.show_tb_format && app.prefs.show_tb_draw);

    /* Tabbed Toolbars mode (1 row per tab) */
    fw_exec_command(&app, FW_CMD_TOGGLE_TB_TABBED);
    assert(app.prefs.tabbed_toolbars == 1);
    app.active_tb_tab = FW_TBTAB_ACTION;
    fw_render(&app);
    assert(app.canvas_y == 20 + 28 + 20); /* 68 */

    fw_exec_command(&app, FW_CMD_TB_TAB_FORMAT);
    assert(app.active_tb_tab == FW_TBTAB_FORMAT);
    fw_render(&app);
    assert(app.canvas_y == 20 + 26 + 20); /* 66 */

    fw_exec_command(&app, FW_CMD_TB_TAB_DRAW);
    assert(app.active_tb_tab == FW_TBTAB_DRAW);
    fw_render(&app);
    assert(app.canvas_y == 20 + 28 + 20); /* 68 */

    /* Hiding active tab falls back cleanly to first visible tab */
    fw_exec_command(&app, FW_CMD_TB_TAB_ACTION);
    fw_exec_command(&app, FW_CMD_TOGGLE_TB_ACTION);
    assert(app.prefs.show_tb_action == 0);
    fw_render(&app);
    assert(app.canvas_y == 20 + 26 + 20); /* Format tab fallback = 66 */

    /* Hiding all 3 in tabbed mode hides the tab bar too */
    fw_exec_command(&app, FW_CMD_TB_HIDE_ALL);
    fw_render(&app);
    assert(app.canvas_y == 20);

    /* ARexx TOOLBAR TABBED & TAB commands */
    assert(fw_arexx_exec(&app, "TOOLBAR ALL ON", rep, sizeof(rep)) == 0);
    assert(fw_arexx_exec(&app, "TOOLBAR TABBED ON", rep, sizeof(rep)) == 0);
    assert(app.prefs.tabbed_toolbars == 1);
    assert(fw_arexx_exec(&app, "TOOLBAR TAB DRAW", rep, sizeof(rep)) == 0);
    assert(app.active_tb_tab == FW_TBTAB_DRAW);
    assert(fw_arexx_exec(&app, "TOOLBAR TABBED OFF", rep, sizeof(rep)) == 0);
    assert(app.prefs.tabbed_toolbars == 0);

    /* Prefs persistence round-trip for SHOW_TB_* & TABBED_TOOLBARS */
    memset(&p1, 0, sizeof(p1));
    p1.show_tb_action  = 1;
    p1.show_tb_format  = 0;
    p1.show_tb_draw    = 1;
    p1.tabbed_toolbars = 1;
    assert(fw_save_prefs(&p1, "/tmp/aiwiter_test_tb.prefs"));
    memset(&p2, 0, sizeof(p2));
    assert(fw_load_prefs(&p2, "/tmp/aiwiter_test_tb.prefs"));
    assert(p2.show_tb_action == 1 && p2.show_tb_format == 0 && p2.show_tb_draw == 1 && p2.tabbed_toolbars == 1);

    fw_app_free(&app);
    printf("PASS: 3 stacked top toolbars, tabbed mode (1 row/tab), hide/show, prefs, ARexx\n");
}

static int count_fb_color_in_canvas(const FwApp *app, uint32_t col)
{
    int y, x, cnt = 0;
    for (y = app->canvas_y; y < app->canvas_y + app->canvas_h && y < app->win_h; y++) {
        for (x = app->canvas_x; x < app->canvas_x + app->canvas_w && x < app->win_w; x++) {
            if (app->fb[(size_t)y * (size_t)app->win_w + (size_t)x] == col) cnt++;
        }
    }
    return cnt;
}

static void test_uk_inline_speller(void)
{
    FwApp app;
    FwPrefs p1, p2;
    char sug[8][48];
    char rep[160];
    char err[128] = "";
    int sc, errs, red_live, red_man, red_chk, red_clr;

    fw_app_init(&app);
    assert(fw_spell_load_default(&app.dict));
    assert(app.dict.word_count > 10000);

    /* Valid UK English words must pass */
    assert(fw_spell_check_word(&app.dict, "colour"));
    assert(fw_spell_check_word(&app.dict, "colours"));
    assert(fw_spell_check_word(&app.dict, "centre"));
    assert(fw_spell_check_word(&app.dict, "grey"));
    assert(fw_spell_check_word(&app.dict, "favourite"));
    assert(fw_spell_check_word(&app.dict, "organisation"));
    assert(fw_spell_check_word(&app.dict, "travelling"));
    assert(fw_spell_check_word(&app.dict, "theatre"));
    assert(fw_spell_check_word(&app.dict, "programme"));
    assert(fw_spell_check_word(&app.dict, "whilst"));

    /* US-only spellings & typos must fail */
    assert(!fw_spell_check_word(&app.dict, "color"));
    assert(!fw_spell_check_word(&app.dict, "center"));
    assert(!fw_spell_check_word(&app.dict, "gray"));
    assert(!fw_spell_check_word(&app.dict, "favorite"));
    assert(!fw_spell_check_word(&app.dict, "organize"));
    assert(!fw_spell_check_word(&app.dict, "dialog"));
    assert(!fw_spell_check_word(&app.dict, "catalog"));
    assert(!fw_spell_check_word(&app.dict, "defense"));
    assert(!fw_spell_check_word(&app.dict, "traveling"));
    assert(!fw_spell_check_word(&app.dict, "canceled"));
    assert(!fw_spell_check_word(&app.dict, "recieve"));
    assert(!fw_spell_check_word(&app.dict, "speling"));
    assert(!fw_spell_check_word(&app.dict, "mistke"));

    /* Suggestions return UK spelling and best typo ranking */
    sc = fw_spell_suggest(&app.dict, "color", sug, 8);
    assert(sc > 0 && strcmp(sug[0], "colour") == 0);
    sc = fw_spell_suggest(&app.dict, "center", sug, 8);
    assert(sc > 0 && strcmp(sug[0], "centre") == 0);
    sc = fw_spell_suggest(&app.dict, "gray", sug, 8);
    assert(sc > 0 && strcmp(sug[0], "grey") == 0);
    sc = fw_spell_suggest(&app.dict, "teh", sug, 8);
    assert(sc > 0 && strcmp(sug[0], "the") == 0);

    /* Welcome.fw should have 0 issues */
    assert(fw_load_swrt(&app.doc, "support/Documents/Welcome.fw", err, sizeof(err)));
    fw_layout_compute(&app.layout, &app.doc);
    errs = fw_spell_count_errors(&app.dict, &app.doc);
    assert(errs == 0);

    /* UKSpellDemo.fw should flag exactly the 9 typos & US-only spellings */
    assert(fw_load_swrt(&app.doc, "support/Documents/UKSpellDemo.fw", err, sizeof(err)));
    fw_layout_compute(&app.layout, &app.doc);
    errs = fw_spell_count_errors(&app.dict, &app.doc);
    assert(errs == 9);

    app.win_w = 800; app.win_h = 600;
    app.native_toolbar_active = 0;

    /* Live mode (default ON): red squiggle pixels present */
    assert(app.prefs.live_spell == 1);
    fw_render(&app);
    red_live = count_fb_color_in_canvas(&app, 0xFFD81818U);
    assert(red_live > 50);

    /* Manual mode before check: zero red squiggle pixels */
    fw_exec_command(&app, FW_CMD_TOGGLE_LIVE_SPELL);
    assert(app.prefs.live_spell == 0 && app.spell_marks_active == 0);
    fw_render(&app);
    red_man = count_fb_color_in_canvas(&app, 0xFFD81818U);
    assert(red_man == 0);

    /* Manual mode after FW_CMD_SPELL_CHECK_NOW: red squiggle pixels appear */
    fw_exec_command(&app, FW_CMD_SPELL_CHECK_NOW);
    assert(app.spell_marks_active == 1);
    fw_render(&app);
    red_chk = count_fb_color_in_canvas(&app, 0xFFD81818U);
    assert(red_chk == red_live);

    /* Clear spell marks removes red squiggle pixels */
    fw_exec_command(&app, FW_CMD_SPELL_CLEAR_MARKS);
    assert(app.spell_marks_active == 0);
    fw_render(&app);
    red_clr = count_fb_color_in_canvas(&app, 0xFFD81818U);
    assert(red_clr == 0);

    /* ARexx LIVESPELL / CHECKINLINE / CLEARSPELL */
    assert(fw_arexx_exec(&app, "LIVESPELL ON", rep, sizeof(rep)) == 0 && app.prefs.live_spell == 1);
    assert(fw_arexx_exec(&app, "LIVESPELL OFF", rep, sizeof(rep)) == 0 && app.prefs.live_spell == 0);
    assert(fw_arexx_exec(&app, "LIVESPELL TOGGLE", rep, sizeof(rep)) == 0 && app.prefs.live_spell == 1);
    assert(fw_arexx_exec(&app, "CHECKINLINE", rep, sizeof(rep)) == 5 && strstr(rep, "ISSUES 9") != NULL);
    assert(fw_arexx_exec(&app, "CLEARSPELL", rep, sizeof(rep)) == 0 && app.spell_marks_active == 0);

    /* Prefs persistence round-trip for LIVE_SPELL */
    memset(&p1, 0, sizeof(p1));
    p1.live_spell = 0;
    assert(fw_save_prefs(&p1, "/tmp/aiwiter_test_spell.prefs"));
    memset(&p2, 0, sizeof(p2));
    p2.live_spell = 1;
    assert(fw_load_prefs(&p2, "/tmp/aiwiter_test_spell.prefs"));
    assert(p2.live_spell == 0);
    p1.live_spell = 1;
    assert(fw_save_prefs(&p1, "/tmp/aiwiter_test_spell.prefs"));
    assert(fw_load_prefs(&p2, "/tmp/aiwiter_test_spell.prefs"));
    assert(p2.live_spell == 1);

    printf("PASS: UK English dictionary (%d words), red squiggles, live/manual toggle, prefs, ARexx\n",
           app.dict.word_count);
    fw_app_free(&app);
}

static void test_workbench_intuition_fonts(void)
{
    FwApp app;
    FwDocument doc2;
    FwFontInfo fi;
    FwTextAttr a;
    FwGlyphBitmap gb;
    int id_topaz, id_helv, id_times;
    int has_exact = 0, has_aa = 0, i;
    int32_t w_i, w_W, wt_i, wt_W;
    char err[128] = "";
    char rep[160] = "";

    fw_app_init(&app);
    id_topaz = fw_fonts_open_file("support/Fonts/WBTopaz.font");
    id_helv  = fw_fonts_open_file("support/Fonts/WBHelvetica.font");
    id_times = fw_fonts_open_file("support/Fonts/WBTimes.font");
    assert(id_topaz >= 4 && id_helv >= 4 && id_times >= 4);

    assert(fw_fonts_get_info(id_topaz, &fi) && fi.kind == FW_FONTTYPE_AMIGAFONT &&
           strcmp(fw_fonts_kind_tag(fi.kind), "WB") == 0 && fi.is_fixed == 1 && fi.num_glyphs >= 95);
    assert(fw_fonts_get_info(id_helv, &fi) && fi.kind == FW_FONTTYPE_AMIGAFONT &&
           strcmp(fw_fonts_kind_tag(fi.kind), "WB") == 0 && fi.is_fixed == 0 && fi.num_glyphs >= 95);
    assert(fw_fonts_get_info(id_times, &fi) && fi.kind == FW_FONTTYPE_AMIGAFONT &&
           strcmp(fw_fonts_kind_tag(fi.kind), "WB") == 0 && fi.is_fixed == 0 && fi.num_glyphs >= 95);

    /* Proportional vs fixed-pitch metrics */
    fw_default_attr(&a);
    a.font_id = (uint8_t)id_helv;
    a.size_pt = 13;
    w_i = fw_fonts_measure_char_dp(&a, 'i');
    w_W = fw_fonts_measure_char_dp(&a, 'W');
    assert(w_i > 0 && w_W > w_i);

    a.font_id = (uint8_t)id_topaz;
    a.size_pt = 11;
    wt_i = fw_fonts_measure_char_dp(&a, 'i');
    wt_W = fw_fonts_measure_char_dp(&a, 'W');
    assert(wt_i > 0 && wt_i == wt_W);

    /* Exact 1:1 strike rendering produces crisp 0/255 pixels */
    a.font_id = (uint8_t)id_helv;
    a.size_pt = 13;
    a.style_flags = 0;
    assert(fw_fonts_render_glyph(&a, 'A', 100, &gb) && gb.alpha && gb.width > 2 && gb.height == 13);
    for (i = 0; i < gb.width * gb.height; i++) {
        if (gb.alpha[i] == 255) has_exact = 1;
        assert(gb.alpha[i] == 0 || gb.alpha[i] == 255);
    }
    assert(has_exact);

    /* Scaled / styled rendering produces 4x4 anti-aliased intermediate coverage */
    a.size_pt = 21;
    a.style_flags = FW_STYLE_BOLD | FW_STYLE_ITALIC;
    assert(fw_fonts_render_glyph(&a, 'S', 100, &gb) && gb.alpha && gb.width > 4 && gb.height == 21);
    for (i = 0; i < gb.width * gb.height; i++) {
        if (gb.alpha[i] > 0 && gb.alpha[i] < 255) { has_aa = 1; break; }
    }
    assert(has_aa);

    /* Open via portable Amiga name API */
    assert(fw_fonts_open_amiga("WBHelvetica", 13) == id_helv);
    assert(fw_fonts_open_amiga("WBTimes.font", 15) == id_times);

    /* ARexx WBFONT & OPENFONT .font */
    assert(fw_arexx_exec(&app, "WBFONT WBHelvetica 13", rep, sizeof(rep)) == 0 && strstr(rep, "WBHelvetica") != NULL);
    assert(app.doc.cur_attr.font_id == (uint8_t)id_helv && app.doc.cur_attr.size_pt == 13);
    assert(fw_arexx_exec(&app, "OPENFONT support/Fonts/WBTimes.font", rep, sizeof(rep)) == 0 && strstr(rep, "WBTimes") != NULL);

    /* SWRT round-trip + PDF/DOCX/RTF export using Workbench fonts */
    fw_doc_insert_text(&app.doc, "Hello Amiga Workbench Font");
    fw_layout_compute(&app.layout, &app.doc);
    assert(fw_save_swrt(&app.doc, "/tmp/aiwiter_wb_test.fw", &app.prefs, err, sizeof(err)));
    fw_doc_init(&doc2);
    assert(fw_load_swrt(&doc2, "/tmp/aiwiter_wb_test.fw", err, sizeof(err)));
    assert(fw_export_pdf(&doc2, &app.layout, "/tmp/aiwiter_wb_test.pdf", err, sizeof(err)));
    assert(fw_export_docx(&doc2, "/tmp/aiwiter_wb_test.docx", err, sizeof(err)));
    assert(fw_export_rtf(&doc2, "/tmp/aiwiter_wb_test.rtf", err, sizeof(err)));

    /* Load FontShowcase.fw containing [WB] fonts alongside [TTF]/[OTF]/[IF]/[BMP] */
    assert(fw_load_swrt(&app.doc, "support/Documents/FontShowcase.fw", err, sizeof(err)));
    fw_layout_compute(&app.layout, &app.doc);
    assert(app.layout.page_count == 1);

    fw_doc_free(&doc2);
    fw_app_free(&app);
    printf("PASS: Amiga Intuition/Workbench fonts (.font/Hunk), 1:1 & 4x4 AA, SWRT, PDF/DOCX/RTF, ARexx\n");
}

int main(void)
{
    test_doc_editing_and_undo();
    test_layout_and_pagination();
    test_ilbm_and_formats();
    test_spell_thesaurus_arexx();
    test_render_dual_toolbar_modes();
    test_outline_fonts();
    test_scaling_pdf_docx_rtf();
    test_top_toolbars_and_toggles();
    test_uk_inline_speller();
    test_workbench_intuition_fonts();
    printf("ALL AIWITER HOST TESTS PASSED!\n");
    return 0;
}
