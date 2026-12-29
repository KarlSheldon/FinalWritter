#include "fw.h"

#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static const char *const fw_core_words[] = {
    "a","about","above","across","act","action","active","add","added","address",
    "advanced","after","again","against","all","allow","almost","also","always",
    "amiga","amigaos","among","an","and","another","any","app","application",
    "are","area","arexx","around","as","ask","at","attach","attached","auto",
    "available","back","backup","bar","basic","be","because","been","before",
    "below","best","better","between","big","binary","bitmap","block","blue",
    "body","bold","border","both","bottom","box","break","bring","buffer","build",
    "built","button","by","call","can","capital","caps","case","center","centered",
    "change","chapter","char","character","characters","check","checker","choose",
    "classic","clean","clear","click","clip","clipart","clipboard","close","code",
    "color","colors","colour","column","columns","command","commands","common",
    "compact","compatible","complete","computer","config","contains","content",
    "copy","correct","count","create","created","crop","cross","current","cursor",
    "custom","cut","data","date","decimal","default","define","delete","demo",
    "design","desktop","device","dialog","dictionary","direct","directory","disk",
    "display","dock","docked","doc","document","documents","double","down","draft",
    "drag","draw","drawer","drawing","drive","each","edit","editor","editing",
    "empty","enable","end","engine","english","enter","entry","error","every",
    "example","exec","exit","export","extra","extras","fast","feature","features",
    "field","fields","file","files","fill","final","finalcopy","finalwritter",
    "finalwriter","find","first","fixed","flow","font","fonts","footer","for",
    "form","format","formatted","formatting","free","from","front","full","function",
    "gadget","general","get","give","global","go","good","graphic","graphics",
    "gray","green","grey","group","guide","guides","hard","hardware","has","have",
    "header","headers","headline","help","here","high","highlight","home","hot",
    "how","hyphen","hyphenation","icon","icons","iff","ilbm","image","import","in",
    "inch","inches","include","indent","index","info","insert","inserted","install",
    "interface","into","intuition","is","it","italic","item","items","its","join",
    "justified","justify","justification","key","keyboard","kickstart","kind","known",
    "label","landscape","language","large","last","layout","leading","left","letter",
    "level","library","light","line","lines","list","load","local","lock","long",
    "look","lookup","lower","machine","macro","macros","main","make","manual",
    "many","margin","margins","mark","master","match","may","measure","memory",
    "menu","menus","merge","message","mode","modern","modified","more","motorola",
    "mouse","move","multiple","name","native","navigation","need","new","next","no",
    "normal","not","note","number","numbers","object","objects","oblique","of","off",
    "on","one","only","open","option","options","or","orange","order","other",
    "outline","outlining","output","oval","over","own","page","pages","palette",
    "paper","paragraph","paragraphs","paste","pasteboard","path","pen","percent",
    "perfect","pic","picture","pixel","pixels","place","plain","point","points",
    "portrait","position","postscript","power","preferences","prefs","present",
    "press","preview","print","printer","printing","processor","program","project",
    "promote","demote","purple","quick","quit","range","read","ready","real",
    "record","red","release","remove","rename","replace","report","requester",
    "resize","resolution","return","rich","right","room","round","rounded","rtg",
    "rtf","rule","ruler","rulers","run","sailboat","sample","sans","save","saved",
    "scale","screen","script","scripting","scroll","scrollbar","search","second",
    "section","select","selected","selection","selector","send","sentence","serif",
    "set","setting","settings","setup","shape","shapes","sheet","short","shortcut",
    "shortcuts","show","side","simple","single","size","small","soft","softsans",
    "softserif","software","softwood","sort","space","spaced","spacing","special",
    "spell","speller","spelling","square","standard","start","state","statistics",
    "stats","status","stop","store","strike","strikethrough","string","strip",
    "style","styles","subhead","subscript","suggest","suggestion","suggestions",
    "superscript","support","supported","system","tab","table","tabs","target",
    "template","test","text","than","that","the","their","them","then","there",
    "thesaurus","these","they","this","those","through","time","title","to",
    "toggle","tool","toolbar","toolbars","toolbox","tools","tooltype","tooltypes",
    "top","topaz","total","type","types","underline","undo","unit","units","unlock",
    "untitled","up","update","upper","use","used","user","using","value","variable",
    "version","vertical","view","welcome","well","when","where","which","while",
    "white","width","window","windows","with","within","without","word","words",
    "work","workbench","workspace","write","writer","writing","written","wysiwyg",
    "yes","you","your","zone","zoom",
    NULL
};

static int cmp_strptr(const void *a, const void *b)
{
    const char *sa = *(const char *const *)a;
    const char *sb = *(const char *const *)b;
    return fw_strcasecmp(sa, sb);
}

void fw_spell_init(FwSpellDict *d)
{
    memset(d, 0, sizeof(*d));
}

void fw_spell_free(FwSpellDict *d)
{
    int i;
    if (!d) return;
    for (i = 0; i < d->word_count; i++) free(d->words[i]);
    free(d->words);
    for (i = 0; i < d->user_count; i++) free(d->user_words[i]);
    free(d->user_words);
    for (i = 0; i < d->thes_count; i++) {
        free(d->thes_keys[i]);
        free(d->thes_vals[i]);
    }
    free(d->thes_keys);
    free(d->thes_vals);
    memset(d, 0, sizeof(*d));
}

static void add_word_list(char ***arr, int *cnt, int *cap, const char *w)
{
    char clean[64];
    int n = 0;
    while (*w && n < 63) {
        if (isalpha((unsigned char)*w) || *w == '\'') clean[n++] = (char)tolower((unsigned char)*w);
        w++;
    }
    clean[n] = '\0';
    if (n == 0) return;
    if (*cnt >= *cap) {
        int ncap = *cap ? *cap * 2 : 512;
        char **na = (char **)realloc(*arr, (size_t)ncap * sizeof(char *));
        if (!na) return;
        *arr = na;
        *cap = ncap;
    }
    (*arr)[(*cnt)++] = fw_strdup(clean);
}

static void add_thes_entry(FwSpellDict *d, const char *key, const char *vals)
{
    if (d->thes_count >= d->thes_cap) {
        int ncap = d->thes_cap ? d->thes_cap * 2 : 128;
        char **nk = (char **)realloc(d->thes_keys, (size_t)ncap * sizeof(char *));
        char **nv = (char **)realloc(d->thes_vals, (size_t)ncap * sizeof(char *));
        if (!nk || !nv) {
            if (nk) d->thes_keys = nk;
            if (nv) d->thes_vals = nv;
            return;
        }
        d->thes_keys = nk;
        d->thes_vals = nv;
        d->thes_cap = ncap;
    }
    d->thes_keys[d->thes_count] = fw_strdup(key);
    d->thes_vals[d->thes_count] = fw_strdup(vals);
    d->thes_count++;
}

static void load_core_fallback(FwSpellDict *d)
{
    int i;
    for (i = 0; fw_core_words[i]; i++) {
        add_word_list(&d->words, &d->word_count, &d->word_cap, fw_core_words[i]);
    }
    if (d->thes_count == 0) {
        add_thes_entry(d, "document", "file,manuscript,paper,report,record,draft");
        add_thes_entry(d, "fast", "quick,rapid,swift,speedy,brisk");
        add_thes_entry(d, "clean", "clear,crisp,neat,pure,tidy");
        add_thes_entry(d, "write", "compose,draft,author,record,pen");
        add_thes_entry(d, "edit", "revise,modify,update,amend,polish");
        add_thes_entry(d, "create", "build,produce,make,design,craft");
        add_thes_entry(d, "good", "fine,solid,strong,quality,capable");
        add_thes_entry(d, "new", "fresh,modern,recent,novel,updated");
        add_thes_entry(d, "simple", "easy,plain,clear,direct,straightforward");
        add_thes_entry(d, "power", "strength,force,capability,energy,speed");
    }
}

int fw_spell_load_files(FwSpellDict *d, const char *dict_path, const char *user_path, const char *thes_path)
{
    FILE *fp;
    char line[512];
    int loaded_any = 0;
    fw_spell_free(d);
    fw_spell_init(d);

    if (dict_path && (fp = fopen(dict_path, "r")) != NULL) {
        while (fgets(line, sizeof(line), fp)) {
            char *nl = strpbrk(line, "\r\n");
            if (nl) *nl = '\0';
            if (line[0] && line[0] != '#') {
                add_word_list(&d->words, &d->word_count, &d->word_cap, line);
            }
        }
        fclose(fp);
        loaded_any = 1;
    }
    /* Always ensure core fallback words are present */
    if (d->word_count < 100) load_core_fallback(d);
    if (d->word_count > 1) {
        qsort(d->words, (size_t)d->word_count, sizeof(char *), cmp_strptr);
    }

    if (user_path) {
        fw_strlcpy(d->user_path, user_path, sizeof(d->user_path));
        if ((fp = fopen(user_path, "r")) != NULL) {
            while (fgets(line, sizeof(line), fp)) {
                char *nl = strpbrk(line, "\r\n");
                if (nl) *nl = '\0';
                if (line[0] && line[0] != '#') {
                    add_word_list(&d->user_words, &d->user_count, &d->user_cap, line);
                }
            }
            fclose(fp);
        }
    }

    if (thes_path && (fp = fopen(thes_path, "r")) != NULL) {
        while (fgets(line, sizeof(line), fp)) {
            char *nl = strpbrk(line, "\r\n");
            char *colon;
            if (nl) *nl = '\0';
            colon = strchr(line, ':');
            if (colon) {
                *colon++ = '\0';
                add_thes_entry(d, line, colon);
            }
        }
        fclose(fp);
    }
    if (d->thes_count == 0) {
        add_thes_entry(d, "document", "file,manuscript,paper,report,record,draft");
        add_thes_entry(d, "fast", "quick,rapid,swift,speedy,brisk");
        add_thes_entry(d, "clean", "clear,crisp,neat,pure,tidy");
        add_thes_entry(d, "write", "compose,draft,author,record,pen");
        add_thes_entry(d, "edit", "revise,modify,update,amend,polish");
    }
    d->loaded = 1;
    return loaded_any;
}

int fw_spell_load_default(FwSpellDict *d)
{
    static const char *const dict_cands[] = {
        "Dictionaries/English.dict",
        "support/Dictionaries/English.dict",
        "PROGDIR:Dictionaries/English.dict",
        NULL
    };
    static const char *const user_cands[] = {
        "Dictionaries/User.dict",
        "support/Dictionaries/User.dict",
        NULL
    };
    static const char *const thes_cands[] = {
        "Dictionaries/Thesaurus.dat",
        "support/Dictionaries/Thesaurus.dat",
        "PROGDIR:Dictionaries/Thesaurus.dat",
        NULL
    };
    const char *dp = NULL, *up = "Dictionaries/User.dict", *tp = NULL;
    int i;
    for (i = 0; dict_cands[i]; i++) if (fw_plat_file_exists(dict_cands[i])) { dp = dict_cands[i]; break; }
    for (i = 0; user_cands[i]; i++) if (fw_plat_file_exists(user_cands[i])) { up = user_cands[i]; break; }
    for (i = 0; thes_cands[i]; i++) if (fw_plat_file_exists(thes_cands[i])) { tp = thes_cands[i]; break; }
    return fw_spell_load_files(d, dp, up, tp);
}

static int bsearch_word(char *const *arr, int cnt, const char *w)
{
    int lo = 0, hi = cnt - 1;
    while (lo <= hi) {
        int mid = (lo + hi) / 2;
        int c = fw_strcasecmp(arr[mid], w);
        if (c == 0) return 1;
        if (c < 0) lo = mid + 1;
        else hi = mid - 1;
    }
    return 0;
}

int fw_spell_check_word(const FwSpellDict *d, const char *word)
{
    char clean[64];
    int n = 0, i;
    if (!word || !*word) return 1;
    for (i = 0; word[i] && n < 63; i++) {
        if (isalpha((unsigned char)word[i]) || word[i] == '\'') clean[n++] = (char)tolower((unsigned char)word[i]);
    }
    clean[n] = '\0';
    if (n <= 1) return 1;
    if (n > 2 && clean[n - 2] == '\'' && clean[n - 1] == 's') clean[n -= 2] = '\0';
    if (bsearch_word(d->words, d->word_count, clean)) return 1;
    for (i = 0; i < d->user_count; i++) {
        if (fw_strcasecmp(d->user_words[i], clean) == 0) return 1;
    }
    /* Simple English plural/ed/ing fallback check */
    if (n > 3 && clean[n - 1] == 's') {
        clean[n - 1] = '\0';
        if (bsearch_word(d->words, d->word_count, clean)) return 1;
        clean[n - 1] = 's';
    }
    return 0;
}

static int damerau_lev(const char *a, const char *b)
{
    int la = (int)strlen(a), lb = (int)strlen(b);
    int dp[36][36];
    int i, j;
    if (la > 34) la = 34;
    if (lb > 34) lb = 34;
    for (i = 0; i <= la; i++) dp[i][0] = i;
    for (j = 0; j <= lb; j++) dp[0][j] = j;
    for (i = 1; i <= la; i++) {
        for (j = 1; j <= lb; j++) {
            int cost = (tolower((unsigned char)a[i - 1]) == tolower((unsigned char)b[j - 1])) ? 0 : 1;
            int m = dp[i - 1][j] + 1;
            if (dp[i][j - 1] + 1 < m) m = dp[i][j - 1] + 1;
            if (dp[i - 1][j - 1] + cost < m) m = dp[i - 1][j - 1] + cost;
            if (i > 1 && j > 1 &&
                tolower((unsigned char)a[i - 1]) == tolower((unsigned char)b[j - 2]) &&
                tolower((unsigned char)a[i - 2]) == tolower((unsigned char)b[j - 1]) &&
                dp[i - 2][j - 2] + cost < m) {
                m = dp[i - 2][j - 2] + cost;
            }
            dp[i][j] = m;
        }
    }
    return dp[la][lb];
}

int fw_spell_suggest(const FwSpellDict *d, const char *word, char out[][48], int max_out)
{
    int best_d[16];
    int cnt = 0, i, wl, j;
    if (!d || !word || !*word || max_out <= 0) return 0;
    if (max_out > 16) max_out = 16;
    wl = (int)strlen(word);
    for (i = 0; i < d->word_count; i++) {
        const char *cand = d->words[i];
        int cl = (int)strlen(cand);
        int dist;
        if (abs(cl - wl) > 2) continue;
        dist = damerau_lev(word, cand);
        if (dist > 2) continue;
        /* Avoid duplicates */
        {
            int dup = 0;
            for (j = 0; j < cnt; j++) if (fw_strcasecmp(out[j], cand) == 0) { dup = 1; break; }
            if (dup) continue;
        }
        if (cnt < max_out || dist < best_d[cnt - 1]) {
            int pos = cnt < max_out ? cnt++ : max_out - 1;
            while (pos > 0 && best_d[pos - 1] > dist) {
                best_d[pos] = best_d[pos - 1];
                fw_strlcpy(out[pos], out[pos - 1], 48);
                pos--;
            }
            best_d[pos] = dist;
            fw_strlcpy(out[pos], cand, 48);
        }
    }
    return cnt;
}

int fw_spell_add_user(FwSpellDict *d, const char *word)
{
    FILE *fp;
    if (!d || !word || !*word) return 0;
    add_word_list(&d->user_words, &d->user_count, &d->user_cap, word);
    if (d->user_path[0]) {
        fp = fopen(d->user_path, "a");
        if (fp) { fprintf(fp, "%s\n", word); fclose(fp); }
    }
    return 1;
}

int fw_spell_find_next(const FwSpellDict *d, const FwDocument *doc, int start_p, int start_c,
                       int *out_p, int *out_c, int *out_len, char *out_word, size_t word_cap)
{
    const FwSection *sec = &doc->secs[doc->active_sec];
    int p;
    for (p = start_p < 0 ? 0 : start_p; p < sec->count; p++) {
        const FwParagraph *par = &sec->paras[p];
        int c = (p == start_p && start_c > 0) ? start_c : 0;
        while (c < par->len) {
            if (par->text[c] == FW_FIELD_START) {
                while (c < par->len && par->text[c] != FW_FIELD_END) c++;
                if (c < par->len) c++;
                continue;
            }
            if (isalpha((unsigned char)par->text[c])) {
                int s = c;
                char w[64];
                int wl = 0;
                while (c < par->len && (isalpha((unsigned char)par->text[c]) || par->text[c] == '\'')) {
                    if (wl < 63) w[wl++] = par->text[c];
                    c++;
                }
                w[wl] = '\0';
                if (!fw_spell_check_word(d, w)) {
                    if (out_p) *out_p = p;
                    if (out_c) *out_c = s;
                    if (out_len) *out_len = c - s;
                    if (out_word && word_cap) fw_strlcpy(out_word, w, word_cap);
                    return 1;
                }
            } else {
                c++;
            }
        }
    }
    return 0;
}

int fw_thesaurus_lookup(const FwSpellDict *d, const char *word, char out[][48], int max_out)
{
    int i, cnt = 0;
    if (!d || !word || !*word || max_out <= 0) return 0;
    for (i = 0; i < d->thes_count; i++) {
        if (fw_strcasecmp(d->thes_keys[i], word) == 0) {
            const char *p = d->thes_vals[i];
            while (*p && cnt < max_out) {
                int n = 0;
                while (*p == ' ') p++;
                while (*p && *p != ',' && n < 47) out[cnt][n++] = *p++;
                out[cnt][n] = '\0';
                if (n > 0) cnt++;
                if (*p == ',') p++;
            }
            return cnt;
        }
    }
    return 0;
}
