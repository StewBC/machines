# Frontend / host

Shared chrome (layout, CPU pane, disasm, memview, BP list, help, Forensics,
Inspector *tab*): [`../shell/frontend.md`](../shell/frontend.md). This note is
leftover Apple Misc tabs, input, CRT, and memory-source cycles.

UI never holds a live `apple2_t *`. Keys: [`status.md`](status.md). User
catalog: `manual/a2m/manual.md`.

**UI strings are ASCII-only.** Labels, status strip, soft errors, button text,
dialogs, and other on-screen copy must stay in the ASCII subset the UI fonts
actually bake (ProggyClean / C64 Pro Mono atlas range). Do not use Unicode
punctuation: no `…` (use `...`), no `—`/`–` (use `-` or `--`), no `→` (use
`->`), no `≤`/`≥` (use `<=` / `>=`). Missing glyphs render blank or as `?`.
Same rule for `manual/a2m/manual.md` — see `manual/a2m/HELP_MARKDOWN.md`.

## Important files

| Path | Role |
|------|------|
| `src/main.c` | SDL loop, chords, gameport host, intent dispatch |
| `src/frontend/frontend.c` | Debugger UI, BP dialog/list, Configure, CRT, Misc tabs |
| `src/shell/frontend/debugger_layout.*` | Splitters |
| `src/shell/frontend/debugger_disasm.*` | Disassembly pane, PC-lock |
| `src/shell/frontend/help_view.*` | Help overlay: sections, search, hit highlighting |
| `src/shell/frontend/forensics_view.*` | Forensics full-window mode (HST1 FIND/NEXT/READ transcript) |
| `src/frontend/frontend_input.*` | Guest keyboard map |
| `src/frontend/frontend_joystick_input.*` | Kbd stick → Apple axes/buttons |
| `src/frontend/crt_renderer.*` | CRT presentation |
| `src/shell/frontend/memory_search.*` | Find in the active Memory view |
| `src/app_options.*` | CLI / INI. Commented template: repo-root `a2m.ini.example` (keep in sync when keys change; see [`../README.md`](../README.md)). |

Intents (`FRONTEND_DEBUGGER_INTENT_*`) are dispatched in `main.c` onto
`runtime_client_*`.

## Layout

Panes: Apple display, registers, disassembly, memory (splitable), misc.
Alt+Tab cycles Apple2 → Disassembly → Misc → Memory (when F9 is up).

Machine Display zeroes window padding/spacing (like Memory/Disassembly), lays out the
picture from the content region minus a fixed status band, and draws the probe in that
band. While **paused** (or inspecting), hover over the picture shows a soft-switch-locked
pixel address (`apple2_video_pixel_address`); blank when running or not hovering. Override
display flags win when Override is on. CRT curvature uses `frontend_crt_mouse_to_pixel`
(shared barrel with paint).

Misc tabs: Machine | Debugger | Breakpoints | Hardware | Assembler | Inspector.

Configure dialog (not F2): Machine | Emulator | Paths.

## Memory / disasm areas

Memory pane Alt+M: **Map → Main → Aux → LC1 → LC2 → ROM**.
Disasm Alt+M: **Map → ROM → Main** only. Do not unify those cycles.

Memory ASCII column: per-view **hi-bit on** (default) strips/sets bit 7 for
show/type; **hi-bit off** is host `$20–$7E` only. Toggle via status-row click or
the memory context-menu **ASCII** group. Session-only; splits inherit the parent
flag.

Alt+Left sets PC from the disasm cursor **in live mode**. In time travel it is
unbound.

## Configure

Machine tab: model + Slot 1–7 card selectors (Empty / Disk II / SmartPort /
Mockingboard / Super Serial). One Mockingboard and one SSC. Slot cards persist
in `[Slots]`; media from Misc → Machine persists in `[DiskII]` / `[SmartPort]`.
SSC presence implies ImageWriter II; Misc → Machine shows Force flush `[n]`
(no soft-power LED).

OK / Save INI now: no model/card change means no reset; a model/card change is
applied on the worker then a cold power-cycle-style reset. The turbo ladder is
live-applied either way (keep current speed if it is still on the list).
**No Slot Clock (//e)** sits under Swap fire keys and applies live
(`[machine] noslot_clock`, default on).

Paths: Assembler, Floppy, SmartPort, Binary, Basic, Snapshot, Printer browser
folders.

Emulator: **Original DEL behaviour** (`[config] original_del`) live-switches
Backspace between cursor-left `$08` (off) and Apple DEL `$7F` (on). Delete is
always `$7F`. CRT: Colour / Mono + phosphor White/Green/Amber live-preview;
Cancel restores the decoder from dialog open. INI `[Video] colour` +
`mono_mode`.

## Machine media view

Runtime-backed slot list of installed cards. Disk II and SmartPort expose
device 0/1 boot, eject, insert. Disk II shows Swap only when that drive has
multiple queued images.

Unified **Machine files** Load/Save: Load Auto routes `.a2state` by extension,
else AppleSingle / NAPS `#TTAAAA` (ProDOS BIN `$06` or SYS `$FF`) / legacy
DOS / raw. **Run after load** sets PC to the decoded load address. Applesoft
text import tokenizes at `$0801`. Save: snapshots, binary ranges (NAPS
`#06AAAA` default, Raw, or AppleSingle), Applesoft ASCII.

## Hardware view

Flat. Display rows show each switch's on-address and Actual state. Override
freezes an editable column for 80COL, ALTCHAR, TEXT, MIXED, PAGE2, HIRES,
DHIRES — paint only. Banking is read-only. Cycle / frame / turbo live on the
Debugger tab.

## Inspector tab

Record / Inspect / Leave. See [`timemachine.md`](timemachine.md). Window
**headers** are dark cobalt while inspecting (`nk_rgb(24, 62, 118)`); do not
tint the window background. Breakpoints tab chrome is the live panel in both
modes (one list).

**Forensics…** / **Alt+R** open full-window Forensics (no CRT behind). **Pauses**
on enter. **Alt+R** / **Close** return to the entry surface (CRT restores prior
run state if it was running; debugger stays paused). **F9** always opens the
debugger paused. **Esc** does not leave Forensics. **Alt+H** stacks modal Help over
Forensics (CRT underlay; Forensics stays open as return surface).
Query line → `HISTORY_*` intents → `main.c` claim/decode → transcript (session 0;
`history_close` on exit). Transcript group scroll is kept in
`transcript_scroll_y` and restored on re-open (same idea as Help
`section_scroll_y`); Clear view resets it. The query line is **verb-first**
(`find` / `next` / `read` / `info`); bare `key=value` is not FIND (status =
verb help, same string as Tab). Control-port `history-find` still accepts bare
keys. Tab is a grammar walker: unique-complete the expected terminal or print
that hole's ASCII help; with the caret at end, unique-expand every token. Find
keys/values come from `runtime_history_find_option_keys()` / access names (no
parallel list, no LCP).
**Land before** / **Land exact** (selected hit): quantized checkpoint ≤ N vs
`land_to_cycle`. Live + can enter → **Inspect & Land** confirm then ENTER+land;
soft-fail without checkpoints. On successful land (any Inspect focus update used
for the land status strip), leave Forensics like F9 (debugger paused; abandon CRT
resume latch) and select Misc → Inspector. Cancel / soft-fail / incomplete land
stay in Forensics; Alt+R/Close entry-surface rules unchanged. Double-click `id=` /
`cyc=` / `pc=$...` copies that token. User docs: `manual/a2m/manual.md` (**Forensics**).
Forensics UI behavior is covered in this note and `agents/shell/`; the old
leftover product design drafts were removed.

Entering **max** leaves Inspector Record available (same sample catalog) unless
`inspector_off_on_max` is on; then Record is wiped and the checkbox locks until
leave-max. Max block presentations continue adding samples at approximately
60 Hz when Record stays on. `history_off_on_max` pauses only the separate HST1
CPU recorder.

## Keyboard stick

Default assignment is Off (`keyboard_joystick_port` 0), including `--noini`.
Layout default is numpad.

| Default | Swap (`keyboard_joystick_swap_buttons`) |
|---------|----------------------------------------|
| KP0 or Cmd/Win → BUTN0, Space → BUTN1 | Space → BUTN0, fire 0 → BUTN1 |

Alt/Option is host-only (never Open-Apple, never fire). Open/Closed-Apple are
Left/Right Command (macOS) or Windows keys. Host Alt+Shift+0/1/2 clears
solid-apple so stick-assign chords do not stick BUTN0.

## Disk LEDs

Green = Disk II **motor-on**. Red = write activity hold.

## Memory search

Active Memory sub-view, while stopped: Alt+F / Alt+G / Alt+Shift+G. String
(optional case-fold) or hex byte pairs. Uses that split view's snapshot,
honors invalid bytes in partial planes, wraps 64K.

## Help overlay

`manual/a2m/manual.md` is compiled by `src/shell/tools/gen_help.py`. Keep that
file ASCII-safe (`manual/a2m/HELP_MARKDOWN.md`).

Search highlights: the jumped-to span is inverse (black on yellow); other
hits in the visible section get a yellow underline. Matching is per *drawn
line* inside `help_draw_inline_at` on marker-stripped lowercased text with
the same `re_t` the search uses. A hit split across a wrap is not
highlighted. The band must be a real `nk_fill_rect` (`nk_convert` drops
`nk_draw_text` background colour). `help_estimate_span_y` only estimates;
the render pass measures the row that holds the hit and corrects group
scroll on the next frame. `help_view_search()` is what `test_help_view`
drives.

Alt+H opens (and pauses if running). Esc / Alt+H close. Help is modal (Quit still
works). Remembers return surface: CRT, debugger, or Forensics.

## Assembler view

Source filename is `[assembler] file=...`. Browse opens beside the shown
filename; empty uses Configure → Paths → Assembler. Alt+Shift+A queues the
same Assemble action. See [`runtime.md`](runtime.md) for `dest=` / `file=` /
MLI.
