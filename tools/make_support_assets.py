#!/usr/bin/env python3
"""Generate clean-room FinalWritter support files:
- Big-endian IFF FORM ILBM clip art (Sailboat.iff, AmigaCheck.iff)
- Dictionaries (English.dict, User.dict, Thesaurus.dat)
- Sample IFF FORM SWRT documents (Welcome.fw, BusinessLetter.fw, MailMergeTemplate.fw) + Contacts.csv
- ARexx scripts (AMacro_1.rexx .. AMacro_5.rexx)
- Default Prefs/FinalWritter.prefs
"""
import math
import os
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
    """Crisp 160x140 sailboat paying tribute to SoftWood Final Copy II R2 screenshot."""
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

    # Mast (slightly tilted like Final Copy II action sailboat!)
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
        "final","finalcopy","finalwritter","finalwriter","find","first","fixed","flow","font",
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
        "small","soft","softsans","softserif","software","softwood","sort","space","spaced",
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
    words.update(base_words)
    for sys_dict in ("/usr/share/dict/words", "/usr/share/dict/american-english"):
        if os.path.exists(sys_dict):
            with open(sys_dict, "r", encoding="latin1", errors="ignore") as f:
                count = 0
                for line in f:
                    w = line.strip().lower()
                    if 2 <= len(w) <= 14 and w.isalpha() and w.isascii():
                        if count % 25 == 0:
                            words.add(w)
                        count += 1
            break
    with open(os.path.join(droot, "English.dict"), "w") as f:
        for w in sorted(words):
            f.write(w + "\n")
    with open(os.path.join(droot, "User.dict"), "w") as f:
        f.write("# FinalWritter User Dictionary\namigaos\nfinalwritter\nrtg\naga\ncybergraphx\n")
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


def write_swrt(path, attrs, styles, sections, graphics=(), setup=None):
    if setup is None:
        setup = (6120, 7920, 0, 1, 0, 0, 540, 540, 540, 540, 300, 300, 240, 1)
    chunks = bytearray()
    chunks += b"SWRT"
    chunks += iff_chunk(b"FVER", b"FinalWritter 1.0 (IFF:SWRT Amiga 68060)")
    pw, ph, land, cols, tp, fp, mt, mb, ml, mr, hh, fh, cg, fpn = setup
    docp = struct.pack(">iiBBBBiiiiiiii", pw, ph, land, cols, tp, fp, mt, mb, ml, mr, hh, fh, cg, fpn)
    chunks += iff_chunk(b"DOCP", docp)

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

    attrs = [
        pack_attr(0, 12, 0, 0, color_idx=0),  # 0: Body SoftSerif 12
        pack_attr(1, 22, 0, 1, color_idx=1),  # 1: Headline SoftSans 22 Bold Blue
        pack_attr(1, 14, 0, 3, color_idx=0),  # 2: Subhead SoftSans 14 Bold Italic
        pack_attr(0, 12, 0, 1, color_idx=2),  # 3: Bold Red accent
        pack_attr(0, 10, 0, 2, color_idx=6),  # 4: Header/Footer italic grey
        pack_attr(0, 12, 0, 4, color_idx=1),  # 5: Underlined blue
    ]
    styles = default_styles()

    p_head = "Welcome to FinalWritter 1.0"
    p_sub  = "Amiga 68060 Word Processor (Final Copy II Edition)"
    p_b1   = ("FinalWritter is a clean-room Motorola 68060 word processor modeled on "
              "SoftWood's classic Final Copy II. It combines window-attached menus and "
              "docked icon toolbars via toolbar.library v47 with full WYSIWYG page "
              "layout, rulers, styles, graphics, spell checking, and ARexx scripting.")
    p_b2   = ("Key features include proportional SoftSerif and SoftSans typography, "
              "four paragraph justifications, four line spacings, custom tab stops, "
              "snaking columns, master pages, embedded IFF ILBM clip art, PostScript "
              "Level 2 export, RTF output, and CSV mail merge.")
    p_b3   = ("Try dragging the ruler markers, switching between Body, L-Master, and "
              "R-Master views, inserting clip art from the ClipArt drawer, or running "
              "the built-in Speller and Thesaurus from the Extras menu.")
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
    hdr_txt = "FinalWritter 1.0  -  SoftWood Final Copy II Tribute"
    ftr_txt = "AmigaOS 3.1+ MC68060 / toolbar.library v47       Page \x01PAGE\x02"
    header = [(pack_pfmt(align=1), hdr_txt, [4] * len(hdr_txt))]
    footer = [(pack_pfmt(align=1), ftr_txt, [4] * len(ftr_txt))]
    empty  = [(pack_pfmt(), "", [])]

    gfx = [
        # Embedded Sailboat IFF ILBM on left of upper body paragraphs (matching Final Copy II screenshot!)
        (5, 0, 0, 0, 0, 1, 0, 7, 560, 1600, 2000, 1750, 1, "ClipArt/Sailboat.iff", sail_raw),
        # Decorative blue horizontal rule beneath subhead
        (1, 0, 0, 0, 0, 2, 1, 7, 560, 1390, 5000, 0, 2, "", b""),
    ]
    write_swrt(os.path.join(root, "Documents", "Welcome.fw"), attrs, styles, [body, empty, empty, header, footer], gfx)

    # BusinessLetter.fw
    bl_lines = [
        "123 Amiga Way",
        "Workbench Valley, CA 94000",
        "\x01DATE\x02",
        "",
        "Dear Friend,",
        "",
        "Thank you for trying FinalWritter 1.0 on your Motorola 68060 Amiga. This sample business letter demonstrates crisp proportional text, margins, headers, footers, and PostScript export.",
        "",
        "Sincerely,",
        "The FinalWritter Team",
    ]
    bl_body = [(pack_pfmt(align=0), t, [0] * len(t)) for t in bl_lines]
    write_swrt(os.path.join(root, "Documents", "BusinessLetter.fw"), attrs, styles, [bl_body, empty, empty, header, footer])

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
        "FinalWritter Mail Merge",
    ]
    mm_body = [(pack_pfmt(align=0), t, [0] * len(t)) for t in mm_lines]
    write_swrt(os.path.join(root, "Documents", "MailMergeTemplate.fw"), attrs, styles, [mm_body, empty, empty, empty, empty])

    with open(os.path.join(root, "Documents", "Contacts.csv"), "w") as f:
        f.write("Name,FirstName,City,Event,Model\n")
        f.write("Alice Mercer,Alice,London,Amiga Meetup,A1200/060\n")
        f.write("Bob Vance,Bob,Berlin,Retro Expo,A4000/060\n")
        f.write("Carol Lin,Carol,San Jose,Workshop,A3000/060\n")

    # ARexx macro scripts
    arexx_dir = os.path.join(root, "ARexx")
    os.makedirs(arexx_dir, exist_ok=True)
    macros = {
        "AMacro_1.rexx": "/* Insert Dated Signature */\nADDRESS 'FINALWRITTER.1'\nNEWLINE\nTYPE \"Signed on \"\nINSERTDATE\nNEWLINE\nTYPE \"-- Amiga 68060 User\"\n",
        "AMacro_2.rexx": "/* Format Headline */\nADDRESS 'FINALWRITTER.1'\nAPPLYSTYLE Headline\nALIGN CENTER\n",
        "AMacro_3.rexx": "/* Export PostScript */\nADDRESS 'FINALWRITTER.1'\nEXPORTPS output.ps\n",
        "AMacro_4.rexx": "/* Document Statistics */\nADDRESS 'FINALWRITTER.1'\nSTATISTICS\n",
        "AMacro_5.rexx": "/* Run Spell Check */\nADDRESS 'FINALWRITTER.1'\nSPELLCHECK\n",
    }
    for name, content in macros.items():
        with open(os.path.join(arexx_dir, name), "w") as f:
            f.write(content)

    # Default Prefs
    prefs_dir = os.path.join(root, "Prefs")
    os.makedirs(prefs_dir, exist_ok=True)
    with open(os.path.join(prefs_dir, "FinalWritter.prefs"), "w") as f:
        f.write("# FinalWritter 1.0 Preferences\n")
        f.write("UNITS=0\nRULER_MODE=2\nSHOW_GUIDES=1\nMAKE_BACKUP=1\n")
        f.write("NO_ICON=0\nAUTO_SUGGEST=1\nHYPHEN_DEFAULT=0\nASCII_WRAP=72\n")
        f.write("DOCDRAWER=Documents\nGFXDRAWER=ClipArt\nMACRODRAWER=ARexx\nFONTDRAWER=FONTS:\n")

    print(f"Generated FinalWritter support assets under {root}/")


if __name__ == "__main__":
    main()
