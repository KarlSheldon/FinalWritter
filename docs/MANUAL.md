# FinalWritter 1.0 — User Manual

Clean-room Motorola 68060 Amiga word processor modeled on SoftWood's **Final Copy II**.

## 1. User Interface & `toolbar.library` v47.1

On AmigaOS systems providing `toolbar.library` v47.1 (such as Ai-X / AmigaOS68k), FinalWritter attaches all 8 pull-down menus directly to the document window chrome (`TB_SetWindowMenu`) and docks two native icon strips:

- **Top Action Strip (`TB_DOCK_TOP`)**: New, Open, Save, Print | Cut, Copy, Paste, Undo | Bold, Italic, Underline | Find, Speller, Zoom Out, Zoom In.
- **Left Drawing Palette (`TB_DOCK_LEFT`)**: Text I-beam, Select Graphic, Line, Ortho-Line, Box, Oval, Crop | Insert ILBM, Bring Front, Send Back | Page Setup.

If `toolbar.library` is not installed, FinalWritter gracefully retains standard Intuition/GadTools pull-down menus and draws identical 3D-beveled Top and Left toolbars inside the window client area.

### Command Strip
Always shown beneath the top toolbar:
- **Style**, **Font** (opens **Font Picker** listing all built-in bitmap and loaded TrueType/OpenType CFF/Intellifont faces), **Point Size** (8–36 pt)
- **Style toggles**: `P` (Plain), `B` (Bold), `I` (Italic), `U` (Underline)
- **Justification**: Left, Center, Right, Full
- **Line Spacing**: Single (`1`), `1½`, Double (`2`), Variable (`V`)
- **Tab Stop Alignment**: Left (`L`), Right (`R`), Center (`C`), Decimal (`D`)
- **Hyphenation** toggle (`H`)
- **Section Selectors**: `Body`, `LM` (Left Master), `RM` (Right Master)
- **Ruler Mode** cycle (`Rul`: None → Top → Top+Side)

### Rulers & Status Bar
- Click anywhere along the **Horizontal Ruler** to place a tab stop using the active alignment (`L`/`R`/`C`/`D`).
- The **Status Bar** displays `Ln` (vertical inches), `Pos` (horizontal inches), first/prev/next/last page buttons (`|<`, `<`, `>`, `>|`), current `Page X/Y` (click to Go To Page), word count (`W:N`), interactive zoom controls (`[-]` `[100%]` `[+]` `[Fit/FW/FP]`, click zoom percentage to reset 100%, click `Fit` to cycle Fit Width → Fit Page → 100%), optional DPI badge when non-72 DPI, and status messages.
- **Display Scaling**: Zoom spans 25%–400% with stepped Zoom In/Out, Fit Page Width, Fit Whole Page, proportional H/V scrollbars, pure-integer 16.8 bilinear ILBM scaling, and DPI/aspect correction (72/96/120/144 DPI plus AGA non-laced 72×36). Configure in **Project → Preferences** (`Screen DPI`), CLI (`--zoom`, `--dpi`), ARexx (`VIEW`, `DPI`), or ToolTypes (`ZOOM=`, `DPI=`).

### Outline Fonts (`Fonts/` Drawer)
FinalWritter natively renders anti-aliased **TrueType (`.ttf`/`.ttc`)**, **OpenType CFF (`.otf`)**, and **Compugraphic Intellifont (`.otag` + `CGIF`/`CGI2` `.type`, plus AmigaOS `bullet.library` v39+ bridge)** fonts inside documents using 24.8 fixed-point 4×4 supersampled rasterization and pair kerning. Bundled fonts live in `Fonts/` (see `Fonts/FONTS_LICENSE.txt`) and are demonstrated in `Documents/FontShowcase.fw`. Use **Text → Open Font…** (`R-Amiga+=`) or **Text → Font Picker…** to load or apply fonts.

## 2. Menus Reference

| Menu | Commands |
| --- | --- |
| **Project** | New, Open, Save (extension-aware), Save As, Save As DOCX…, Save As RTF…, Export PDF…, Export ASCII/FTXT/PS, Print, Print Merge, Page Setup, Preferences, About, Quit |
| **Edit** | Undo, Cut, Copy, Paste, Clear, Select All, Insert Date/Time/Page #/Merge Field, Update Date/Time, Copy Ruler, Paste Ruler |
| **Page** | Fit Page Width, Fit Whole Page, View 25%–400%, Insert/Remove Page Break, Go To Page, Body/Left Master/Right Master/Header/Footer, Cycle Rulers |
| **Text** | Open Font…, Font Picker…, SoftSerif/SoftSans/Topaz/Courier, Normal/Bold/Italic/Underline/StrikeThru, Type Specs, Paragraph & Tabs |
| **Graphics** | Insert ILBM, Settings, Bring To Front, Send To Back, Lock, Unlock, Delete Object |
| **Extras** | Find, Replace, Speller, Thesaurus, Sort Ascending/Descending, Statistics, Help (`F1`) |
| **Styles** | Define, No Style, Body Text, Headline, Subhead 1, Subhead 2, Promote/Demote Outline |
| **ARexx** | Other…, `AMacro_1`–`AMacro_5` |

## 3. Supported File Formats

- **IFF `FORM SWRT`** (`.fw`): Native big-endian format storing `FVER`, `DOCP`, `FONT` (portable font table with name/path remapping), `STYL`, `ATTR`, `SECT` (Body, Left/Right Master, Header, Footer), and `GRFX` (vector objects + embedded raw IFF ILBM).
- **PDF 1.4** (`.pdf`): Native vector & raster PDF writer with exact `xref` table, Base-14 Type 1 fonts (`WinAnsiEncoding`), full justification/kerning, shapes (lines/arrowheads, boxes, cubic-Bezier ovals), and 24-bit RGB Image XObjects for embedded ILBM graphics.
- **Microsoft Word OOXML** (`.docx`): Pure C99 IEEE 802.3 CRC-32 + ZIP 2.0 store archive containing 9 OOXML parts (`[Content_Types].xml`, `_rels/.rels`, `docProps/core.xml`, `docProps/app.xml`, `word/_rels/document.xml.rels`, `word/styles.xml`, `word/header1.xml`, `word/footer1.xml`, `word/document.xml`) with XML escaping, Latin-1→UTF-8, paragraph/run styling, tabs, headers/footers, and section properties.
- **Enhanced RTF** (`.rtf`): Dynamic `{\fonttbl}`, 8-entry `{\colortbl}`, `\paperw\paperh\margl\margr\margt\margb\landscape\cols`, `{\header}`/`{\footer}` (with `\chpgn`), and full paragraph/run formatting (`\ql\qc\qr\qj\li\fi\sl\pagebb\tx\fN\fsN\cfN\b\i\ul\uldb\strike\super\sub\caps\scaps\charscalexN`).
- **IFF `FORM FTXT`**: Standard Amiga clipboard/text exchange (`CHRS`).
- **IFF `FORM ILBM`**: 1–8 bitplane CMAP + ByteRun1 PackBits + 24-bit planar images (bilinear scaled in WYSIWYG view).
- **Plain ASCII**: Configurable column-wrap export and paragraph import.
- **PostScript Level 2**: Complete printable output including fonts, rules, boxes, ovals, and embedded grayscale ILBM images.
- **CSV Print Merge**: Header row defines merge field names expanded for each record (`\x01MERGE:FieldName\x02`).

## 4. ARexx Commands (RC: 0=OK, 5=Warn, 10=Fail, 20=Args, 100=Unknown)

`NEW`, `OPEN <file>`, `SAVE [file]`, `SAVEAS <file>`, `EXPORTPDF <file>`, `EXPORTDOCX|SAVEDOCX <file>`, `EXPORTRTF|SAVERTF <file>`, `EXPORTASCII <file>`, `EXPORTPS <file>`, `PRINT [file]`, `TYPE <text>`, `NEWLINE`, `DELETE`, `CUT`, `COPY`, `PASTE`, `SELECTALL`, `INSERTDATE`, `INSERTTIME`, `INSERTPAGEBREAK`, `OPENFONT <path>`, `FONT <name>`, `FONTSIZE <pt>`, `STYLE <BOLD|ITALIC|UNDERLINE|NORMAL>`, `ALIGN <LEFT|CENTER|RIGHT|FULL>`, `SPACING <1|1.5|2>`, `APPLYSTYLE <name>`, `FIND <text>`, `REPLACE <old> <new>`, `SORT <ASC|DESC>`, `GOTOPAGE <n>`, `VIEW <25..400|FITWIDTH|FITPAGE>`, `DPI <x> [y]`, `STATISTICS`, `SPELLCHECK`, `QUIT`.

## 5. Appendix A — Cursor Key Functions

| Key | Action |
| --- | --- |
| `Left` / `Right` | Previous / Next character |
| `Up` / `Down` | Previous / Next paragraph/line |
| `Ctrl+Left` / `Ctrl+Right` | Previous / Next word |
| `Alt+Left` / `Alt+Right` | Previous / Next sentence |
| `Alt+Up` / `Alt+Down` | Previous / Next paragraph |
| `Ctrl+Alt+Left` / `Right` | Start / End of line |
| `Ctrl+Alt+Up` / `Down` | Start / End of document |
| `Shift` + any move | Extend selection |

## 6. Appendix B — Keyboard Shortcuts (Right-Amiga)

`N` New · `O` Open · `S` Save · `W` Save As · `P` Print · `Q` Quit · `Z` Undo · `X` Cut · `C` Copy · `V` Paste · `A` Select All · `B` Bold · `I` Italic · `U` Underline · `F` Find · `R` Replace · `L` Page Break · `G` Go To Page · `J` Bring Front · `K` Send Back · `0` Copy Ruler · `1` Paste Ruler · `3` Insert Date · `5` Insert Time · `7` Insert Page # · `[` Speller · `]` Thesaurus · `F1` Help · `F5` Statistics · `F7` Speller.
