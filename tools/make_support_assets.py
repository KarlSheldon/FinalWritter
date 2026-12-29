#!/usr/bin/env python3
"""Generate clean-room AiWiter support files:
- Big-endian IFF FORM ILBM clip art (Sailboat.iff, AmigaCheck.iff)
- Dictionaries (English.dict, User.dict, Thesaurus.dat)
- Sample IFF FORM SWRT documents (Welcome.fw, BusinessLetter.fw, MailMergeTemplate.fw) + Contacts.csv
- ARexx scripts (AMacro_1.rexx .. AMacro_5.rexx)
- Default Prefs/AiWiter.prefs
"""
import math
import os
import shutil
import struct
import sys


def iff_chunk(cid, payload):
    pad = b"\x00" if (len(payload) & 1) else b""
    return cid + struct.pack(">I", len(payload)) + payload + pad


def byterun1_encode(row):
    out = bytearray()
    n = len(row)
    i = 0
    while i < n:
        # Look for run of >= 3 identical bytes
        run = 1
        while i + run < n and row[i + run] == row[i] and run < 128:
            run += 1
        if run >= 3:
            out.append((257 - run) & 0xFF)
            out.append(row[i])
            i += run
        else:
            start = i
            lit = 0
            while i < n and lit < 128:
                r = 1
                while i + r < n and row[i + r] == row[i] and r < 3:
                    r += 1
                if r >= 3 and lit > 0:
                    break
                i += 1
                lit += 1
            out.append(lit - 1)
            out.extend(row[start:start + lit])
    return bytes(out)


def write_ilbm(path, w, h, palette, pixels):
    nplanes = 4
    row_words = (w + 15) // 16
    row_bytes = row_words * 2
    bmhd = struct.pack(">HHhhBBBBHBBHH",
        w, h, 0, 0, nplanes, 0, 1, 0, 0, 10, 11, w, h)
    cmap = bytearray()
    for i in range(16):
        r, g, b = palette[i] if i < len(palette) else (0, 0, 0)
        cmap += bytes((r, g, b))
    body = bytearray()
    for y in range(h):
        for p in range(nplanes):
            plane = bytearray(row_bytes)
            for x in range(w):
                val = pixels[y * w + x]
                if (val >> p) & 1:
                    plane[x >> 3] |= (0x80 >> (x & 7))
            body += byterun1_encode(plane)
    inner = b"ILBM" + iff_chunk(b"BMHD", bmhd) + iff_chunk(b"CMAP", bytes(cmap)) + iff_chunk(b"BODY", bytes(body))
    data = iff_chunk(b"FORM", inner)
    os.makedirs(os.path.dirname(path), exist_ok=True)
    with open(path, "wb") as f:
        f.write(data)
    return data


def make_sailboat_ilbm(path):
    """Crisp 160x140 sailboat clip-art illustration."""
    w, h = 160, 140
    pal = [
        (255, 255, 255),  # 0 white bg
        (16, 20, 28),     # 1 black ink
        (135, 165, 198),  # 2 slate blue waves
        (90, 125, 168),   # 3 deep wave
        (190, 196, 204),  # 4 grey sail shadow
        (28, 72, 136),    # 5 dark navy stripe
        (230, 236, 244),  # 6 sky highlight
        (216, 56, 48),    # 7 red pennant
    ] + [(0, 0, 0)] * 8
    px = [0] * (w * h)

    def put(x, y, c):
        if 0 <= x < w and 0 <= y < h:
            px[y * w + x] = c

    def line(x0, y0, x1, y1, c, t=1):
        steps = max(abs(x1 - x0), abs(y1 - y0), 1)
        for i in range(steps + 1):
            x = x0 + (x1 - x0) * i // steps
            y = y0 + (y1 - y0) * i // steps
            for dy in range(t):
                for dx in range(t):
                    put(x + dx, y + dy, c)

    # Sky diagonal cloud wisps
    for y in range(18, 92):
        for x in range(12, 148):
            if (x * 3 + y * 5) % 41 == 0 and y < 70:
                put(x, y, 6)

    # Mast
    line(62, 12, 76, 102, 1, 3)
    # Pennant
    for y in range(12, 22):
        xlen = 24 - abs(y - 17) * 4
        for x in range(xlen):
            put(62 - x, y, 7)

    # Mainsail (big sweeping curved triangle to the left)
    for y in range(16, 98):
        t = (y - 16) / 82.0
        right_x = int(62 + 14 * t)
        left_x = int(60 - 44 * (t ** 0.78))
        for x in range(left_x, right_x):
            col = 0
            if 0.34 < t < 0.46:
                col = 5  # navy racing stripe
            elif x < left_x + 5:
                col = 4  # subtle sail shadow
            put(x, y, col)
        put(left_x, y, 1)
        put(left_x + 1, y, 1)
        put(right_x - 1, y, 1)

    # Jib sail (forward triangle to the right)
    for y in range(28, 98):
        t = (y - 28) / 70.0
        left_x = int(68 + 10 * t)
        right_x = int(72 + 58 * (t ** 0.92))
        for x in range(left_x, right_x):
            col = 0 if x < right_x - 6 else 4
            put(x, y, col)
        put(left_x, y, 1)
        put(right_x - 1, y, 1)

    # Boom
    line(22, 99, 82, 94, 1, 3)

    # Hull (tilted racing yacht hull)
    for y in range(100, 124):
        t = (y - 100) / 24.0
        lx = int(34 + 26 * t)
        rx = int(134 - 28 * t)
        for x in range(lx, rx):
            put(x, y, 1 if y < 118 else 5)
        if y < 105:
            line(lx, y, rx, y, 4 if y == 104 else 1)

    # Crew silhouettes on deck
    for cx in (50, 62, 74, 88, 102):
        for dy in range(10):
            put(cx, 91 + dy, 1)
            put(cx + 1, 91 + dy, 1)
        for r_y in range(-2, 2):
            for r_x in range(-2, 2):
                put(cx + r_x, 89 + r_y, 1)

    # Stylized wave splashes
    for y in range(114, 136):
        for x in range(16, 146):
            wave = math.sin(x * 0.16 + y * 0.25) * 4.0 + math.cos(x * 0.08 - y * 0.1) * 3.0
            if y > 119 + wave:
                put(x, y, 3 if (x + y) % 5 == 0 else 2)
            elif y > 116 + wave and (x * 7 + y * 3) % 4 == 0:
                put(x, y, 2)

    return write_ilbm(path, w, h, pal, px)


def make_boing_ilbm(path):
    w, h = 88, 88
    pal = [(255, 255, 255), (188, 28, 28), (220, 224, 232), (80, 84, 96)] + [(0, 0, 0)] * 12
    px = [0] * (w * h)
    cx, cy, r = 44, 44, 36
    for y in range(h):
        for x in range(w):
            dx, dy = x - cx, y - cy
            d2 = dx * dx + dy * dy
            if d2 <= r * r:
                ang = (dx + 44) // 10 + (dy + 44) // 10
                px[y * w + x] = 1 if (ang & 1) else 0
            elif d2 <= (r + 2) * (r + 2):
                px[y * w + x] = 3
    return write_ilbm(path, w, h, pal, px)


def make_dictionaries(droot):
    os.makedirs(droot, exist_ok=True)
    words = set()
    # Pull system dictionary words if present, keeping a clean compact subset (<= 4500 words)
    base_words = [
        "a","about","above","across","act","action","active","actual","actually","add",
        "added","address","advance","advanced","after","again","against","all","allow",
        "allows","almost","already","also","alternative","alternatives","always","amiga",
        "amigaos","among","amount","an","and","another","any","appear","appears","app",
        "application","applications","apply","are","area","arexx","around","arrow","as",
        "ascii","ask","at","attach","attached","audio","auto","automatic","available",
        "average","back","background","backup","bar","base","basic","be","because","been",
        "before","begin","below","best","better","between","big","binary","bit","bitmap",
        "bitplane","block","blue","body","bold","border","both","bottom","box","boxes",
        "break","bring","buffer","build","built","button","by","call","can","capital",
        "caps","case","center","centered","change","chapter","character","characters",
        "check","checker","choose","classic","clean","clear","click","clip","clipart",
        "clipboard","close","code","color","colors","colour","column","columns","command",
        "commands","common","compact","compatible","complete","computer","config","contains",
        "content","contents","control","controls","copy","correct","count","create","created",
        "creating","crop","cross","current","cursor","custom","cut","data","date","decimal",
        "default","define","defined","delete","demo","demote","describe","description",
        "design","desktop","device","diagonal","dialog","dictionary","direct","directory",
        "disk","display","displays","dock","docked","doc","document","documents","double",
        "down","draft","drag","draw","drawer","drawing","drive","drop","each","easy","edit",
        "editor","editing","effect","empty","enable","enabled","end","engine","english",
        "enter","entry","error","errors","every","example","exec","exit","export","extra",
        "extras","fast","feature","features","field","fields","file","files","fill","filled",
        "aiwiter","final","find","first","fixed","flow","font",
        "fonts","footer","footers","for","form","format","formatted","formatting","free",
        "from","front","full","function","functions","gadget","gadgets","general","get",
        "give","global","go","good","graphic","graphics","gray","green","grey","group",
        "guide","guides","hard","hardware","has","have","header","headers","headline","help",
        "here","high","highlight","home","horizontal","hot","how","hyphen","hyphenation",
        "icon","icons","iff","ilbm","image","import","in","inch","inches","include","includes",
        "indent","index","info","input","insert","inserted","install","interface","into",
        "intuition","is","it","italic","item","items","its","join","justification","justified",
        "justify","key","keyboard","kickstart","kind","known","label","landscape","language",
        "large","last","layout","leading","left","letter","letters","level","levels","library",
        "light","line","lines","list","load","local","lock","locked","long","look","lookup",
        "lower","machine","macro","macros","main","make","manual","many","margin","margins",
        "mark","master","match","may","measure","memory","menu","menus","merge","message",
        "mode","modern","modified","more","motorola","mouse","move","multiple","name","native",
        "navigation","need","new","next","no","normal","not","note","number","numbers",
        "object","objects","oblique","of","off","on","one","only","open","option","options",
        "or","orange","order","other","outline","outlining","output","oval","ovals","over",
        "own","page","pages","palette","paper","paragraph","paragraphs","paste","pasteboard",
        "path","pen","percent","perfect","picture","pixel","pixels","place","plain","point",
        "points","portrait","position","postscript","power","powerful","preferences","prefs",
        "present","press","preview","print","printed","printer","printing","processor",
        "program","project","promote","proof","proportional","purple","quick","quit","range",
        "read","ready","real","record","records","red","release","remove","rename","replace",
        "report","requester","requesters","resize","resolution","return","rich","right","room",
        "round","rounded","rtg","rtf","rule","ruler","rulers","run","sailboat","same","sample",
        "sans","save","saved","scale","screen","script","scripting","scripts","scroll",
        "scrollbar","search","second","section","select","selected","selection","selector",
        "selectors","send","sentence","serif","set","setting","settings","setup","shape",
        "shapes","sheet","short","shortcut","shortcuts","show","side","simple","single","size",
        "small","soft","softsans","softserif","software","sort","space","spaced",
        "spacing","special","spell","speller","spelling","square","standard","start","state",
        "statistics","stats","status","stop","store","strike","strikethrough","string","strip",
        "style","styles","subhead","subscript","suggest","suggestion","suggestions","summary",
        "superscript","support","supported","system","tab","table","tabs","target","template",
        "test","text","than","that","the","their","them","then","there","thesaurus","these",
        "they","this","those","through","time","title","to","toggle","tool","toolbar",
        "toolbars","toolbox","tools","tooltype","tooltypes","top","topaz","total","type",
        "types","underline","undo","unit","units","unlock","untitled","up","update","upper",
        "use","used","user","using","value","variable","version","vertical","view","welcome",
        "well","when","where","which","while","white","width","window","windows","with",
        "within","without","word","words","work","workbench","workspace","write","writer",
        "writing","written","wysiwyg","yes","you","your","zone","zoom",
        "hello","world","dear","sincerely","regards","thank","thanks","pleasure","today",
        "tomorrow","yesterday","company","office","street","city","state","country","phone",
        "email","website","manager","director","team","client","customer","service","product",
        "products","quality","future","history","classic","retro","vintage","emulation",
        "accelerator","turbo","board","card","monitor","display","keyboard","floppy","drive",
        "folder","drawer","archive","zip","release","version","compile","compiler","source",
        "binary","executable","manual","chapter","appendix","section","figure","caption",
        "margin","header","footer","column","gutter","tab","bullet","number","list","table",
        "border","shadow","shade","tint","fill","stroke","vector","raster","bitmap","outline",
        "pixel","inch","centimeter","millimeter","point","pica","em","kerning","tracking",
        "leading","baseline","ascent","descent","bold","italic","roman","oblique","condense",
        "expand","serif","sans","monospace","proportional","typeface","family","weight","slant"
    ]
    us_only_stop = {
        "airplane","aluminum","analyze","analyzed","analyzes","analyzing",
        "behavior","behaviors","canceled","canceling","catalog","catalogs",
        "center","centered","centering","centers","centimeter","centimeters",
        "color","colored","colorful","coloring","colors",
        "customize","customized","customizes","customizing",
        "defense","defenses","dialog","dialogs",
        "favor","favored","favorite","favorites","favors",
        "fiber","fibers","flavor","flavored","flavors",
        "gray","grays","honor","honored","honors","humor","humors",
        "jewelry","kilometer","kilometers",
        "labor","labored","labors","liter","liters",
        "meter","meters","millimeter","millimeters",
        "neighbor","neighborhood","neighbors",
        "offense","offenses","optimize","optimized","optimizes","optimizing",
        "organization","organizations","organize","organized","organizes","organizing",
        "realize","realized","realizes","realizing",
        "recognize","recognized","recognizes","recognizing",
        "theater","theaters","traveled","traveling",
    }
    uk_extra = [
        "aeroplane","aluminium","analyse","analysed","autumn","behaviour","biscuit",
        "cancelled","cancelling","catalogue","centimetre","centimetres","centre",
        "centred","centres","centring","cff","cheque","colour","coloured","colourful",
        "colours","csv","customise","customised","defence","dialogue","docx","dpi",
        "dragging","embedded","favour","favourite","favourites","fibre","flavour",
        "fpu","grey","holiday","honour","humour","inline","intellifont","jewellery",
        "justifications","kerb","kerning","kilometre","kilometres","labour","learnt",
        "licence","litre","litres","lorry","markers","maths","metre","metres",
        "millimetre","millimetres","neighbour","offence","opentype","optimise",
        "optimised","organise","organised","organisation","organisations","otf","pdf",
        "petrol","practise","programme","programmes","queue","realise","realised",
        "recognise","recognised","snaking","speller","spelt","theatre","theatres",
        "travelled","travelling","truetype","ttf","tyre","uk","whilst","amongst",
        "cheques","colours","dialogues","favourites","programmes","organisations",
    ]
    base_words = [w for w in base_words if w not in us_only_stop]
    words.update(base_words)
    words.update(uk_extra)

    uk_words = set(words)
    uk_src = None
    for sys_dict in ("/usr/share/dict/british-english",):
        if os.path.exists(sys_dict):
            uk_src = sys_dict
            with open(sys_dict, "r", encoding="latin1", errors="ignore") as f:
                for line in f:
                    w = line.strip()
                    if not w:
                        continue
                    wl = w.lower()
                    if 2 <= len(wl) <= 16 and wl.isalpha() and wl.isascii() and wl not in us_only_stop:
                        uk_words.add(wl)
            break

    # Remove any US-only words that may have crept in
    uk_words.difference_update(us_only_stop)

    # Full UK English dictionary (loaded first by AiWiter)
    with open(os.path.join(droot, "English_UK.dict"), "w") as f:
        for w in sorted(uk_words):
            f.write(w + "\n")

    # Compact fallback dictionary (also strictly UK-aligned)
    compact_words = set(words)
    compact_words.difference_update(us_only_stop)
    with open(os.path.join(droot, "English.dict"), "w") as f:
        for w in sorted(compact_words):
            f.write(w + "\n")

    # Redistributable licence notice for wbritish/SCOWL word list
    lic_path = os.path.join(droot, "DICT_LICENSE.txt")
    if uk_src and os.path.exists("/usr/share/doc/wbritish/copyright"):
        with open("/usr/share/doc/wbritish/copyright", "r", encoding="utf-8", errors="ignore") as src, \
             open(lic_path, "w", encoding="utf-8") as dst:
            dst.write("AiWiter Dictionaries/English_UK.dict - Licence & Attribution\n")
            dst.write("Derived from Debian package wbritish (SCOWL British English word list),\n")
            dst.write("filtered to lowercase ASCII alphabetic tokens (2..16 chars) with US-only\n")
            dst.write("variant exclusions and AiWiter technical terms added.\n\n")
            dst.write(src.read())
    else:
        with open(lic_path, "w", encoding="utf-8") as dst:
            dst.write("AiWiter UK English Dictionary - built-in curated UK English wordlist.\n")

    with open(os.path.join(droot, "User.dict"), "w") as f:
        f.write("# AiWiter User Dictionary\namigaos\naiwiter\nrtg\naga\ncybergraphx\n")
    thes = [
        ("document", "file,manuscript,paper,report,record,draft"),
        ("fast", "quick,rapid,swift,speedy,brisk,nimble"),
        ("clean", "clear,crisp,neat,pure,tidy,sharp"),
        ("write", "compose,draft,author,record,pen,inscribe"),
        ("edit", "revise,modify,update,amend,polish,refine"),
        ("create", "build,produce,make,design,craft,author"),
        ("good", "fine,solid,strong,quality,capable,sound"),
        ("new", "fresh,modern,recent,novel,updated,latest"),
        ("simple", "easy,plain,clear,direct,straightforward"),
        ("power", "strength,force,capability,energy,speed"),
        ("page", "sheet,leaf,folio,spread,side"),
        ("text", "copy,prose,words,content,body,script"),
        ("graphic", "image,picture,illustration,diagram,figure,art"),
        ("style", "format,design,look,manner,appearance"),
        ("change", "alter,modify,adjust,transform,revise"),
        ("find", "locate,discover,search,seek,spot"),
        ("save", "store,keep,preserve,record,archive"),
        ("open", "load,launch,start,access,unlock"),
        ("print", "publish,output,produce,issue,press"),
        ("help", "assist,aid,guide,support,advise"),
        ("big", "large,wide,major,grand,broad"),
        ("small", "tiny,compact,little,minor,petite"),
        ("classic", "vintage,timeless,traditional,iconic,retro"),
        ("welcome", "greet,receive,embrace,hello"),
    ]
    with open(os.path.join(droot, "Thesaurus.dat"), "w") as f:
        for k, v in thes:
            f.write(f"{k}:{v}\n")


def pack_attr(font_id=0, size_pt=12, leading_pt=0, style_flags=0, pos=0, width_pct=100, case_mode=0, color_idx=0, oblique_pct=15):
    return struct.pack(">BBBBBBBBBB", font_id, size_pt, leading_pt, style_flags, pos, width_pct, case_mode, color_idx, oblique_pct, 0)


def pack_pfmt(left=0, right=5040, indent=0, hot=360, align=0, spacing=0, hyphen=0, pb=0, style_id=0, outline=0, tabs=()):
    hdr = struct.pack(">iiiiBBBBBBBB", left, right, indent, hot, align, spacing, hyphen, pb, style_id, outline, len(tabs), 0)
    tb = bytearray()
    for pos, al in tabs:
        tb += struct.pack(">iBB", pos, al, 0)
    return hdr + bytes(tb)


def _be16(data, off):
    return struct.unpack_from(">H", data, off)[0]


def _bes16(data, off):
    return struct.unpack_from(">h", data, off)[0]


def _be32(data, off):
    return struct.unpack_from(">I", data, off)[0]


def _sfnt_tables(data):
    nt = _be16(data, 4)
    tbl = {}
    for i in range(nt):
        o = 12 + i * 16
        tag = data[o:o + 4]
        off = _be32(data, o + 8)
        ln = _be32(data, o + 12)
        tbl[tag] = (off, ln)
    return tbl


def _cmap_lookup(data, cmap_off, cp):
    nt = _be16(data, cmap_off + 2)
    best = None
    for i in range(nt):
        eo = cmap_off + 4 + i * 8
        pid, eid, so = struct.unpack_from(">HHI", data, eo)
        if pid == 3 and eid in (1, 10):
            best = cmap_off + so
            if eid == 10:
                break
        elif pid == 0 and best is None:
            best = cmap_off + so
    if best is None:
        return 0
    fmt = _be16(data, best)
    if fmt == 4:
        seg_x2 = _be16(data, best + 6)
        segs = seg_x2 // 2
        end_base = best + 14
        start_base = end_base + seg_x2 + 2
        delta_base = start_base + seg_x2
        range_base = delta_base + seg_x2
        for i in range(segs):
            ec = _be16(data, end_base + i * 2)
            sc = _be16(data, start_base + i * 2)
            if sc <= cp <= ec:
                id_delta = _bes16(data, delta_base + i * 2)
                id_ro = _be16(data, range_base + i * 2)
                if id_ro == 0:
                    return (cp + id_delta) & 0xFFFF
                go = range_base + i * 2 + id_ro + (cp - sc) * 2
                gid = _be16(data, go)
                return (gid + id_delta) & 0xFFFF if gid else 0
    return 0


def _decode_simple_glyf(data, g_off, g_end):
    """Return list of contours, each a list of (on_curve, x, y)."""
    if g_end - g_off < 10:
        return []
    n_cont = _bes16(data, g_off)
    if n_cont <= 0:
        return []
    ends = [_be16(data, g_off + 10 + i * 2) for i in range(n_cont)]
    n_pts = ends[-1] + 1
    p = g_off + 10 + n_cont * 2
    inst_len = _be16(data, p)
    p += 2 + inst_len
    flags = []
    while len(flags) < n_pts:
        f = data[p]
        p += 1
        flags.append(f)
        if f & 0x08:
            rep = data[p]
            p += 1
            flags.extend([f] * rep)
    xs = [0] * n_pts
    cur = 0
    for i in range(n_pts):
        f = flags[i]
        if f & 0x02:
            d = data[p]; p += 1
            cur += d if (f & 0x10) else -d
        elif not (f & 0x10):
            cur += _bes16(data, p); p += 2
        xs[i] = cur
    ys = [0] * n_pts
    cur = 0
    for i in range(n_pts):
        f = flags[i]
        if f & 0x04:
            d = data[p]; p += 1
            cur += d if (f & 0x20) else -d
        elif not (f & 0x20):
            cur += _bes16(data, p); p += 2
        ys[i] = cur
    contours = []
    s = 0
    for e in ends:
        c = [(bool(flags[i] & 1), xs[i], ys[i]) for i in range(s, e + 1)]
        if c:
            contours.append(c)
        s = e + 1
    return contours


def _contours_to_cgi_cmds(contours, scale=1.0):
    """Encode contours to CGIF/CGI2 bytecode: 1=moveto, 2=lineto, 3=quadto, 4=close."""
    out = bytearray()
    ncmds = 0

    def q(v):
        iv = int(round(v * scale))
        return max(-32767, min(32767, iv))

    for c in contours:
        n = len(c)
        if n < 2:
            continue
        # Start on an on-curve point
        first_on = -1
        for i, pt in enumerate(c):
            if pt[0]:
                first_on = i
                break
        if first_on >= 0:
            pts = c[first_on:] + c[:first_on]
            sx, sy = pts[0][1], pts[0][2]
            rest = pts[1:]
        else:
            sx = (c[-1][1] + c[0][1]) * 0.5
            sy = (c[-1][2] + c[0][2]) * 0.5
            rest = c[:]
        out += struct.pack(">Bhh", 1, q(sx), q(sy))
        ncmds += 1
        i = 0
        m = len(rest)
        while i < m:
            on, x, y = rest[i]
            if on:
                out += struct.pack(">Bhh", 2, q(x), q(y))
                ncmds += 1
                i += 1
            else:
                if i + 1 < m:
                    on2, x2, y2 = rest[i + 1]
                    if on2:
                        out += struct.pack(">Bhhhh", 3, q(x), q(y), q(x2), q(y2))
                        ncmds += 1
                        i += 2
                    else:
                        mx, my = (x + x2) * 0.5, (y + y2) * 0.5
                        out += struct.pack(">Bhhhh", 3, q(x), q(y), q(mx), q(my))
                        ncmds += 1
                        i += 1
                else:
                    out += struct.pack(">Bhhhh", 3, q(x), q(y), q(sx), q(sy))
                    ncmds += 1
                    i += 1
        out += struct.pack(">B", 4)
        ncmds += 1
    return bytes(out), ncmds


def make_intellifont_from_ttf(ttf_path, out_type_path, out_otag_path, family="SoftTimes"):
    """Build a real Compugraphic Intellifont CGI2 v2 (.type) + Amiga .otag pair from a TTF."""
    with open(ttf_path, "rb") as f:
        data = f.read()
    tbl = _sfnt_tables(data)
    head_off, _ = tbl[b"head"]
    hhea_off, _ = tbl[b"hhea"]
    hmtx_off, _ = tbl[b"hmtx"]
    cmap_off, _ = tbl[b"cmap"]
    loca_off, _ = tbl[b"loca"]
    glyf_off, glyf_len = tbl[b"glyf"]

    upem = _be16(data, head_off + 18)
    loca_fmt = _bes16(data, head_off + 50)
    asc = _bes16(data, hhea_off + 4)
    desc = _bes16(data, hhea_off + 6)
    num_hmetrics = _be16(data, hhea_off + 34)
    scale = 1000.0 / float(upem) if upem else 1.0
    out_upem = 1000
    out_asc = int(round(asc * scale))
    out_desc = int(round(desc * scale))

    def get_loca(gid):
        if loca_fmt == 0:
            return _be16(data, loca_off + gid * 2) * 2
        return _be32(data, loca_off + gid * 4)

    def get_adv(gid):
        idx = min(gid, num_hmetrics - 1)
        return int(round(_be16(data, hmtx_off + idx * 4) * scale))

    # Extract ASCII 32..126
    entries = []
    cmd_blob = bytearray()
    glyphs = list(range(32, 127))
    hdr_sz = 20
    tbl_sz = len(glyphs) * 12
    data_base = hdr_sz + tbl_sz

    for cp in glyphs:
        gid = _cmap_lookup(data, cmap_off, cp)
        adv = get_adv(gid) if gid else 500
        g0 = get_loca(gid)
        g1 = get_loca(gid + 1)
        if g1 > g0 and glyf_off + g1 <= len(data):
            contours = _decode_simple_glyf(data, glyf_off + g0, glyf_off + g1)
            cmds, ncmds = _contours_to_cgi_cmds(contours, scale=scale)
        else:
            cmds, ncmds = b"", 0
        off = data_base + len(cmd_blob)
        cmd_blob += cmds
        entries.append((cp, adv, ncmds, off))

    # Classic serif kerning pairs (sorted by (lcp<<16)|rcp)
    kern_pairs = sorted([
        (ord('A'), ord('T'), -60),
        (ord('A'), ord('V'), -75),
        (ord('A'), ord('W'), -55),
        (ord('A'), ord('Y'), -75),
        (ord('F'), ord('a'), -30),
        (ord('F'), ord('o'), -30),
        (ord('P'), ord('A'), -50),
        (ord('T'), ord('a'), -50),
        (ord('T'), ord('e'), -45),
        (ord('T'), ord('o'), -55),
        (ord('T'), ord('r'), -35),
        (ord('V'), ord('A'), -75),
        (ord('V'), ord('o'), -45),
        (ord('W'), ord('A'), -55),
        (ord('W'), ord('e'), -35),
        (ord('W'), ord('o'), -35),
        (ord('Y'), ord('o'), -60),
    ], key=lambda k: (k[0] << 16) | k[1])

    kern_off = data_base + len(cmd_blob)
    kern_blob = bytearray()
    for lcp, rcp, val in kern_pairs:
        kern_blob += struct.pack(">HHh", lcp, rcp, val)

    hdr = struct.pack(">4sHhhHIHH", b"CGI2", out_upem, out_asc, out_desc,
                      len(entries), kern_off, len(kern_pairs), 0)
    tbl_blob = bytearray()
    for cp, adv, ncmds, off in entries:
        tbl_blob += struct.pack(">HhHHI", cp, adv, ncmds, 0, off)

    os.makedirs(os.path.dirname(out_type_path), exist_ok=True)
    with open(out_type_path, "wb") as f:
        f.write(hdr + bytes(tbl_blob) + bytes(cmd_blob) + bytes(kern_blob))

    # Write AmigaOS bullet.library-compatible .otag
    OTAG_ID = 0x80001001
    OT_INDIRECT = 0x00010000
    OT_FILEIDENT = 0x80000100
    OT_ENGINE = 0x80000101
    OT_FAMILY = 0x80000102
    OT_ISFIXED = 0x80000107

    s_eng = b"bullet\x00"
    s_fam = family.encode("latin1") + b"\x00"
    s_ref = os.path.basename(out_type_path).encode("latin1") + b"\x00"
    # Header (8) + 4 tags (32) + terminator (8) = 48 bytes
    str_base = 48
    off_eng = str_base
    off_fam = off_eng + len(s_eng)
    off_ref = off_fam + len(s_fam)
    total_sz = off_ref + len(s_ref)
    otag = bytearray()
    otag += struct.pack(">II", OTAG_ID, total_sz)
    otag += struct.pack(">II", OT_ENGINE | OT_INDIRECT, off_eng)
    otag += struct.pack(">II", OT_FAMILY | OT_INDIRECT, off_fam)
    otag += struct.pack(">II", OT_FILEIDENT | OT_INDIRECT, off_ref)
    otag += struct.pack(">II", OT_ISFIXED, 0)
    otag += struct.pack(">II", 0, 0)
    otag += s_eng + s_fam + s_ref
    with open(out_otag_path, "wb") as f:
        f.write(bytes(otag))


def _make_amiga_strike_hunk(family, ysize, src_ttf_path, proportional=True):
    """Build a genuine AmigaOS TYPE_LOADSEG Hunk bitmap font strike (DiskFontHeader DFH_ID=0x0F80)."""
    from PIL import Image, ImageDraw, ImageFont

    lo_ch, hi_ch = 32, 126
    nglyphs = (hi_ch - lo_ch + 1) + 1  # +1 for undefined glyph box
    # Scale PIL font size so ascent+descent fits neatly inside ysize pixels
    font_px = max(6, ysize - 1)
    fnt = ImageFont.truetype(src_ttf_path, font_px)
    asc, desc = fnt.getmetrics()
    if asc + desc > ysize and font_px > 6:
        font_px = max(6, int(font_px * ysize / float(asc + desc)))
        fnt = ImageFont.truetype(src_ttf_path, font_px)
        asc, desc = fnt.getmetrics()
    baseline = max(1, min(ysize - 1, asc))

    if not proportional:
        # Nominal fixed-pitch cell width
        cell_w = max(5, int(round(fnt.getlength("M"))))
        if ysize <= 8:
            cell_w = 8
    else:
        cell_w = max(4, int(round(fnt.getlength("n"))))

    glyph_imgs = []
    spaces = []
    kerns = []
    total_bits = 0

    for cp in range(lo_ch, hi_ch + 1):
        ch = chr(cp)
        adv = max(1, int(round(fnt.getlength(ch)))) if proportional else cell_w
        if ch == " ":
            im = Image.new("1", (1, ysize), 0)
            glyph_imgs.append(im)
            spaces.append(adv)
            kerns.append(0)
            total_bits += 1
            continue
        bb = fnt.getbbox(ch, anchor="ls")
        if bb is None:
            im = Image.new("1", (1, ysize), 0)
            glyph_imgs.append(im)
            spaces.append(adv)
            kerns.append(0)
            total_bits += 1
            continue
        bx0, by0, bx1, by1 = bb
        gw = max(1, bx1 - bx0)
        if not proportional:
            # Center glyph cleanly inside fixed cell_w
            im = Image.new("1", (cell_w, ysize), 0)
            dr = ImageDraw.Draw(im)
            gx = max(0, (cell_w - gw) // 2 - bx0)
            dr.text((gx, baseline), ch, fill=1, font=fnt, anchor="ls")
            glyph_imgs.append(im)
            spaces.append(cell_w)
            kerns.append(0)
            total_bits += cell_w
        else:
            im = Image.new("1", (gw, ysize), 0)
            dr = ImageDraw.Draw(im)
            dr.text((-bx0, baseline), ch, fill=1, font=fnt, anchor="ls")
            glyph_imgs.append(im)
            kern = bx0
            space = max(1, adv - kern)
            spaces.append(space)
            kerns.append(kern)
            total_bits += gw

    # Undefined glyph (small hollow rectangle)
    uw = max(4, cell_w - 1)
    uim = Image.new("1", (uw, ysize), 0)
    udr = ImageDraw.Draw(uim)
    udr.rectangle((0, max(0, baseline - ysize + 3), uw - 1, min(ysize - 1, baseline)), outline=1)
    glyph_imgs.append(uim)
    spaces.append(uw + 1 if proportional else cell_w)
    kerns.append(0)
    total_bits += uw

    # Row modulo must be even number of bytes (word-aligned)
    modulo = ((total_bits + 15) // 16) * 2
    char_data = bytearray(modulo * ysize)
    char_loc = bytearray()
    bit_cursor = 0
    for im in glyph_imgs:
        gw = im.width
        char_loc += struct.pack(">HH", bit_cursor, gw)
        px = im.load()
        for y in range(ysize):
            row_off = y * modulo
            for x in range(gw):
                if px[x, y]:
                    b = bit_cursor + x
                    char_data[row_off + (b >> 3)] |= (0x80 >> (b & 7))
        bit_cursor += gw

    flags = 0x62 if proportional else 0x42  # FPF_DISKFONT | FPF_DESIGNED [| FPF_PROPORTIONAL]
    bold_smear = 2 if ysize >= 18 else 1
    fname_raw = family.encode("latin1")[:31]
    fname_z = fname_raw + b"\x00"
    if len(fname_z) & 1:
        fname_z += b"\x00"

    # Build HUNK_CODE payload (MOVEQ #-1,D0; RTS + 106-byte DiskFontHeader + data)
    code = bytearray()
    code += struct.pack(">I", 0x70FF4E75)
    dfh_off = 4
    code += b"\x00" * 106
    name_off = len(code)
    code += fname_z
    if len(code) & 1:
        code += b"\x00"
    cd_off = len(code)
    code += char_data
    cl_off = len(code)
    code += char_loc
    cs_off = 0
    ck_off = 0
    if proportional:
        cs_off = len(code)
        code += b"".join(struct.pack(">h", max(-32767, min(32767, s))) for s in spaces)
        ck_off = len(code)
        code += b"".join(struct.pack(">h", max(-32767, min(32767, k))) for k in kerns)
    while len(code) & 3:
        code += b"\x00"

    # Populate DiskFontHeader at verified 68k offsets
    struct.pack_into(">HHI", code, dfh_off + 14, 0x0F80, 1, 0)
    code[dfh_off + 22:dfh_off + 22 + len(fname_raw)] = fname_raw
    # dfh_TF starts at dfh_off + 54; ln_Name is at +8 inside Node (+62 total)
    struct.pack_into(">I", code, dfh_off + 54 + 8, name_off)
    struct.pack_into(">HBBHHH", code, dfh_off + 74, ysize, 0, flags, cell_w, baseline, bold_smear)
    struct.pack_into(">BB", code, dfh_off + 86, lo_ch, hi_ch)
    struct.pack_into(">I", code, dfh_off + 88, cd_off)
    struct.pack_into(">H", code, dfh_off + 92, modulo)
    struct.pack_into(">I", code, dfh_off + 94, cl_off)
    struct.pack_into(">I", code, dfh_off + 98, cs_off)
    struct.pack_into(">I", code, dfh_off + 102, ck_off)

    code_longs = len(code) // 4
    relocs = [dfh_off + 54 + 8, dfh_off + 88, dfh_off + 94]
    if proportional:
        relocs.extend([dfh_off + 98, dfh_off + 102])

    hunk = bytearray()
    hunk += struct.pack(">IIIII", 0x000003F3, 0, 1, 0, 0)
    hunk += struct.pack(">I", code_longs)
    hunk += struct.pack(">II", 0x000003E9, code_longs)
    hunk += code
    hunk += struct.pack(">III", 0x000003EC, len(relocs), 0)
    for r in relocs:
        hunk += struct.pack(">I", r)
    hunk += struct.pack(">II", 0, 0x000003F2)
    return bytes(hunk), flags


def make_amiga_wb_font(font_dir, family, sizes, src_ttf_path, proportional=True):
    """Emit an Amiga .font FontContentsHeader plus Hunk DiskFont bitmap strikes."""
    fam_dir = os.path.join(font_dir, family)
    os.makedirs(fam_dir, exist_ok=True)
    entries = []
    for ysz in sizes:
        hunk_bytes, flags = _make_amiga_strike_hunk(family, ysz, src_ttf_path, proportional=proportional)
        with open(os.path.join(fam_dir, str(ysz)), "wb") as f:
            f.write(hunk_bytes)
        rel = f"{family}/{ysz}".encode("latin1")[:255].ljust(256, b"\x00")
        entries.append(rel + struct.pack(">HBB", ysz, 0, flags))
    fch = struct.pack(">HH", 0x0F00, len(entries)) + b"".join(entries)
    with open(os.path.join(font_dir, f"{family}.font"), "wb") as f:
        f.write(fch)


def build_fonts(font_dir):
    os.makedirs(font_dir, exist_ok=True)
    ttf_serif_src = "/usr/share/fonts/truetype/liberation/LiberationSerif-Regular.ttf"
    ttf_sans_src = "/usr/share/fonts/truetype/liberation/LiberationSans-Regular.ttf"
    ttf_mono_src = "/usr/share/fonts/truetype/liberation/LiberationMono-Regular.ttf"
    otf_src = "/usr/share/fonts/opentype/tlwg/Loma.otf"

    if os.path.exists(ttf_serif_src):
        shutil.copy2(ttf_serif_src, os.path.join(font_dir, "LiberationSerif.ttf"))
    if os.path.exists(ttf_sans_src):
        shutil.copy2(ttf_sans_src, os.path.join(font_dir, "LiberationSans.ttf"))
    if os.path.exists(otf_src):
        shutil.copy2(otf_src, os.path.join(font_dir, "Loma.otf"))

    if os.path.exists(ttf_serif_src):
        make_intellifont_from_ttf(
            ttf_serif_src,
            os.path.join(font_dir, "SoftTimes.type"),
            os.path.join(font_dir, "SoftTimes.otag"),
            family="SoftTimes",
        )

    # Authentic Amiga Intuition / Workbench bitmap fonts (.font + Hunk DiskFont strikes)
    mono_fallback = ttf_mono_src if os.path.exists(ttf_mono_src) else ttf_sans_src
    if os.path.exists(mono_fallback):
        make_amiga_wb_font(font_dir, "WBTopaz", [8, 11], mono_fallback, proportional=False)
    if os.path.exists(ttf_sans_src):
        make_amiga_wb_font(font_dir, "WBHelvetica", [11, 13, 18], ttf_sans_src, proportional=True)
    if os.path.exists(ttf_serif_src):
        make_amiga_wb_font(font_dir, "WBTimes", [11, 15, 24], ttf_serif_src, proportional=True)

    lic_text = (
        "AiWiter 1.0 Bundled Outline & Workbench Fonts - License Notices\n"
        "================================================================\n\n"
        "1. LiberationSerif.ttf & LiberationSans.ttf (TrueType)\n"
        "   Also used as outline/raster source for SoftTimes.type/.otag\n"
        "   (Intellifont CGI2 v2), WBHelvetica.font, WBTimes.font, and\n"
        "   WBTopaz.font (with LiberationMono-Regular.ttf when present).\n"
        "   Copyright (c) 2012 Red Hat, Inc. / Ascender Corporation.\n"
        "   Licensed under the SIL Open Font License, Version 1.1 (OFL-1.1).\n"
        "   https://scripts.sil.org/OFL\n\n"
        "2. Loma.otf (OpenType CFF)\n"
        "   Copyright (c) Thai Linux Working Group (TLWG).\n"
        "   Licensed under the GNU General Public License v2+ with Font Embedding Exception.\n"
        "   Documents embedding or referencing this font are not restricted by the GPL.\n"
    )
    with open(os.path.join(font_dir, "FONTS_LICENSE.txt"), "w") as f:
        f.write(lic_text)


def write_swrt(path, attrs, styles, sections, graphics=(), setup=None, fonts=()):
    if setup is None:
        setup = (6120, 7920, 0, 1, 0, 0, 540, 540, 540, 540, 300, 300, 240, 1)
    chunks = bytearray()
    chunks += b"SWRT"
    chunks += iff_chunk(b"FVER", b"AiWiter 1.0 (IFF:SWRT Amiga 68060)")
    pw, ph, land, cols, tp, fp, mt, mb, ml, mr, hh, fh, cg, fpn = setup
    docp = struct.pack(">iiBBBBiiiiiiii", pw, ph, land, cols, tp, fp, mt, mb, ml, mr, hh, fh, cg, fpn)
    chunks += iff_chunk(b"DOCP", docp)

    if fonts:
        fb = bytearray(struct.pack(">H", len(fonts)))
        for fid, fkind, fname, fpath in fonts:
            nb = fname.encode("latin1")[:47].ljust(48, b"\x00")
            pb = fpath.encode("latin1")[:191].ljust(192, b"\x00")
            fb += struct.pack(">BB", fid, fkind) + nb + pb
        chunks += iff_chunk(b"FONT", bytes(fb))

    styl = bytearray(struct.pack(">H", len(styles)))
    for name, attr_b, pfmt_b in styles:
        nb = name.encode("latin1")[:31].ljust(32, b"\x00")
        styl += nb + attr_b + pfmt_b
    chunks += iff_chunk(b"STYL", bytes(styl))

    at = bytearray(struct.pack(">H", len(attrs)))
    for a in attrs:
        at += a
    chunks += iff_chunk(b"ATTR", bytes(at))

    for sidx, paras in enumerate(sections):
        sb = bytearray(struct.pack(">BBI", sidx, 0, len(paras)))
        for pfmt_b, text, aids in paras:
            raw_t = text.encode("latin1")
            sb += pfmt_b + struct.pack(">I", len(raw_t)) + raw_t + bytes(aids)
        chunks += iff_chunk(b"SECT", bytes(sb))

    for g in graphics:
        (gtype, pg, filled, arrow, locked, lw, sc, fc, gx, gy, gw, gh, zo, ilbm_path, ilbm_raw) = g
        gb = struct.pack(">BbBBBBBBiiiiiiiii",
            gtype, pg, filled, arrow, locked, lw, sc, fc,
            gx, gy, gw, gh, zo, 0, 0, 0, 0)
        pb = ilbm_path.encode("latin1")[:255].ljust(256, b"\x00")
        gb += pb + struct.pack(">I", len(ilbm_raw)) + ilbm_raw
        chunks += iff_chunk(b"GRFX", gb)

    data = iff_chunk(b"FORM", bytes(chunks))
    os.makedirs(os.path.dirname(path), exist_ok=True)
    with open(path, "wb") as f:
        f.write(data)


def default_styles():
    return [
        ("No Style",  pack_attr(0, 12, 0, 0), pack_pfmt(style_id=0)),
        ("Body Text", pack_attr(0, 12, 0, 0), pack_pfmt(indent=240, align=3, style_id=1)),
        ("Headline",  pack_attr(1, 22, 0, 1, color_idx=1), pack_pfmt(align=1, style_id=2)),
        ("Subhead 1", pack_attr(1, 16, 0, 1), pack_pfmt(style_id=3)),
        ("Subhead 2", pack_attr(0, 14, 0, 3), pack_pfmt(style_id=4)),
        ("Outline 1", pack_attr(1, 14, 0, 1), pack_pfmt(left=0, style_id=5, outline=1)),
        ("Outline 2", pack_attr(1, 12, 0, 1), pack_pfmt(left=360, style_id=6, outline=2)),
        ("Outline 3", pack_attr(1, 10, 0, 0), pack_pfmt(left=720, style_id=7, outline=3)),
        ("Outline 4", pack_attr(1, 8,  0, 0), pack_pfmt(left=1080, style_id=8, outline=4)),
    ]


def main():
    root = sys.argv[1] if len(sys.argv) > 1 else "support"
    sail_raw = make_sailboat_ilbm(os.path.join(root, "ClipArt", "Sailboat.iff"))
    make_boing_ilbm(os.path.join(root, "ClipArt", "AmigaCheck.iff"))
    make_dictionaries(os.path.join(root, "Dictionaries"))
    build_fonts(os.path.join(root, "Fonts"))

    # Portable FONT table (matched by name in fw_load_swrt regardless of scan order)
    doc_fonts = [
        (0, 0, "SoftSerif",        ""),
        (1, 0, "SoftSans",         ""),
        (2, 0, "Topaz",            ""),
        (3, 0, "Courier",          ""),
        (4, 1, "Liberation Sans",  "Fonts/LiberationSans.ttf"),
        (5, 2, "Loma",             "Fonts/Loma.otf"),
        (6, 3, "SoftTimes",        "Fonts/SoftTimes.otag"),
        (7, 1, "Liberation Serif", "Fonts/LiberationSerif.ttf"),
        (8, 5, "WBHelvetica",      "Fonts/WBHelvetica.font"),
        (9, 5, "WBTimes",          "Fonts/WBTimes.font"),
        (10, 5, "WBTopaz",         "Fonts/WBTopaz.font"),
    ]

    attrs = [
        pack_attr(6, 12, 0, 0, color_idx=0),  # 0: Body Intellifont SoftTimes 12
        pack_attr(4, 22, 0, 1, color_idx=1),  # 1: Headline TTF Liberation Sans 22 Bold Blue
        pack_attr(5, 14, 0, 3, color_idx=0),  # 2: Subhead OTF Loma 14 Bold Italic
        pack_attr(7, 12, 0, 1, color_idx=2),  # 3: Bold Red accent TTF Liberation Serif
        pack_attr(7, 10, 0, 2, color_idx=6),  # 4: Header/Footer italic grey TTF
        pack_attr(7, 11, 0, 4, color_idx=1),  # 5: Underlined blue TTF Liberation Serif
    ]
    styles = default_styles()

    p_head = "Welcome to AiWiter 1.0"
    p_sub  = "Amiga 68060 Word Processor"
    p_b1   = ("AiWiter is a native Motorola 68060 word processor combining "
              "window-attached menus and configurable top toolbars via "
              "toolbar.library v47 with full WYSIWYG page layout, rulers, "
              "styles, graphics, spell checking, and ARexx scripting.")
    p_b2   = ("Key features include anti-aliased TrueType, OpenType CFF, and "
              "Intellifont typography with kerning, 25%-400% scaling with Fit "
              "modes, PDF 1.4 export, Word .docx and enhanced RTF save, "
              "PostScript Level 2, IFF ILBM clip art, and CSV mail merge.")
    p_b3   = ("Try dragging the ruler markers, opening Fonts from the Text menu, "
              "inserting clip art from the ClipArt drawer, or running the built-in "
              "Speller and Thesaurus from the Extras menu.")
    p_b4   = "Created: \x01DATE\x02  |  Time: \x01TIME\x02  |  Page \x01PAGE\x02"

    body = [
        (pack_pfmt(align=1, style_id=2), p_head, [1] * len(p_head)),
        (pack_pfmt(align=1, style_id=4), p_sub, [2] * len(p_sub)),
        (pack_pfmt(align=0, style_id=0), "", []),
        (pack_pfmt(left=2280, right=5040, align=0, style_id=1), p_b1, [0] * len(p_b1)),
        (pack_pfmt(align=0, style_id=0), "", []),
        (pack_pfmt(left=2280, right=5040, align=0, style_id=1), p_b2, [0] * len(p_b2)),
        (pack_pfmt(align=0, style_id=0), "", []),
        (pack_pfmt(align=0, style_id=0), p_b3, [0] * len(p_b3)),
        (pack_pfmt(align=0, style_id=0), "", []),
        (pack_pfmt(align=1, style_id=0), p_b4, [5] * len(p_b4)),
    ]
    hdr_txt = "AiWiter 1.0  -  Amiga 68060 Word Processor"
    ftr_txt = "AmigaOS 3.1+ MC68060 / TTF + OTF + IF + WB Fonts       Page \x01PAGE\x02"
    header = [(pack_pfmt(align=1), hdr_txt, [4] * len(hdr_txt))]
    footer = [(pack_pfmt(align=1), ftr_txt, [4] * len(ftr_txt))]
    empty  = [(pack_pfmt(), "", [])]

    gfx = [
        # Embedded Sailboat IFF ILBM on left of upper body paragraphs
        (5, 0, 0, 0, 0, 1, 0, 7, 560, 1600, 2000, 1750, 1, "ClipArt/Sailboat.iff", sail_raw),
        # Decorative blue horizontal rule beneath subhead
        (1, 0, 0, 0, 0, 2, 1, 7, 560, 1390, 5000, 0, 2, "", b""),
    ]
    write_swrt(os.path.join(root, "Documents", "Welcome.fw"), attrs, styles, [body, empty, empty, header, footer], gfx, fonts=doc_fonts)

    # FontShowcase.fw - showcases TTF, OTF CFF, Intellifont, Workbench (.font), and Topaz side by side
    fs_attrs = [
        pack_attr(4, 22, 0, 1, color_idx=1),  # 0: TTF Sans 22 Bold Blue (title)
        pack_attr(4, 10, 0, 2, color_idx=6),  # 1: TTF Sans 10 Italic Grey (label)
        pack_attr(7, 16, 0, 0, color_idx=0),  # 2: TTF Serif 16 Regular
        pack_attr(7, 11, 0, 1, color_idx=2),  # 3: TTF Serif 11 Bold Red
        pack_attr(5, 16, 0, 0, color_idx=0),  # 4: OTF CFF Loma 16 Regular
        pack_attr(5, 11, 0, 2, color_idx=3),  # 5: OTF CFF Loma 11 Italic Green
        pack_attr(6, 16, 0, 0, color_idx=0),  # 6: Intellifont SoftTimes 16 Regular
        pack_attr(6, 11, 0, 0, color_idx=4),  # 7: Intellifont SoftTimes 11 Purple
        pack_attr(2, 10, 0, 0, color_idx=0),  # 8: Amiga Topaz 10 Bitmap
        pack_attr(6, 15, 0, 1, color_idx=0),  # 9: Intellifont Kerning demo 15pt Bold
        pack_attr(4, 11, 0, 4, color_idx=1),  # 10: TTF Sans 11 Underlined Blue
        pack_attr(7, 10, 0, 2, color_idx=6),  # 11: Header/Footer italic grey TTF
        pack_attr(8, 13, 0, 0, color_idx=0),  # 12: WBHelvetica 13pt exact strike
        pack_attr(8, 18, 0, 1, color_idx=1),  # 13: WBHelvetica 18pt Bold Blue
        pack_attr(9, 15, 0, 0, color_idx=0),  # 14: WBTimes 15pt exact strike
        pack_attr(10, 11, 0, 0, color_idx=3), # 15: WBTopaz 11pt fixed-pitch Green
    ]
    fs_header = [(pack_pfmt(align=1), hdr_txt, [11] * len(hdr_txt))]
    fs_footer = [(pack_pfmt(align=1), ftr_txt, [11] * len(ftr_txt))]
    fs_lines = [
        (pack_pfmt(align=1, style_id=2), "Font Engine Showcase", 0),
        (pack_pfmt(align=1, style_id=0), "TrueType  |  OpenType CFF  |  Intellifont  |  Workbench (.font)  |  Bitmap", 1),
        (pack_pfmt(align=0, style_id=0), "", 1),
        (pack_pfmt(align=0, style_id=0), "[TTF] TrueType: Liberation Serif (glyf + loca + kern)", 1),
        (pack_pfmt(align=0, style_id=0), "The quick brown fox jumps over the lazy dog.", 2),
        (pack_pfmt(align=0, style_id=0), "Smooth 4x4 supersampled anti-aliasing at 68060 speed!", 3),
        (pack_pfmt(align=0, style_id=0), "", 1),
        (pack_pfmt(align=0, style_id=0), "[OTF] OpenType CFF: Loma (Type 2 CharStrings)", 1),
        (pack_pfmt(align=0, style_id=0), "Sphinx of black quartz, judge my vow. 0123456789", 4),
        (pack_pfmt(align=0, style_id=0), "Cubic Bezier curves flattened cleanly with integer math.", 5),
        (pack_pfmt(align=0, style_id=0), "", 1),
        (pack_pfmt(align=0, style_id=0), "[IF] Compugraphic Intellifont: SoftTimes (CGI2 + .otag)", 1),
        (pack_pfmt(align=0, style_id=0), "AmigaOS bullet.library v39+ ready outline typography.", 6),
        (pack_pfmt(align=0, style_id=0), "Kerning: AVATAR  WAVE  To  Tr  Ta  We  Yo", 9),
        (pack_pfmt(align=0, style_id=0), "Portable across Amiga 68060 and host preview builds.", 7),
        (pack_pfmt(align=0, style_id=0), "", 1),
        (pack_pfmt(align=0, style_id=0), "[WB] Amiga Intuition / Workbench Fonts (.font + diskfont)", 1),
        (pack_pfmt(align=0, style_id=0), "WBHelvetica 13pt: Crisp 1:1 native DiskFont strike.", 12),
        (pack_pfmt(align=0, style_id=0), "WBHelvetica 18pt Bold (Workbench Sans)", 13),
        (pack_pfmt(align=0, style_id=0), "WBTimes 15pt: Classic proportional serif disk font.", 14),
        (pack_pfmt(align=0, style_id=0), "WBTopaz 11pt: Fixed-pitch 0123456789 ABCD EFGH", 15),
        (pack_pfmt(align=0, style_id=0), "", 1),
        (pack_pfmt(align=0, style_id=0), "[BMP] Built-in Bitmap Fallback: Topaz", 1),
        (pack_pfmt(align=0, style_id=0), "Built-in Topaz 8x8 compatibility retained.", 8),
        (pack_pfmt(align=0, style_id=0), "", 1),
        (pack_pfmt(align=1, style_id=0), "Text -> Font Picker... / Workbench Font... (R-Amiga+-) / Open Font...", 10),
    ]
    fs_body = [(pf, txt, [aid] * len(txt)) for pf, txt, aid in fs_lines]
    # Compute exact divider rule Y positions from paragraph line heights (body_y=840, single=1.3*max_pt*10)
    def _lh(aid, text):
        pt = max(12, fs_attrs[aid][1]) if text else 12
        return pt * 13
    y_acc = 840
    fs_gfx = []
    rule_idx = 0
    for pf, txt, aid in fs_lines:
        lh = _lh(aid, txt)
        if txt == "" and rule_idx < 5:
            r_col = 1 if rule_idx == 0 else 6
            r_lw = 2 if rule_idx == 0 else 1
            fs_gfx.append((1, 0, 0, 0, 0, r_lw, r_col, 7, 540, y_acc + lh // 2, 5040, 0, rule_idx + 1, "", b""))
            rule_idx += 1
        y_acc += lh
    write_swrt(os.path.join(root, "Documents", "FontShowcase.fw"), fs_attrs, styles, [fs_body, empty, empty, fs_header, fs_footer], fs_gfx, fonts=doc_fonts)

    # BusinessLetter.fw
    bl_lines = [
        "123 Amiga Way",
        "Workbench Valley, CA 94000",
        "\x01DATE\x02",
        "",
        "Dear Friend,",
        "",
        "Thank you for trying AiWiter 1.0 on your Motorola 68060 Amiga. This sample business letter demonstrates crisp proportional text, margins, headers, footers, and PostScript export.",
        "",
        "Sincerely,",
        "The AiWiter Team",
    ]
    bl_body = [(pack_pfmt(align=0), t, [0] * len(t)) for t in bl_lines]
    write_swrt(os.path.join(root, "Documents", "BusinessLetter.fw"), attrs, styles, [bl_body, empty, empty, header, footer], fonts=doc_fonts)

    # MailMergeTemplate.fw + Contacts.csv
    mm_lines = [
        "Date: \x01DATE\x02",
        "To: \x01MERGE:Name\x02",
        "City: \x01MERGE:City\x02",
        "",
        "Dear \x01MERGE:FirstName\x02,",
        "",
        "We are pleased to invite you to the \x01MERGE:Event\x02 on your Amiga \x01MERGE:Model\x02!",
        "",
        "Best regards,",
        "AiWiter Mail Merge",
    ]
    mm_body = [(pack_pfmt(align=0), t, [0] * len(t)) for t in mm_lines]
    write_swrt(os.path.join(root, "Documents", "MailMergeTemplate.fw"), attrs, styles, [mm_body, empty, empty, empty, empty], fonts=doc_fonts)

    with open(os.path.join(root, "Documents", "Contacts.csv"), "w") as f:
        f.write("Name,FirstName,City,Event,Model\n")
        f.write("Alice Mercer,Alice,London,Amiga Meetup,A1200/060\n")
        f.write("Bob Vance,Bob,Berlin,Retro Expo,A4000/060\n")
        f.write("Carol Lin,Carol,San Jose,Workshop,A3000/060\n")

    # UKSpellDemo.fw - demonstrates live and manual inline UK English spell checking
    uk_lines = [
        (pack_pfmt(align=1, style_id=2), "UK English Spell Checker Demo", 1),
        (pack_pfmt(align=1, style_id=4), "Live (While Working) & Manual (After Working) Modes", 2),
        (pack_pfmt(align=0, style_id=0), "", 0),
        (pack_pfmt(align=0, style_id=0), "Valid UK English (no red underlines):", 3),
        (pack_pfmt(align=0, style_id=0), "Our favourite organisation in the city centre chose a grey and blue colour scheme whilst travelling to the theatre programme.", 0),
        (pack_pfmt(align=0, style_id=0), "", 0),
        (pack_pfmt(align=0, style_id=0), "Typos & US-only spellings (underlined in red):", 3),
        (pack_pfmt(align=0, style_id=0), "This line has teh speling mistke and US spellings like color, center, organize, favorite, gray, and recieve.", 0),
        (pack_pfmt(align=0, style_id=0), "", 0),
        (pack_pfmt(align=0, style_id=0), "How to switch modes:", 3),
        (pack_pfmt(align=0, style_id=0), "Toggle Extras -> Live Spell Check (UK) for live checking while working, or use Extras -> Check Spelling Inline / Speller (F7) after working.", 0),
        (pack_pfmt(align=0, style_id=0), "", 0),
        (pack_pfmt(align=0, style_id=0), "You can also click the UK:Live / UK:Man / UK:Chk badge on the status bar.", 5),
    ]
    uk_body = [(pf, txt, [aid] * len(txt)) for pf, txt, aid in uk_lines]
    write_swrt(os.path.join(root, "Documents", "UKSpellDemo.fw"), attrs, styles, [uk_body, empty, empty, header, footer], fonts=doc_fonts)

    # ARexx macro scripts
    arexx_dir = os.path.join(root, "ARexx")
    os.makedirs(arexx_dir, exist_ok=True)
    macros = {
        "AMacro_1.rexx": "/* Insert Dated Signature */\nADDRESS 'AIWITER.1'\nNEWLINE\nTYPE \"Signed on \"\nINSERTDATE\nNEWLINE\nTYPE \"-- Amiga 68060 User\"\n",
        "AMacro_2.rexx": "/* Format Headline */\nADDRESS 'AIWITER.1'\nAPPLYSTYLE Headline\nALIGN CENTER\n",
        "AMacro_3.rexx": "/* Export PostScript */\nADDRESS 'AIWITER.1'\nEXPORTPS output.ps\n",
        "AMacro_4.rexx": "/* Document Statistics */\nADDRESS 'AIWITER.1'\nSTATISTICS\n",
        "AMacro_5.rexx": "/* Run Spell Check */\nADDRESS 'AIWITER.1'\nSPELLCHECK\n",
    }
    for name, content in macros.items():
        with open(os.path.join(arexx_dir, name), "w") as f:
            f.write(content)

    # Default Prefs
    prefs_dir = os.path.join(root, "Prefs")
    os.makedirs(prefs_dir, exist_ok=True)
    with open(os.path.join(prefs_dir, "AiWiter.prefs"), "w") as f:
        f.write("# AiWiter 1.0 Preferences\n")
        f.write("UNITS=0\nRULER_MODE=2\nSHOW_GUIDES=1\nSHOW_TB_ACTION=1\nSHOW_TB_FORMAT=1\nSHOW_TB_DRAW=1\nTABBED_TOOLBARS=0\nLIVE_SPELL=1\nMAKE_BACKUP=1\n")
        f.write("NO_ICON=0\nAUTO_SUGGEST=1\nHYPHEN_DEFAULT=0\nASCII_WRAP=72\n")
        f.write("DOCDRAWER=Documents\nGFXDRAWER=ClipArt\nMACRODRAWER=ARexx\nFONTDRAWER=Fonts\n")

    print(f"Generated AiWiter support assets under {root}/")


if __name__ == "__main__":
    main()
