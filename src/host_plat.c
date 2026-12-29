#ifndef __AMIGA__

#include "fw.h"

#include <dirent.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <time.h>

void fw_plat_get_datetime(char *date_out, size_t dcap, char *time_out, size_t tcap)
{
    time_t now = time(NULL);
    struct tm *tm = localtime(&now);
    if (tm) {
        if (date_out && dcap) strftime(date_out, dcap, "%m/%d/%Y", tm);
        if (time_out && tcap) strftime(time_out, tcap, "%H:%M", tm);
    } else {
        if (date_out && dcap) fw_strlcpy(date_out, FW_DATE, dcap);
        if (time_out && tcap) fw_strlcpy(time_out, "12:00", tcap);
    }
}

int fw_plat_file_exists(const char *path)
{
    struct stat st;
    if (!path || !*path) return 0;
    return stat(path, &st) == 0;
}

int fw_plat_backup_file(const char *path)
{
    char bak[300];
    FILE *src, *dst;
    uint8_t buf[4096];
    size_t n;
    if (!path || !*path) return 0;
    snprintf(bak, sizeof(bak), "%s.BAK", path);
    src = fopen(path, "rb");
    if (!src) return 0;
    dst = fopen(bak, "wb");
    if (!dst) { fclose(src); return 0; }
    while ((n = fread(buf, 1, sizeof(buf), src)) > 0) fwrite(buf, 1, n, dst);
    fclose(dst);
    fclose(src);
    return 1;
}

int fw_plat_list_dir(const char *dir, FwDirEntry *out, int max_out)
{
    DIR *d;
    struct dirent *de;
    int cnt = 0;
    if (!out || max_out <= 0) return 0;
    d = opendir(dir && *dir ? dir : ".");
    if (!d) return 0;
    while (cnt < max_out && (de = readdir(d)) != NULL) {
        char full[512];
        struct stat st;
        if (strcmp(de->d_name, ".") == 0 || strcmp(de->d_name, "..") == 0) continue;
        snprintf(full, sizeof(full), "%s/%s", dir && *dir ? dir : ".", de->d_name);
        fw_strlcpy(out[cnt].name, de->d_name, sizeof(out[cnt].name));
        out[cnt].is_dir = 0;
        out[cnt].size = 0;
        if (stat(full, &st) == 0) {
            out[cnt].is_dir = S_ISDIR(st.st_mode) ? 1 : 0;
            out[cnt].size = (uint32_t)st.st_size;
        }
        cnt++;
    }
    closedir(d);
    return cnt;
}

int fw_plat_parse_workbench(void *wbstartup, FwOptions *opts, FwPrefs *prefs)
{
    (void)wbstartup; (void)opts; (void)prefs;
    return 0;
}

int fw_plat_file_dialog(FwApp *app, int save_mode, const char *title,
                        const char *init_dir, char *out_path, size_t out_cap)
{
    (void)app; (void)save_mode; (void)title; (void)init_dir; (void)out_path; (void)out_cap;
    return -1; /* use built-in requester on host */
}

int fw_plat_run_gui(FwApp *app)
{
    fw_render(app);
    printf("FinalWritter host build: rendered %dx%d frame (use --dump <out.ppm> to inspect).\n",
           app->win_w, app->win_h);
    return 0;
}

#endif /* !__AMIGA__ */
