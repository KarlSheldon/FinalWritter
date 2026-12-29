# FinalWritter 1.0 (Amiga 68060 Final Copy II Word Processor)

Clean-room **Motorola 68060** implementation of SoftWood's **Final Copy II** word processor named **`FinalWritter`**, cross-compiled with GCC (`m68k-amigaos-gcc -m68060 -m68881 -O2 -std=c99 -noixemul`).

Uses **`toolbar.library` v47.1** (window-attached menus and dual docked icon toolbars) with automatic graceful fallback to stock AmigaOS 3.1/3.2 `gadtools.library` pull-down menus and built-in 3D-beveled toolbars. Supports **Workbench (`-WB`)**, **CyberGraphX v40+ RTG (`-CL` / `--rtg`)**, and **native AGA (`-CN` / `--aga`)** displays.

## Highlights

- **Faithful Final Copy II / Final Writer Interface**:
  - 8 full menus (`Project`, `Edit`, `Page`, `Text`, `Graphics`, `Extras`, `Styles`, `ARexx`) with Right-Amiga shortcuts.
  - Native `toolbar.library` v47.1 window-attached menu bar, top action strip (18 tiles), and left drawing palette (13 tiles) — automatically falling back to built-in Amiga 3D-beveled toolbars if `toolbar.library` is absent.
  - Persistent Formatting Command Strip (Style, Font, Size, P/B/I/U, Left/Center/Right/Full justification, 1/1½/2/V spacing, L/R/C/D tab stop selectors, Hyphenation toggle, Body/LM/RM Master Page selectors, Ruler toggle).
  - Horizontal & Vertical Rulers with Left/Right Margin markers, First-Line Indent, Hyphen Hot-Zone shade, and click-to-place Tab Stops.
  - WYSIWYG paper sheet on grey pasteboard with page tab, section tab, margin/column guides, embedded graphics, selection highlights, proportional H/V scrollbars, and bottom status bar (`Ln`, `Pos`, `|< < Page X/Y > >|`, word count, interactive `[-]` zoom `[+]`, `Fit`/`FW`/`FP`, optional DPI badge, status).
  - **Enhanced Display Scaling**: 25%–400% zoom, **Fit Page Width** / **Fit Whole Page**, DPI-aware layout (72/96/120/144 DPI + AGA non-laced 72×36 2:1 pixel aspect correction), pure-integer 16.8 bilinear ILBM scaling, and smooth horizontal panning.
- **Rich Word Processing & Outline Typography Engine**:
  - Built-in anti-aliased **TrueType (`.ttf`/`.ttc`)**, **OpenType CFF (`.otf`)**, and **Compugraphic Intellifont (`.type`/`.otag` + native AmigaOS `bullet.library` v39+ bridge)** outline font engine using pure C99 integer/fixed-point math with a 4×4 supersampled scanline rasterizer, 128-slot LRU glyph cache, and pair kerning.
  - Classic built-in `SoftSerif`, `SoftSans`, `Topaz`, and `Courier` fallback slots remain available (8–96 pt, bold, italic with oblique %, underline, double underline, strikethrough, super/subscript, width %, small/all caps, 8 colors).
  - Bundled open-licensed outline fonts under `Fonts/`: `LiberationSerif.ttf` (TTF), `LiberationSans.ttf` (TTF), `Loma.otf` (OpenType CFF), and `SoftTimes.otag`/`.type` (Intellifont `CGI2` v2), plus `FONTS_LICENSE.txt`.
  - Named styles (`No Style`, `Body Text`, `Headline`, `Subhead 1`, `Subhead 2`, `Outline 1`–`Outline 4`) and outline Promote/Demote.
  - 32-level undo stack, Copy/Paste Ruler, dynamic `DATE`/`TIME`/`PAGE`/`MERGE` fields, paragraph sorting, document statistics, 1–4 snaking columns, Master Pages, Headers & Footers, and Final Copy II Appendix A cursor navigation.
- **Graphics & File Formats**:
  - Native big-endian **IFF `FORM SWRT`** save/load with `.BAK` backup option and portable `FONT` table chunk remapping.
  - Extension-aware **Save** auto-routing for `.fw`, `.docx`, `.rtf`, `.pdf`, `.ftxt`, and `.txt`.
  - **IFF `FORM ILBM`** bitmap decoder (1–8 bitplane CMAP + ByteRun1 PackBits + 24-bit planar) with bilinear scaling and cropping.
  - Vector drawing tools (Line, Ortho-Line, Box, Rounded Box, Oval, Bring Front / Send Back, Lock / Unlock).
  - Import/Export: **PDF 1.4** (exact `xref`, Base-14 Type 1 fonts, vector shapes & 24-bit RGB Image XObjects), **Microsoft Word `.docx` (OOXML)** (pure C99 CRC-32 + ZIP store archive with 9 valid OOXML parts), **Enhanced RTF** (dynamic `{\fonttbl}`, `{\colortbl}`, headers/footers, page setup, full run/para styling), **IFF `FORM FTXT`**, **Plain ASCII**, **PostScript Level 2**, and **CSV Print Merge**.
- **Speller, Thesaurus & ARexx**:
  - Built-in Spell Checker (binary search + Damerau-Levenshtein suggestions + `User.dict`), Thesaurus synonym lookup, and Final Copy II Chapter 12 ARexx command processor (`OPENFONT`, `FONT`, `EXPORTPDF`, `EXPORTDOCX`/`SAVEDOCX`, `SAVERTF`, `DPI`, `VIEW FITWIDTH|FITPAGE|25..400`, `AMacro_1`–`AMacro_5`, and `--arexx`).

## Building

```sh
# Run host regression tests + generate assets & Workbench icons
make host-test icon

# Cross-compile Amiga 68060 executable + icons + support assets
# (uses Docker amigadev/crosstools:m68k-amigaos if m68k-amigaos-gcc is not on PATH)
./build-amiga.sh
```

## CLI Usage

```text
FinalWritter                                  Launch GUI on Workbench screen
FinalWritter -CL document.fw                  Custom CyberGraphX RTG screen
FinalWritter -CN document.fw                  Custom native AGA screen
FinalWritter --no-toolbar document.fw         Use built-in fallback toolbars
FinalWritter --zoom <25..400|fit-width|fit-page> doc.fw
FinalWritter --dpi <36..288> doc.fw           Override screen DPI scaling
FinalWritter --font path/to.ttf doc.fw        Load TTF/OTF/Intellifont (up to 8x)
FinalWritter --list-fonts                     List loaded bitmap and outline fonts
FinalWritter --dump out.ppm doc.fw            Render WYSIWYG workspace to PPM
FinalWritter --stats doc.fw                   Print document statistics
FinalWritter --spell doc.fw                   Run spell check report
FinalWritter --export-pdf out.pdf doc.fw      Export native PDF 1.4
FinalWritter --export-docx out.docx doc.fw    Save as Word .docx (OOXML)
FinalWritter --save-docx out.docx doc.fw      Alias of --export-docx
FinalWritter --export-rtf out.rtf doc.fw      Save as enhanced RTF
FinalWritter --save-rtf out.rtf doc.fw        Alias of --export-rtf
FinalWritter --export-ps out.ps doc.fw        Export PostScript Level 2
FinalWritter --export-txt out.txt doc.fw      Export plain ASCII
FinalWritter --export-ftxt out.ftxt doc.fw    Export Amiga IFF FTXT
FinalWritter --merge c.csv out.txt tpl.fw     Run Print Merge
FinalWritter --arexx script.rexx doc.fw       Execute ARexx script
FinalWritter --version                        Show version and target info
FinalWritter --help                           Show CLI help
```

## Workbench ToolTypes (`FinalWritter.info`)

- `SCREEN=WB|RTG|AGA`
- `WIDTH=800`
- `HEIGHT=600`
- `ZOOM=25..400|FITWIDTH|FITPAGE`
- `DPI=36..288`
- `TOOLBAR=YES|NO`
- `WINMENU=YES|NO`
- `DOCDRAWER=Documents`
- `GFXDRAWER=ClipArt`
- `MACRODRAWER=ARexx`
- `FONTDRAWER=Fonts`
- `MAKEBACKUP`
- `STACK=262144`

## Documentation

- [User Manual](docs/MANUAL.md)
- [AmigaGuide Manual](docs/FinalWritter.guide)
- [Build & Verification Record](docs/VERIFICATION.txt)

## License

MIT License — see [LICENSE](LICENSE).
