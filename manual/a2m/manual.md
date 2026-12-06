# a2m - An Apple II emulator written by Stefan Wessels with AI assistance, 2024-2026

a2m runs as either an Apple ][+ or an Apple //e Enhanced. It runs on Windows, Linux, and
macOS. It boots Disk II floppy images and SmartPort block devices (including a host
folder as a ProDOS volume), can soft-present a Super Serial Card with an ImageWriter II
host-page sink, can save and restore full machine snapshots, and includes a debugger
and assembler for Apple II development.

System ROMs are embedded. No separate ROM files are required.

## Overview

### Running a2m

Launch a2m from the command line or as a GUI application. Use `--help` or `-h` for the
full command-line reference.

Common flags (see `--help` for the full list):

| Flag | Effect |
|------|--------|
| `--help` / `-h` | Show command-line help |
| `--version` / `-V` | Print version and exit |
| `--inifile <file>` / `-i` | Load a specific INI file at startup |
| `--noini` / `-n` | Skip INI file loading entirely |
| `--nosaveini` | Disable INI save on quit, regardless of other flags |
| `--saveini` / `-v` | Save INI on quit (one-time override) |
| `--remember` / `-r` | Force save-on-quit into the INI file |
| `--defaults` / `-f` | Start from built-in defaults |
| `--log-level <level>` | Host log policy: `all`, `warn` (default), `error`, or `none` |
| `--control-port N` | Listen on localhost TCP for A2M/16 remote control (`0`=off) |
| `--headless` | No window; short smoke exit unless `--control-port` is set |
| `--model enh\|plus` / `-m` | `enh` is Apple //e Enhanced (default); `plus` is Apple ][+ |
| `--disk <spec>` / `-d` | Mount a Disk II image; `path` or `s6d0=path` (repeatable) |
| `--hd <spec>` / `--smart` | Mount SmartPort media; image file or host folder; `path` or `s7d0=path` (repeatable) |
| `--mb-slot N` | Mockingboard slot `1..7`; `0` disables (default slot 4) |
| `--ssc N` | Super Serial Card slot `1..7`; `0` disables (default off) |
| `--printer-dir <path>` | ImageWriter host page output directory (default `prints`) |
| `--printer-format bmp` | Host page format (`bmp` only in v1) |
| `--sna <file>` | Load a machine snapshot (`.a2state`) at startup |
| `--break <addr>` / `-b` | Install an execute breakpoint at a hex address |
| `--symbols <file>` | Load a simple symbol file (hex address then name per line) |
| `--inspector` / `--no-inspector` | Enable Inspector recording (default off) |
| `--history-off-on-max` / `--no-history-off-on-max` | Pause only the CPU flight recorder at turbo `max` (default on) |
| `--inspector-off-on-max` / `--no-inspector-off-on-max` | Wipe Inspector Record on turbo `max` (default off) |
| `--history-memory <MiB>` | CPU flight-recorder budget: `0` off, or `16` through `4096` (default `256`) |
| `--inspector-memory <MiB>` | Inspector checkpoint budget: `0` off, or `16` through `4096` (default `128`) |
| `--video-display <mode>` | Display decoder: `colour`/`color`, `white`, `green`, `amber`, or `colour,<mono>` |
| `--kbdjoy <0\|1\|2>` | Keyboard joystick on gameport stick `1` or `2` (`0` disables) |
| `--kbdjoy-layout <numpad\|wasd>` | Keyboard joystick layout |
| `--turbo <list>` / `-t` | Turbo ladder, e.g. `1,max` or `1,4,8,max` |

By default, a2m loads `a2m.ini` from the current directory. The INI file stores
configuration, window size, debugger layout, media mounts, and breakpoints.
Opening `a2m.app` from Finder uses `~/Library/Application Support/a2m/a2m.ini`
instead, and appends messages to `~/Library/Logs/a2m.log`. The application menu
can show that log.

The Apple 2 attempts to boot from Slot 6 Drive 0 (Disk II) or Slot 7 Device 0
(SmartPort). Those defaults can be changed in Configure or in the INI file.
If a disk or SmartPort path cannot be mounted at startup, a2m stays paused.
The window title shows `Paused (error)`, and the reason is written to the log.

### Disk Images

Disk II supports `.nib` and `.dsk` / `.do` / `.po` for reading and writing, and `.woz`
for reading. A sector image (`.dsk`, `.do`, or `.po`) has to be exactly 143360
bytes. A `.nib` or `.woz` that is 13-sector uses the 13-sector Disk II ROM; sector
images are 16-sector. A controller can occupy any slot 1-7; the usual slot is 6.
Each controller has two drives (`d0` and `d1`).

Repeat `--disk` on the same drive to build a multi-image queue:

```sh
./a2m -d s6d0=sideA.nib -d s6d0=sideB.nib -d s6d1=util.dsk
```

A bare path mounts Slot 6 Drive 0. The first image in a queue is mounted at startup.
Swap from the Machine tab or from a breakpoint Swap action.

### Hard Disk Images

SmartPort is a block device, usually a ProDOS volume. Typical images are `.po`,
`.hdv`, or `.2mg`. A controller can occupy any slot 1-7; the usual slot is 7, and
the Apple //e tries to boot device 0 in that slot.

```sh
./a2m --hd s7d0=prodos.po --hd s5d0=other.po
```

An INI-only `[SmartPort] boot_slot = N` setting forces startup through SmartPort unit 0
in slot `N`. This is useful for booting an Apple ][+ or a SmartPort installed outside
slot 7. A bare `--hd` path mounts slot 7 unit 0. If slot `N` is not a SmartPort, or
unit 0 is not mounted, startup stays paused and the log says why.

### HostFS (folder as a ProDOS volume)

If the SmartPort mount path is a **directory**, a2m treats it as **HostFS**: a
ProDOS volume built from files in that folder. No `.po` / `.hdv` image is required
for that unit. Image-backed and HostFS units can share the same card (for example
`s7d0=./host` and `s7d1=disk.po`).

Prepare the folder yourself. Only **NAPS**-tagged names are mounted:

```text
NAME#ttxxxx
```

`tt` is the ProDOS file type (two hex digits) and `xxxx` is the aux type (four hex
digits). The ProDOS name is the stem, uppercased and limited to 15 legal characters
(`A-Z`, `0-9`, `.`). Non-NAPS regular files are skipped. Host directories are
mounted recursively as ProDOS subdirectories. If a tool (for example the built-in
assembler) already supplies a NAPS name, HostFS observes the stem and does not
append a second `#ttxxxx`.

A bootable volume needs at least a ProDOS system file:

```text
PRODOS#FF0000
```

Optional: `BASIC.SYSTEM#FF2000`.

```sh
./a2m --noini --smart s7d0=./hostfs/d0
```

The emulated volume is advertised as about 32 MB (`65535` blocks). Its ProDOS volume
name is `HOSTFS.SNdM` (slot and unit), so `/PREFIX` stays unique when more than one
HostFS unit is mounted.

The volume directory is the ProDOS-standard four blocks (blocks 2 through 5) and
holds exactly 51 entries. Put additional files in subdirectories, which grow as
needed up to the volume's 65535-block and 65535-node ceilings. If an entry cannot
be represented because the root, node, alias, or nesting limit is reached, a2m
writes a diagnostic to stderr instead of silently dropping it.

Different host names can reduce to the same 15-character ProDOS name. HostFS keeps
the first name and gives later collisions deterministic aliases ending in `001`
through `999`. The final extension is preserved when possible, so colliding file
names still end in their own extensions. The alias exists only in the ProDOS catalog;
the host basename is unchanged. Each alias is reported on stderr.

HostFS is read/write: ProDOS data writes update the host files, and create / delete /
rename in the catalog create, remove, or rename NAPS files in the folder. External
edits are picked up on the next SmartPort access to that unit (STATUS / READ /
WRITE). While filesystem notifications are healthy, idle accesses do no scan: a
file change verifies that file and a structural change rescans its parent. If
notifications are unavailable or events are lost, a2m reports the condition on
stderr and falls back to a rate-limited full refresh.

ProDOS catalog **order** (which `.SYSTEM` file comes first, and so on) is remembered in
an optional `hostfs.order` text file in the folder - one basename per line (NAPS files
and directory names), `#` comments allowed. If the file is present at mount, those
names are added in that order and any other entries are appended. Reordering the
catalog in ProDOS (for example with CAT.DOCTOR) rewrites `hostfs.order` automatically
so the next launch keeps that order. The file is not itself a ProDOS volume entry.
Subdirectories may have their own `hostfs.order`. If the volume root is over its
51-entry limit, the root manifest is left unchanged so entries outside the visible
catalog are not erased from the saved order.

HostFS is selected by path kind only (directory vs file). Mount it from the command
line, `[SmartPort]` in the INI, or Machine **[Insert]** on a SmartPort unit:
**[Open]** mounts a selected image file; **[Use This Folder]** mounts the directory
currently shown as HostFS (same button as Configure -> Paths). Disk II Insert stays
file-only.

### Printer (ImageWriter II)

a2m can soft-present one **Super Serial Card (SSC)** in slots 1-7. Installing an SSC
implies an **ImageWriter II** mono sink: guest serial TX from the card becomes host
page files. There is no separate printer enable flag and no Misc soft-power toggle -
presence is the SSC slot only. Soft-disable means set that slot to Empty in
**Configure -> Machine** (detach flushes a dirty page).

Install the card from **Configure -> Machine** (slot combo **Super Serial**),
`--ssc N`, or `[Slots] slotN = ssc` in the INI. Only one SSC is allowed; choosing
a second slot clears the first. Default layout has no SSC. `--ssc 0` removes it.

Pages are written as host BMP files under the configured output directory (default
`prints`). a2m creates that directory when it writes the first page file, not at
startup. Each flushed page is named `YYYYMMDD-HHMMSSXX.bmp` (local time; `XX` is a
two-digit counter that increments when more than one page is written in the same
second). Choose the directory with `--printer-dir`, `[printer] output_dir`, or
Configure **Paths -> printer**. The format setting accepts `bmp`.

From Applesoft, `PR#n` (where `n` is the SSC slot) sends subsequent `PRINT` output to
the ImageWriter sink. Tip: after `LIST`, send a form feed (`PRINT CHR$(12)`) or use
Force flush if the page stays Dirty. `PR#0` returns output to the screen and does
**not** flush the current page. Print Shop's Apple ImageWriter path uses the same SSC
slot.

Pages flush on:

| Trigger | Behavior |
|---------|----------|
| Page-full | Flush; continue on a new page |
| Form feed (`$0C`) | Flush if dirty |
| ImageWriter reset (ESC reset) | Flush if dirty, then clear modes |
| SSC detach / slot clear / emulator shutdown | Flush if dirty |
| Configure Apply, when the SSC stays installed | Force-flush if dirty, then cold-reset |
| **`[n]`** (Misc -> Machine) / `printer-flush` | Flush if dirty; blank pages are suppressed |
| Warm reset or cold reset (F8, Alt+F8, slot boot) | Discard the in-progress page (no host write) |
| `PR#0` | No write; page stays dirty until FF / force / detach / page-full |

When an SSC is installed, **Misc -> Machine** shows a printer row:

```
[n]  ImageWriter II  Pages N  Clean|Dirty|Flush
```

`[n]` is the SSC slot number and Force flush. The status flashes **Flush** briefly so
the button always answers, even when the page was already clean (no-op). Steady states
are **Clean** and **Dirty**. Over the control port, `printer-flush` is the same
fire-and-forget flush (`ok accepted=1`). Presence, directory, and format are not
changed by the control port in v1.

### No Slot Clock

On the //e, a2m includes a Dallas no-slot clock under the CD ROM (`$C100-$DFFF`).
It is on by default. **Configure -> Machine** shows **No Slot Clock (//e)** just
under Swap fire keys, and `[machine] noslot_clock` saves it. OK applies the switch
immediately. The ][+ stores the same setting and has no socket, so the guest does
not see the chip there.

The clock follows the host's local time (24-hour BCD). A program that writes a
new time stores the difference from the host clock. Reads latch that time when
the 64-bit pattern matches. Debugger and memory-view reads do not move the chip.

ProDOS does not discover this clock by scanning slots. Stock ProDOS still has no
date until a driver runs, such as `NS.CLOCK.SYSTEM`, or a `PRODOS` file already
patched for the no-slot clock. The time then fills the ProDOS date.

### Machine Snapshots

`--sna <file>` loads a machine snapshot (`.a2state`) at startup. Disks from `--disk`
and `--hd` are mounted first; then the snapshot is restored after the runtime is
running.

You can also restore or write snapshots while the emulator is running:

- UI: Misc -> Machine **[Load...]** and **[Save...]** (see **Machine**)
- Drag and drop a `.a2state` file onto the window
- Quickload / quicksave: **Shift+Alt+<** / **Shift+Alt+>**
- Control port: `load-state <path>` and `save-state <path>` (see **Remote**)

Example:

```sh
./a2m --sna demos/midload.a2state
./a2m --headless --control-port 6510 --sna demos/midload.a2state
```

### Drag and Drop

Files can be dragged onto the a2m window while the emulator is running.
The file extension determines how the file is handled:

| Extension | Action |
|-----------|--------|
| `.nib` `.dsk` `.do` `.woz` | Add the image to Disk II drive 0 (prefer slot 6, else scan 7 down to 1; ignored if no Disk II card is installed) |
| `.po` | If the file is exactly 143360 bytes, add it to Disk II drive 0 (same slot scan as `.dsk`). Any other readable size goes to SmartPort unit 0 (prefer slot 7, else 7 down to 1). An unreadable file is ignored |
| `.a2state` | Load a saved machine state snapshot |
| `.hdv` `.2mg` | Live-insert on SmartPort unit 0 (scan slots 7 down to 1; ignored if no SmartPort card is installed) |
| anything else | Ignored |

Extension matching is case-insensitive.

### Audio

The Apple speaker is a 1-bit click path mixed to both host channels. A Mockingboard
(two AY-3-8910 chips) in any slot produces stereo: left chip on the left, right chip
on the right, speaker centered. Windowed host audio is 48 kHz stereo through SDL.

At turbo `max`, AY chip time still advances so music stays aligned when you return to
1 MHz, but host PCM is not generated at free-run speed.

## Interface

### Display

When launched, a2m shows the Apple 2 display filling the window. Regular keys are
forwarded to the emulated Apple 2. The window can be resized; the display always
scales to fit the available area. Whether it keeps the Apple's square-pixel shape
(280 by 192), or simply stretches to fill, is the **True Aspect Ratio** setting.
See **Display and Scaling**.

The framebuffer is 560 x 192. 40-column text, LORES, and HGR are pixel-doubled
horizontally; 80-column text and DHGR use the full width.

Painted modes:

| Mode | What you see |
|------|----------------|
| 40-column text | Flash and inverse. The colour decoder is white on black; mono uses the phosphor you picked |
| 80-column text | Main/aux interleave |
| LORES | 16-colour cells |
| Double LORES | 80 half-columns from aux then main; 16-colour cells |
| HGR | Colour from neighbouring bits (green, violet, orange, blue, black, white) |
| DHGR | 16-colour lookup from a 5-bit window |
| Mixed | Graphics with four text lines at the bottom |

HGR and DHGR are shown in colour using a digital lookup of neighbouring bits (the usual
Apple II green, violet, orange, blue, black, and white). This is not a composite NTSC
simulation, so fringe colours, chroma bleed, and effects that depend on a real TV
decoder will not match hardware.

Double low-resolution graphics use the same 16-colour cells as LORES, but each
scanner column is two 7-pixel half-cells (auxiliary RAM, then main). Mixed
double LORES keeps 80-column text in the bottom four lines.

80-column graphics follow the 80COL switch. 80-column lo-res is double LORES
even when DHIRES is off. 80-column hires with no mixed text is DHGR even when
DHIRES is off. Mixed 80-column hires stays single HGR until DHIRES is on.

Press **F9** to open or close Debug Mode. Press **Alt+H** to open or close the
in-emulator help. Press **Alt+R** to open or close **Forensics** (CPU flight
recorder FIND UI; see **Forensics**). On macOS, **Cmd+Q** quits; on Windows and
Linux, **Alt+Q** quits.

### Window Title

The OS window title shows the model, active turbo mode, and runtime state,
even when Debug Mode is closed and no other indicator is visible:

| Title | Meaning |
|-------|---------|
| `a2m - //e Enhanced - 1 MHz - Running` | //e Enhanced at real-time speed, executing normally |
| `a2m - ][+ - max - Paused (reason)` | ][+ in max free-run; execution has stopped. `reason` is `breakpoint`, `step`, `reset`, `pause`, `run complete`, `BRK`, or `error` |
| `a2m - //e Enhanced - 8 MHz - Running` | Zip-class finite MHz, still live paint |
| `a2m - //e Enhanced - 1 MHz - Inspect` | You are looking at a recorded moment, and the machine stays paused |
| `a2m - //e Enhanced - 1 MHz - Error` | a2m reported a problem, and the message is in the log. The Apple may still be running; the next pause or run puts `Paused` or `Running` back in the title |

This lets you tell whether the emulator is paused or running without opening the debugger.

### Debug Mode

In Debug Mode, the window is divided into four main areas:

| Area | Contents |
|------|----------|
| Upper left | Apple 2 display (scaled to fit its region) |
| Upper right | CPU register view |
| Right, below | Disassembly view |
| Lower left | Memory view |
| Lower right | Misc panel (Machine, Debugger, Breakpoints, Hardware, Assembler, Inspector tabs) |

a2m tracks an active view for keyboard input. When no modal dialog is open, the active
Apple 2 display, Disassembly, Misc, or Memory view has a neutral gray outline. Click a
view to make it active, or press **Alt+Tab** to cycle Apple 2 -> Disassembly -> Misc ->
Memory. Press **Shift+Alt+Tab** to cycle in reverse. Modal dialogs keep input to
themselves, so these view-cycling keys do not work while a dialog is open.

### Machine Display pixel address

While the machine is **paused** (debugger stop or Inspector), hover the Apple picture in
the Machine Display pane. The strip under the picture shows the RAM address that produced
that host pixel, for example:

```text
bank: $2000 ofs: $0202 adr: $2202
```

Auxiliary-sourced pixels (80-column, DHGR, double LORES, and 80STORE+PAGE2 pages) are
marked with `aux` and a host address above `$10000` (for example `adr: $102202`). Soft
switches are frozen at pause; if Hardware **Override** is on, the probe follows the
override display flags instead. CRT Curvature is accounted for; outside the curved glass
shows no address. The probe is blank while the machine is running, or when the cursor is
not over the picture.

### Layout

Three splitters divide the debug layout:

- A **vertical splitter** between the Apple 2 display region and the CPU/Disassembly pane.
- A **horizontal splitter** between the upper and lower halves.
- A **vertical splitter** between the memory view and the Misc panel.

Drag the splitters to resize the panes. A **corner handle** at the bottom-right of the
Apple 2 display region moves that region's two splitters together; clicking it without dragging snaps
the display region to the true aspect (see **Display and Scaling**). The window size and
splitter positions are saved to the INI file on quit if `Save on Quit` is enabled (`-v|-r`).

### Turbo Mode

**Alt+T** cycles through the configured turbo ladder (default `1,max`). The list is
stored in the INI file.

Turbo is a list of MHz targets for the whole emulated machine (CPU, video beam,
peripherals, and Mockingboard stay in lock-step):

| Entry | Title | Behaviour |
|-------|-------|-----------|
| `1` | `1 MHz` | Real-time Apple pace (about 1.02 MHz), live paint |
| `4`, `8`, ... | `4 MHz`, `8 MHz`, ... | Zip-class finite MHz (best-effort), live paint |
| `max` or `-1` | `max` | Free-run as fast as the host allows. The beam is not painted every cycle; the picture refreshes from video RAM about 60 times a second |

The first entry is the startup speed. By default entering `max` pauses only the dense
CPU flight recorder (Configure -> Machine, or `--history-off-on-max` /
`--no-history-off-on-max` / `[debug] history_off_on_max`). Inspector Record stays on
unless `inspector_off_on_max` is enabled (Configure -> Machine, or
`--inspector-off-on-max` / `[debug] inspector_off_on_max`; default off): then Record
and film are wiped on enter `max`, and leaving `max` restores an empty Record if it
was on. With the default off, Record continues at the approximately 60 Hz max
presentation cadence and leaving `max` keeps the same Inspector window.

### Help

Press **Alt+H** to open or close the in-emulator help overlay. **ESC** also closes it
when it is open. The Apple 2 pauses while the overlay is open and resumes when it is
dismissed (unless Help was opened over Forensics, which was already paused). Help is
**modal**: while it is open, only Help navigation, **Esc** / **Alt+H** (close), and
Quit work -- not F9, Alt+R, step/run, or other host chords. Help draws over the CRT
underlay; closing it returns to the surface that was active (full-screen CRT, Debug
Mode, or Forensics).

The overlay shows one section of the manual at a time in a scrollable content area. A
navigation bar along the bottom of the overlay contains:

| Control | Action |
|---------|--------|
| **Prev** | Go to the previous section. Inert when already on the first section. |
| *Section name* (centre) | Shows the current section. Click to open a pop-up index of all sections; click any entry to jump directly to it. |
| **Next** | Go to the next section. Inert when already on the last section. |
| **Search:** field | Type a search term and press **Enter**, **->**, or **<-** to search. Supports regular expressions. |
| **<-** | Find the previous match, searching backward from the current match. |
| **->** | Find the next match, searching forward from the current match. |

Search is case-insensitive. When no match exists the search text turns red; it returns
to normal as soon as the term is changed. Both directions wrap around the full document.
Navigating to a new section via **Prev**, **Next**, or the index resets the search
starting point to the top of that section.

Matches are highlighted. The match you jumped to is drawn in black on a yellow band, and
every other match in the section on screen is underlined in yellow. The highlight follows
whatever is in the **Search:** field, so matches light up as you type and disappear when
the field is cleared. The view scrolls so the current match sits about a third of the way
down the content area. A match that falls across a line break is still found, but is not
highlighted.

Keyboard shortcuts active while the help overlay is open:

| Key | Action |
|-----|--------|
| **Left / Right** | Previous / next section |
| **PageUp / PageDown** | Scroll content up / down by one page |
| **Home** | Scroll to top of the current section |
| **End** | Scroll to bottom of the current section |
| **ESC** | Close the help overlay |

### Forensics

**Forensics** is a full-window mode for searching the CPU flight recorder. It is
not the Inspector slider: FIND answers "who wrote this?", then you can land
Inspect at a hit's machine cycle.

Open from Misc -> Inspector (**Forensics...**) or **Alt+R** (from the full-screen
CRT or with Debug Mode up).

| Transition | Behavior |
|------------|----------|
| Open Forensics | **Pauses** if the machine was running. Remembers whether you came from the CRT or the debugger. |
| **Alt+R** / **Close** | Return to that entry surface. CRT entry resumes only if it was running when Forensics opened. Debugger entry stays paused. |
| **F9** | Open the debugger. Forensics does not pause again here, so a machine you started from Forensics keeps running. |
| Successful **Land before** / **Land exact** | Open the debugger on Misc -> Inspector, the same way as **F9**. Cancel or a failed land stays in Forensics. |

FIND needs a paused machine and an HST1 recording window (`history_memory_mb` /
the CPU flight recorder, not Inspector **Record**). Run a bit with history
recording on before searching. **Clear view** clears the on-screen transcript
only; it does not clear the recorder.

**Query line** (Enter to run). The first token must be a verb (`find`, `next`,
`read`, `info`). Up/Down browses recent queries. Tab completes the next expected
token, or prints that field's syntax on the status strip. With the caret at the
end of the line, Tab expands every unique prefix (`find add=$4000 acc=re` becomes
`find address=$4000 access=read`). Open values (ids, hex, ranges, limits) are not
completed.

| Input | Meaning |
|-------|---------|
| `find [key=value ...]` | FIND (same option keys as control-port `history-find`) |
| `next [limit=N]` | Continue the last FIND page |
| `read <id> [before=N] [after=N] [epoch=N]` | Read one retained id with context (`id` and keys may be in any order) |
| `info` | Refresh recorder status (also runs when Forensics opens) |

Click a transcript line to select it (or a `---` header to select the whole
result block). **Copy** copies the selected text. Double-click `id=`, `cyc=`, or
`pc=$...` on a record line to copy that token alone.

With a record selected:

| Button | Meaning |
|--------|---------|
| **Land before** | Land Inspect at the nearest checkpoint at or before `cyc=` (often early enough to step into the hit) |
| **Land exact** | Land Inspect exactly at `cyc=` |

If you are not yet Inspecting but checkpoints exist, the buttons ask you to
confirm with **Inspect & Land before** or **Inspect & Land exact**. Landing
needs an Inspector recording window. After a successful land, Forensics closes
and the debugger opens on the Inspector tab. Cancel or a failed land leaves you
in Forensics. **Alt+R** / **Close** still return to the entry surface as above.

The control port can land the same way: `land-inspector cycle=<n>` (quantized)
and `land-inspector-exact cycle=<n>` (see **Remote** / **State and Snapshots**).
From live, those verbs imply enter.

See **CPU Flight Recorder** for the remote query grammar and **`[debug]`** for
Record budgets.

## CPU View

The CPU view shows the current state of the 6502 (Apple ][+) or 65C02 (Apple //e
Enhanced) as reported by the most recent runtime snapshot:

| Field | Width | Description |
|-------|-------|-------------|
| PC | 16-bit | Program counter |
| SP | 8-bit | Stack pointer (page 1 offset) |
| A | 8-bit | Accumulator |
| X | 8-bit | X index register |
| Y | 8-bit | Y index register |
| N V - B D I Z C | 1-bit each | Processor status flags |

When the CPU is paused, all fields are editable:

- PC: four hex digits.
- SP, A, X, Y: two hex digits.
- Flags: `0` (clear) or `1` (set).

The `-` position is status bit 5, and you can set it. Changing A, X, or Y also
updates N and Z to match that byte, the way a load instruction would. C, V, I,
and D stay as they were.

## Disassembly View

The Disassembly view shows the code at and around the program counter. While running,
the current instruction (the PC line) scrolls into view. While paused, the cursor is
independent of the PC.

### Line Format

Each line follows this general format:

```
>X C27D WAITKEY1        E6 4E    INC RNDL
```

| Column | Meaning |
|--------|---------|
| `>` | The line at the program counter. Other lines leave this blank |
| `X` or `x` | An execute breakpoint at this address. `X` is enabled, `x` is disabled. Other lines leave this blank |
| `C27D` | Hex address |
| `WAITKEY1` | Symbol name at that address (when available) |
| `E6 4E` | Raw bytes |
| `INC RNDL` | Disassembled instruction with resolved symbols |

### Effective Address and Value

When the emulator is paused, lines whose target address is not already obvious
from the operand gain a trailing annotation showing the resolved address and,
for memory reads and writes, the byte currently at that address:

```
  C123                B1 FB    LDA ($FB),Y      [$4050:25]
```

Here the pointer at `$FB/$FC` plus the current **Y** register resolves to
`$4050`, which currently holds `$25`. The address is computed from the current
CPU registers and the CPU-visible memory, so it reflects what the running CPU
would actually read or write.

While the machine is paused, the annotation is added for:

- zero-page and absolute data operands, including indexed forms such as `$40,X`
  and `LDA $4000`, which show `[$addr:value]` (zero page uses two hex digits);
- indirect operands, such as `($40,X)` and `($FB),Y`, which show `[$addr:value]`;
- `JMP ($xxxx)`, which shows the resolved `[$addr]` target;
- a branch, `JMP`, or `JSR` whose operand is drawn as a label, which shows `[$addr]`.

Immediate, implied, and accumulator operands are left plain, as are a branch,
`JMP`, or `JSR` whose target is still a number. The annotation is not drawn
while the emulator is running.

### Display Modes

The disassembly view can show bytes from any of these sources:

| Mode | Meaning |
|------|---------|
| **Map** | CPU-visible address space (current bank configuration) |
| **Main** | Same bytes as Memory view Main |
| **Aux** | Same bytes as Memory view Aux |
| **LC1** | Same bytes as Memory view LC1 |
| **LC2** | Same bytes as Memory view LC2 |
| **ROM** | Same bytes as Memory view ROM |

Right-click anywhere in the view to open a **Source** menu listing all six modes,
with an asterisk next to the active choice, and an **Assembly** item that toggles
Assembly mode. **Alt+M** from the keyboard cycles Map -> ROM -> Main -> Map.
If the current mode is Aux, LC1, or LC2, **Alt+M** returns to Map.

**Alt+O** toggles Assembly mode in this same Disassembly slot while paused.
The window title stays Disassembly. Turning the mode on follows the PC, so
the slot opens on the file and line whose span contains the PC. The gutter
is the start address of the source span, and `>` marks that line. Lines that
did not emit bytes have a blank gutter. When no source image is loaded the
slot shows `No assembly source`. A step keeps that line on screen and
switches file when the PC enters an include. Scroll, click, Up, Down, PgUp,
and PgDn stop following until the next step or Right. Alt+Left
sets the PC to that line's span start, and Alt+B toggles an execute
breakpoint there. Alt+A and Alt+M stay with the byte listing; leave Assembly
mode to use them. Byte disassembly, including zero-page operand values, is
unchanged while Assembly mode is off.

### Keyboard Controls

| Key | Action |
|-----|--------|
| `Alt+A` | Enter address-jump mode; type four hex digits then Enter |
| `Alt+B` | Toggle execute breakpoint at cursor (paused only) |
| `Alt+O` | Toggle Assembly mode (paused only) |
| `Alt+M` | Cycle source mode: Map -> ROM -> Main -> Map |
| `Alt+S` | Open the Symbol Lookup dialog |
| `Alt+Left` | Set PC to cursor address (paused, live only; unbound in time travel) |
| `Alt+Right` | Set cursor address to PC |
| `Up` / `Down` | Move cursor one instruction |
| `PgUp` / `PgDn` | Scroll one page |
| `Home` / `End` | Jump to first or last line of the current view |
| `Alt+Home` | Jump to address `$0000` |
| `Alt+End` | Jump to address `$FFFF` |

### Symbol Lookup

**Alt+S** opens the Symbol Lookup dialog while the Disassembly view is active.

The dialog shows a searchable, sortable table of **enabled** symbols known to the
debugger: labels exported from the assembler and symbols loaded from Configure
**Symbol Files** / `symbol_files` (and `--symbols`). Soft-disabled sources are omitted
from this list, from Disassembly labels, and from control `find-symbol`.

**Columns:**

| Column | Contents |
|--------|----------|
| `ADDR` | Symbol address in hex (`XXXX`) |
| `SCOPE` | Assembler scope path, e.g. `anon_0001` (up to 32 characters) |
| `LABEL` | Symbol name (leaf portion, up to 32 characters) |
| `SOURCE` | Basename of the symbol source path (no extension). Assembler exports use the assembled file path; file-backed symbols use the symbol file path |

**Search:** the field at the top has focus when the dialog opens. Type to filter the
list. The pattern is matched against a combined string `"XXXX scope label source"` for
each row using simple regex syntax: `.` matches any character, `*` matches zero or more
of the previous character, `^` anchors to the start, `$` anchors to the end.

**Sorting:** clicking any column header sorts by that column ascending (`^`). Clicking
the same header again reverses to descending (`v`). The default sort is by address
ascending.

**Navigation:**

| Key / Action | Effect |
|--------------|--------|
| Type in search box | Filter rows to matching symbols |
| `Tab` | Switch keyboard focus between search box and table |
| `Up` / `Down` | Move the selection in the table (table focus) |
| `Enter` | Commit selected row (table focus) |
| Click a row | Commit that row |
| Click a column header | Sort by that column (toggle direction) |
| **[Filter]** | Open the Symbol Filter window (disabled when no sources are loaded) |
| **[Close]** or `ESC` | Dismiss without navigating (`ESC` closes Symbol Filter first if it is open) |

**On commit:** the Disassembly view cursor jumps to the symbol's address, equivalent to
entering the address with `Alt+A`.

### Symbol Filter

**[Filter]** on Symbol Lookup opens a sibling **Symbol Filter** window (drawn after
Lookup, same stacking idea as File Browser over Load/Save). Each row is one loaded
symbol source, labeled with the same basename as the Lookup `SOURCE` column.

Uncheck a source to soft-disable it for the rest of the session: records stay loaded,
but that source is omitted from Disassembly labels, Symbol Lookup, and control
`find-symbol`. Check it again to restore. Toggles apply immediately; they are
**not** written to the INI. A process restart, Config reload of `symbol_files`, or a
fresh assemble loads sources enabled again.

`ESC` closes Symbol Filter first while it is open, then Symbol Lookup.

## Memory View

The Memory view shows the full 64 K address space as 16-byte rows in hex and ASCII.

### Line Format

```
C123: 48 65 6C 6C 6F 20 57 6F 72 6C 64 21 00 00 00 00  Hello World!....
```

| Column | Meaning |
|--------|---------|
| `C123` | Hex address of the first byte in the row |
| `48 65 ...` | Byte values in hex |
| `Hello ...` | ASCII representation (`.` for non-print; with **hi-bit on**, bit 7 is stripped first) |

### Display Modes

The memory view has source modes that control which address space is displayed:

| Mode | Mode border | Bytes shown |
|------|-------------|-------------|
| **Map** | none | CPU-visible address space (current bank configuration) |
| **Main** | green | `$0000-$BFFF` from main RAM. `$C000` and up follow the CPU map |
| **Aux** | purple | `$0000-$BFFF` from auxiliary RAM. `$C000-$C0FF` stays the main I/O image, and `$C100` up follows the CPU map |
| **LC1** | magenta | `$D000-$FFFF` from language-card bank 1, with `$E000-$FFFF` the shared language-card RAM. Below `$D000` follows the CPU map |
| **LC2** | amber | Same as LC1, using bank 2 |
| **ROM** | amber | `$C100-$FFFF` from system ROM. `$0000-$BFFF` follows the CPU map |

`$C000-$C0FF` in every mode is the stored I/O image, not a live soft-switch read.
The ROM footer says `read-only`. Writes from `$C100` up are ignored. Writes below
`$C000` still change the RAM the CPU map is using.

Non-Map modes draw a colored source-mode border inside the content area.
Map has no source-mode color; if the view is active, the separate neutral active-view
border is still shown.

Switch modes with **right-click** anywhere in the view (the **Source** group lists all
choices with an asterisk next to the active choice), or with **Alt+M** from the keyboard.
**Alt+M** cycles Map -> Main -> Aux -> LC1 -> LC2 -> ROM -> Map.

The memory and disassembly view modes are independent of each other. You can watch
auxiliary RAM in the memory view while the disassembler follows the CPU map.

### Status Row

The bottom of the Memory view shows the active edit field (`Hex`, `ASCII`, or
`Address`), the current cursor address as `Address: XXXX`, and whether memory editing
is currently `editable` or `read-only`, plus the ASCII hi-bit mode
(`hi-bit on` or `hi-bit off`). Click the status word to toggle hi-bit mode for the
active virtual view.

### ASCII column and hi-bit mode

The ASCII column can treat bytes as Apple text (high bit set) or as host 7-bit ASCII.
Default is **hi-bit on** (per virtual view, session only):

| Mode | `$EA` shows as | typing `j` writes |
|------|----------------|-------------------|
| `hi-bit on` | `j` | `$EA` |
| `hi-bit off` | `.` | `$6A` |

Hex editing always writes the literal nibble. Toggle hi-bit from the status row or
from the memory-view right-click **ASCII** group.

### Virtual Views

The memory panel can be split into up to 16 independent virtual views stacked vertically.
Each virtual view maintains its own cursor, scroll position, source mode, ASCII hi-bit
mode, and edit state.
A thin separator line marks the boundary between adjacent views.

**Splitting** inserts a new view directly below the active view. The new view inherits the
active view's source mode and starts with its cursor at the split address. Row height is
distributed proportionally among all views; each view has a minimum of one row.

**Dissolving** removes the active view and returns its rows proportionally to the remaining
views. If only one view exists, dissolving is a no-op. After dissolving, focus moves to
the view below, or to the view above if the dissolved view was the bottommost.

Each virtual view has a unique background color drawn from a 16-slot palette. Slots are
assigned in order and freed when a view is dissolved; a freed slot is reused by the next
split.

Click anywhere in a view to make it active. The mouse wheel scrolls the view under the
pointer regardless of which view is currently active.

Source-mode borders are drawn inside each view's own region. The neutral
active-panel selection border still wraps the entire memory panel regardless of how many
views are present.

The scrollbar on the right represents the active view's position in the 64 K space.
Switching the active view moves the thumb without scrolling the memory itself.

Right-clicking a memory view opens a popup for the view under the pointer. The
**Source** group changes that view's source mode. The **ASCII** group selects
`hi-bit on` or `hi-bit off` for that view. The **View** group can **Split** the
clicked view at the clicked address; when more than one virtual view exists it also
offers **Join** to dissolve the clicked view.

When the emulator is paused, the popup also shows an **Access** group for the clicked
address. The four `XXXX` entries are the write history for that address:

```
oldest  older  newer  newest
```

Each entry is the 16-bit program counter of an instruction that wrote to the address.
Selecting an entry moves the Disassembly cursor to that writer PC.

### Find

With emulation stopped and the Memory panel active, **Alt+F** opens Find.
Choose String (optionally ignoring case) or Hex; hex accepts complete byte pairs
with optional spaces, such as `DE AD BE EF`. **Alt+G** repeats forward and
**Alt+Shift+G** searches backward. Search follows the selected source of the
active split Memory view and wraps around the 64K address space.

### Keyboard Controls

| Key | Action |
|-----|--------|
| `Alt+A` | Toggle address-entry mode; type four hex digits to jump |
| `Alt+M` | Cycle source mode: Map -> Main -> Aux -> LC1 -> LC2 -> ROM -> Map |
| `Alt+S` | Open the Symbol Lookup dialog |
| `Alt+F` | Open Find (paused only) |
| `Alt+G` | Find next |
| `Alt+Shift+G` | Find previous |
| `Alt+X` | Toggle between hex and ASCII edit modes |
| `Alt+V` | Split active view at the cursor row & $FFF0 |
| `Shift+Alt+V` | Split active view at cursor |
| `Alt+J` | Dissolve active view (no-op when only one view exists) |
| `Alt+Up` | Switch focus to the view above |
| `Alt+Down` | Switch focus to the view below |
| `Alt+Shift+Up` | Scroll one row up; cursor stays on the same screen cell |
| `Alt+Shift+Down` | Scroll one row down; cursor stays on the same screen cell |
| `Up` / `Down` | Move cursor one row (16 bytes) |
| `Left` / `Right` | Move cursor one byte (or nibble in hex mode) |
| `PgUp` / `PgDn` | Scroll one page |
| `Home` | Move cursor to start of the current row |
| `Alt+Home` | Move cursor to the start of the visible window |
| `End` | Move cursor to end of the current row |
| `Alt+End` | Move cursor to the end of the visible window |
| `0-9`, `A-F` | Edit hex nibble at cursor (paused only, hex mode) |

**Alt+S** also opens the Symbol Lookup dialog from the Memory view. On commit, the
active virtual view scrolls so that the symbol's address is row-aligned (the row
containing that address appears at the top of the view) and the cursor is placed on
the exact byte. See **Symbol Lookup** under **Disassembly View** for full dialog
reference.

Memory editing is only possible while the CPU is paused. In hex mode, typing hex digits
overwrites the nibble at the cursor. In ASCII mode, printable characters overwrite the
byte at the cursor (with high bit set when **hi-bit on**). While paused, each memory
write also regenerates the Apple display from video RAM so typed bytes appear on the
CRT.

## Machine

The Machine tab is the first tab in the Misc panel and groups controls for slots,
media, machine files, and emulator management.

### Slots and Media

Each installed Disk II or SmartPort card is listed by slot. Empty slots,
Mockingboard, and Super Serial cards have no media row. A Disk II or SmartPort
row looks like:

```
Slot 6: Disk II
[6.0] [Eject] [Insert] [Swap (01/02)]  sideA.nib
 6.1  [Eject] [Insert]                 (empty)
```

**[N.0]** warm-resets the machine, jumps to `$CN00`, and runs, even when you
were paused.

**[Insert]** opens a file browser. For Disk II it mounts the selected image; more
than one file can be queued and a **[Swap (current/total)]** button then appears.
For SmartPort, **[Open]** mounts a selected image file and **[Use This Folder]**
mounts the current directory as HostFS.

**[Swap]** advances to the next image in that drive's queue (wraps).

**[Eject]** removes the current image from the drive and from the queue.

The name to the right of the buttons is the basename of the currently mounted image.

Configure the cards themselves (Empty / Disk II / SmartPort / Mockingboard /
Super Serial) in **Configure -> Machine**. Applying a changed model or card
layout performs a power-cycle reset. An installed SSC also shows the ImageWriter
row below the media list (see **Printer (ImageWriter II)**).

### Machine Files

**[Load...]** opens the Load dialog:

| Field | Meaning |
|-------|---------|
| Name + Browse | Select the host file |
| Type | `Auto`, `Snapshot`, `Binary`, or `Applesoft text` |
| Format | For Auto/Binary: `Auto`, `Raw`, `NAPS #TTAAAA`, `AppleSingle`, `Legacy DOS` |
| Raw address | Hex load address, used when the file has no embedded address |
| Reset before load | Reset the machine before injecting (off for snapshots) |
| Run after load | Jump to the load address after a binary load (off by default) |

`Auto` recognizes `.a2state` snapshots by extension. For binaries it recognizes
cc65 AppleSingle, NAPS filenames such as `demo#060803` (BIN) or
`chess.system#ff2000` (SYS), and the four-byte DOS header used by older cc65
releases; otherwise it loads raw bytes at the entered address. NAPS/AppleSingle
Auto-load accepts ProDOS **BIN (`$06`)** and **SYS (`$FF`)** only - both carry
the load address in aux. **Run after load** sets PC to that same load address
(there is no separate entry point). A soft note appears if Run is checked for a
non-BIN/SYS NAPS file loaded via Raw.

**Applesoft text** accepts an ASCII listing, sorts it by line number, tokenizes it
directly into `$0801`, clears variables, and repairs Applesoft's program pointers.
Duplicate or malformed lines are rejected.

**[Save...]** opens the Save dialog:

| Field | Meaning |
|-------|---------|
| Name + Browse | Choose the output filename |
| Type | `Snapshot`, `Binary`, or `Applesoft listing` |
| Format | For Binary: `NAPS #06AAAA` (default), `Raw`, or `AppleSingle` |
| Start / End | Inclusive hex range for a binary save |

**NAPS** appends `#06AAAA` (where `AAAA` is Start) and keeps the contents raw.
**Applesoft listing** validates and detokenizes the live program to a host ASCII
`.bas` file.

### State

Snapshots preserve the emulated machine: RAM (main and aux), CPU, soft switches,
video beam, Disk II, SmartPort, Mockingboard, and Super Serial slot presence.
ImageWriter page raster and ACIA shift state are not persisted. If the snapshot's
SSC slot is already the live card, the page you were printing stays. If the slot
changes, load re-attaches the SSC and resets the printer sink. Host `printer` output directory comes from
options / INI, not from the snapshot. Host-side extras stored with the snapshot
include the keyboard joystick port, layout, and swap-fire setting (so a quickload
restores stick assignment without rewriting the INI). A snapshot that cannot be
read leaves the machine alone. A snapshot that fails part way through, for example
because a disk path is missing, can leave the machine partly updated. The window
title then shows `Paused (error)`.

**Shift+Alt+>** quicksaves to the snapshot folder (Configure -> Paths -> `snapshot`,
which defaults to the current directory). Each quicksave creates a new timestamped
`.a2state` file; existing quicksaves are not overwritten. **Shift+Alt+<** quickloads
the newest `.a2state` in that folder.

At startup, use `--sna <file>` to load a snapshot from the command line. Over the
control port, use `load-state <path>` and `save-state <path>` (see **Remote**).

### Emulator Controls

**[Configure...]** opens the Configure dialog (see **Configure**).

When an SSC is installed, Misc -> Machine shows a printer row below the media list:

```
[n]  ImageWriter II  Pages N  Clean|Dirty|Flush
```

**[n]** - Force flush (slot number of the SSC). Flushes a dirty ImageWriter page to
the host output directory; blank pages are suppressed. The status flashes **Flush**
briefly even on a no-op. There is no soft-power / enable LED - presence is the SSC
slot only (clear the slot in Configure to remove the printer). Control-port
`printer-flush` is the same flush without the UI flash. See **Printer (ImageWriter
II)**.

**[Reset]** performs a warm reset of the emulated Apple 2 and preserves its running
state: it resumes automatically if it was running, or remains paused if it was
stopped. Any pending assembler-queued run is cancelled.

**F8** is the keyboard stand-in for CTRL+RESET (macOS often eats Control+F-keys).
**Alt+F8** is CTRL+Open-Apple+RESET (cold start / banner boot). Hold
**Right Command** (macOS) or **Right Windows** (Closed-Apple) and press **F8**
for the Enhanced //e built-in self-test.

## Debugger

The Debugger tab shows runtime counters and the call stack.

### Counters

| Counter | Meaning |
|---------|---------|
| State / Turbo / PC / Stop | Current run state, turbo label, PC, and stop reason |
| CPU cycles | Total 6502/65C02 cycles executed |
| Machine | Master cycle counter |
| Frame | Frame number, cycle within frame, dropped frames |

### Step Counters

```
Step - CPU: 5  Machine: 5
```

The two numbers are the same CPU-cycle and machine-cycle totals as the rows above,
counted from startup. They are not cleared when you step or run. **CPU** is cycles
the processor spent executing. **Machine** includes time the video or a peripheral
held the bus.

### Call Stack

The call stack shows the chain of active JSR calls reconstructed from the hardware
stack each frame. Entries have the form:

```
E69E   JSR OLDRST
```

| Part | Meaning |
|------|---------|
| `E69E` | Address of the JSR instruction |
| `JSR OLDRST` | The destination. A known symbol replaces the hex address; otherwise you see `JSR FF59` |

Clicking either cell moves the Disassembly view cursor to that address.
Up to 16 entries are shown, and the Misc panel scrolls with them.

## Breakpoints

The Breakpoints tab always shows the heading **Breakpoints** and a **[New]** button.
With nothing set, the tab says `No breakpoints set`. **[New]** opens the Breakpoint
Editor. **[Clear All]** sits at the bottom when two or more breakpoints are present.

### Breakpoint Types

| Type | Trigger condition |
|------|-------------------|
| Execute | CPU fetches an instruction at the address |
| Read | CPU reads from the address or range |
| Write | CPU writes to the address or range |

### BRK

When **Pause on BRK** is enabled (Configure -> Machine, or `[config] pause_on_brk`), a
`BRK` opcode (`$00`) pauses the emulator with no breakpoint needed. The CPU does not
execute it; the instruction is intercepted before the stack is touched, and the window
title (see **Window Title**) ends with `Paused (BRK)`.

This usually means execution has reached uninitialized memory, passed the end of a
program, or followed a corrupted jump. Letting BRK execute can push repeatedly onto the
stack and wrap the stack pointer through `$0100-$01FF`. Pausing at the first BRK lets you
inspect the failure before the stack is overwritten.

**Pause on BRK is off by default.** Turn it on when you want the crash aid above. A
single explicit step (**F11**) always executes a BRK normally, since you asked for that
exact instruction; when the pause is on, it also applies to free-running execution (Run,
Step Over, Step Out, and run-N commands).

### Breakpoint List Format

Each entry in the list shows a label and action buttons:

```
X [C123-C1FF] (5:10)  [Edit] [Duplicate] [Disable] [View PC] [Clear]
```

| Part | Meaning |
|------|---------|
| `X`, `R`, `W` | Access, in that order. A breakpoint can show more than one letter, such as `XRW` |
| `[C123]` | Address; or `[C123-C1FF]` for a range |
| `(5)` | Hit count, always shown |
| `(5:10)` | Hit count and the repeat countdown, when the counter is on |

- **[Edit]** opens the Breakpoint Editor.
- **[Duplicate]** adds a copy of that breakpoint.
- **[Disable]** / **[Enable]** toggles the breakpoint without removing it.
- **[View PC]** moves the Disassembly cursor to the breakpoint address.
- **[Clear]** deletes the breakpoint.

Breakpoints are persisted in the INI file under the `[DEBUG]` section.

### Breakpoint Editor

The editor dialog lets you set the address (or address range), access type, mapping
filter, action, and counters for a breakpoint.

**Access** options: `Execute`, `Read`, `Write`.

**Mapping** is three independent rows:

| Row | Choices |
|-----|---------|
| RAM | Map / Main / Aux |
| C100 | Map / ROM |
| D000 | Map / LC1 / LC2 / ROM |

`Map` means fire regardless of the current banking for that region.

**Range**: check to enter a second address; any access in `[start, end]` triggers the
breakpoint.

**Actions**:

| Action | Parameter field | Effect |
|--------|-----------------|--------|
| Break | - | Pause execution (default) |
| Fast | - | Switch turbo to `max` |
| Slow | - | Switch turbo to 1 MHz |
| Swap | Slot + queue step | Advance a Disk II queue (see below) |
| Type | Text | Inject text as Apple keystrokes when the breakpoint fires |

When Swap or Type is unchecked, its parameter field is grayed out.

**Swap parameter format:**

| Form | Meaning |
|------|---------|
| `+N` | Move forward N steps in the queue (wraps) |
| `-N` | Move backward N steps in the queue (wraps) |
| `N` | Mount the Nth disk in the queue, 1-based (wraps if out of range) |
| empty or `0` | Same as `+1`: the next image on drive 0 |

The slot field is the Disk II controller slot (`1..7`). Drive 1 is not swapped.
Slot `0` is accepted in the editor and then fails when the breakpoint fires.

**Counter**: leave **Use Counter** off to fire on every hit. With it on, hit count
`N` and repeat `M` fire on the Nth hit and then every Mth hit. Repeat `0` fires
once and disables the breakpoint. Initial `0` with repeat `0` still fires on the
first hit and then disables.

**Type text format:**

The Type field uses an escape-based input encoding. Literal printable characters
(space through `~`) are typed as Apple keystrokes; newlines become Return. `\[`
introduces a named token. Names are case-insensitive. Up to 128 events per sequence.

| Form | Meaning |
|------|---------|
| `\[OA]` `\[OA+]` `\[OA-]` | Open-Apple pulse / hold / release |
| `\[CA]` `\[CA+]` `\[CA-]` | Closed-Apple pulse / hold / release |
| `\[B0]` `\[B1]` | Gameport buttons (with `+` / `-` hold forms) |
| `\[RESET]` | Warm reset (CTRL+RESET); live OA/CA are kept (CA = //e self-test) |
| `\[COLDRESET]` | Cold reset (CTRL+Open-Apple+RESET) |
| `\[W:N]` / `\[WAIT:N]` | Wait N keypress units |
| `\[J1X=n]` `\[J1Y=n]` | Stick 1 axes `0..255` (`128` = center); `J2` is stick 2 |
| `\[J1XL]` `\[J1XR]` `\[J1YU]` `\[J1YD]` | Stick 1 extremes |
| `\[J1XC]` `\[J1YC]` `\[J1C]` | Center one or both axes |

Bare `OA` / `CA` / `B0` / `B1` tokens pulse (assert, wait one unit, deassert).
Clipboard paste (**Alt+Ins**) is always plain text; it does not parse this language.

Examples:

```
\[OA]Y               Open-Apple+Y, then release
CATALOG\r            Type CATALOG and press Return
\[W:4]\[RESET]       Wait, then warm reset
\[CA+]\[RESET]       Enhanced //e self-test (hold Closed-Apple through reset)
\[J1YU]\[B0]         Stick 1 up and fire
```

Setting an execute breakpoint from the keyboard while the cursor is in the Disassembly
view is faster: position the cursor and press **Alt+B**. A second press removes the
breakpoint.

## Hardware

The Hardware tab provides a view of the emulated Apple 2 using data from the most
recent runtime snapshot.

The first line is the model (`//e Enhanced` or `][+`).

**Display** rows show the actual soft-switch state and, when **Override** is checked,
a display-only checkbox. Override does not change the hardware; it only changes what
the host paints. This is useful when drawing to an off-screen buffer: turn override
on, set PAGE2 or HIRES as needed, and watch the hidden page. Turning override off
restores the real switches.

| Address | Name | Meaning |
|---------|------|---------|
| $C00D | 80COL | 80-column display |
| $C00F | ALTCHAR | Alternate character set |
| $C051 | TEXT | Text mode |
| $C053 | MIXED | Graphics with four text lines at the bottom |
| $C055 | PAGE2 | Display from $800/$4000 instead of $400/$2000 |
| $C057 | HIRES | High-resolution graphics |
| $C05E | DHIRES | Double-resolution graphics |

**Banking** rows are read-only:

| Address | Name | Meaning |
|---------|------|---------|
| $C001 | 80STORE | Display memory follows PAGE2 independently of RAMRD/WRT |
| $C003 | RAMRD | CPU reads aux $0200-$BFFF (see 80STORE) |
| $C005 | RAMWRT | CPU writes aux $0200-$BFFF (see 80STORE) |
| $C009 | ALTZP | Zero page and stack are in aux |
| $C08X | LC_READ | RAM vs ROM at $D000-$FFFF |
| $C08X | LC_WRITE | Write-enable Language Card RAM |
| $C08X | LC_BANK2 | Language Card bank 2 vs bank 1 |
| $C007 | CXROM | Internal $C100-$CFFF ROM |
| $C00B | C3ROM off | Slot 3 ROM vs internal $C300 ROM |

Addresses work in pairs on hardware (even/odd set and clear). The table shows the
latched result, not the poke that produced it.

## Assembler

The Assembler tab provides access to the integrated two-pass 6502 assembler.

### Assembler Controls

| Field | Meaning |
|-------|---------|
| File Name | Path to the root assembly source file; use **Browse...** to pick |
| Assemble at | Optional host origin. When checked, assemble with this hex default (default `$8000`). When unchecked, the source must set its own origin (`* =` / `.org`); the host supplies `$0000` as a placeholder only |
| Auto-run at | When checked, after a successful assembly sets PC to this hex address and resumes |
| MLI launch | When checked (requires Auto-run), auto-run only if the CPU-visible byte at `$BF00` is `$4C` (ProDOS MLI JMP). Mutually exclusive with **Reset machine** |
| Reset machine | If checked, resets the machine before assembling. Mutually exclusive with **MLI launch** |
| Rearm one-shots | If checked, re-enables every auto-disabled one-shot breakpoint (`repeat = 0`) and resets its hit counter before assembling |
| **[Assemble]** | Assembles the source and loads bytes into Apple RAM |

After configuring the source and options once, **Shift+Alt+A** invokes the same
action globally without opening the panel.

When **Reset machine** is checked (the default), assembly waits for the machine to
come back from reset before writing code. When it is unchecked, the assembler writes
directly into live RAM in whatever state the machine is in. If **Auto-run at** is
also set, the emulator immediately jumps to that address and resumes execution.

**MLI launch** does not change assemble itself - `file=` HostFS outputs and memory
`dest=` writes still happen. It only gates the post-success auto-run chain: after a
successful assemble, a2m reads the CPU-visible byte at `$BF00`. If it is `$4C`,
auto-run proceeds as usual (so a user shim can `JSR $BF00`). If not, assemble still
succeeds, auto-run is skipped, and a notice reports that ProDOS MLI was not present.
Turning **Auto-run** off clears and disables **MLI launch**. Checking **MLI launch**
clears **Reset machine**, and checking **Reset machine** clears **MLI launch**
(Assembler Reset is a warm reset that remaps language-card reads to ROM, so an
immediate MLI call would be unsafe). See `samples/apple2/asm_mli_launch/` for a SET_PREFIX
+ BIN open/read/JMP shim meant to run under live ProDOS (for example HostFS).

**Rearm one-shots** is useful during iterative development: set a breakpoint with
`repeat = 0` so it fires exactly once, then check this box so each re-assemble brings
it back to life without manual re-enabling.

Assembler labels are exported to the debugger symbol table immediately after a
successful assembly, and appear in the Disassembly view.

If assembly fails, a scrollable error dialog shows each error with its source file and
line number.

Apple ][+ starts in 6502 mode; Apple //e Enhanced starts in 65C02 mode. A source
directive can override that initial profile.

### Assembler INI persistence

The following assembler settings are saved in the `[assembler]` section of the INI
file and restored on next launch. All keys are optional.

```
[assembler]
file           = path/to/source.asm   ; path to source file (relative to INI or absolute)
address        = 8000                 ; hex load/assembly origin address
use_address    = yes                  ; apply address as host origin (default: yes)
run_address    = 8000                 ; hex auto-run address
auto_run       = no                   ; jump to run address after assembly (default: no)
mli_launch     = no                   ; gate auto-run on $BF00 == $4C (default: no)
reset          = yes                  ; Reset machine before assembling (default: yes)
rearm_oneshots = no                   ; Rearm one-shot breakpoints before assembling (default: no)
auto_adjust_segments = no             ; stored with the other assembler settings
```

The Assembler tab and **Shift+Alt+A** always assemble with segment auto-adjust
off. Turn it on from the control port with `auto-adjust-segments=1`, or from
am65 with `-A` / `--auto-adjust-segments`. The INI key is saved and is not read
by the Assemble button.

When auto-adjust is on, an overlap detected during pass 1 causes up to three
fresh layout retries using the assembler's suggested starts. Pass 2 only runs
after the layout no longer overlaps. The source file is not changed; after a
successful adjusted assembly, an **Assembly Adjustments** dialog lists the
`.segdef` addresses to copy back into the source.

### Assembler Language

The assembler supports standard 6502 mnemonics and addressing modes. The //e Enhanced
profile also accepts 65C02 opcodes unless the source selects `.6502`.

**Comments:** `;` begins a comment; everything after it on the line is ignored.

**Labels:** start with a letter or `_`, may contain letters, digits, and `_`, and end
with `:`.

**Variables:** assigned with `ident = expr`. Postfix `++` and `--` modify the variable
as a prefix operation: `lda #i++` loads the value after increment.

**Current address:** `*` reads the current output address - the address of the
instruction or line being assembled, following the standard assembler convention. For
example `jmp *` assembles a self-loop.

```
* = $6000
a = *       ; a = $6000
jmp *       ; jmp $6000 (self-loop)
```

**Numbers:**

| Prefix | Base |
|--------|------|
| `$` | Hexadecimal |
| `%` | Binary |
| `0` | Octal |
| `1`-`9` | Decimal |

**Expressions** support the full C precedence table:

| Operators | Notes |
|-----------|-------|
| `*`, `:`, numbers, variables, `(` | Atoms |
| `+`, `-`, `<`, `>`, `~` | Unary: plus, minus, low byte, high byte, bitwise NOT |
| `**` | Exponentiation |
| `*`, `/`, `%` | Multiply, divide, modulo |
| `+`, `-` | Add, subtract |
| `<<`, `>>` | Shift left, shift right |
| `.lt`, `.le`, `.gt`, `.ge` | Relational comparison |
| `.eq`, `.ne` | Equality, inequality |
| `&` | Bitwise AND |
| `^` | Bitwise XOR |
| `\|` | Bitwise OR |
| `&&`, `\|\|` | Logical AND, OR |
| `?`, `:` | Ternary conditional |

The ternary form is `condition ? true-expr : false-expr`.

### Directives

| Directive | Meaning |
|-----------|---------|
| `.org n` or `* = n` | Set assembly origin to address n |
| `.byte b[,b]*` | Emit one or more bytes (strings accepted) |
| `.word w[,w]*` | Emit 16-bit little-endian words |
| `.addr w[,w]*` | Synonym for `.word` |
| `.dword dw[,dw]*` | Emit 32-bit little-endian double-words |
| `.qword qw[,qw]*` | Emit 64-bit little-endian quad-words |
| `.drow w[,w]*` | Emit 16-bit big-endian words |
| `.drowd dw[,dw]*` | Emit 32-bit big-endian double-words |
| `.drowq qw[,qw]*` | Emit 64-bit big-endian quad-words |
| `.res l[,b]` | Reserve `l` bytes, filled with `b` (default `$00`) |
| `.align v` | Advance to the next power-of-two boundary of `v`, padding with zeros. `v` has to be a power of two greater than zero |
| `.string "s"` or `.asciiz "s"` | Emit string bytes; `.asciiz` appends a `\0` |
| `.strcode e` | Set a per-character mapping expression using `_`; see below |
| `.include "f"` | Include and assemble another source file |
| `.incbin "f"` | Include a binary file verbatim |
| `.search "dir"` | Append a directory to the include/incbin search list (see Paths) |
| `.define name text` | Text substitution on word boundaries, skipping string literals |
| `.if cond` | Conditional assembly; condition uses `.lt .le .gt .ge .eq .ne .defined` |
| `.else` | Alternate branch of `.if` |
| `.endif` | End of conditional block |
| `.for init, cond, iter` | Loop with initialization, condition, and iteration clauses |
| `.endfor` | End of `.for` loop |
| `.repeat n[,v]` | Repeat block `n` times; optional counter variable `v` |
| `.endrepeat` / `.endrep` | End of `.repeat` block |
| `.macro name [args]` | Define a macro with optional parameter list |
| `.endmacro` | End of macro definition |
| `.local name` | Macro-local label; expanded to a unique name at call time |
| `.scope [name] [file="f"\|prg="f"] [dest="d"]` | Open a scope namespace; anonymous if no name given. `name` may be a bare identifier or a quoted identifier (`"name"`). `file=` (raw) / `prg=` (Commodore PRG) / `dest=` create a host-resolved output target; `file=` and `prg=` are mutually exclusive |
| `.endscope` | Close the innermost scope (and end any output redirect) |
| `.proc name` | Open a named procedure (a named scope) |
| `.endproc` | Close the innermost proc |
| `.segdef "n",addr[,flags]` | Define a named segment at `addr`. Flags (comma-separated) are `emit`/`noemit` (suppress output), `locked` (pin the address), `reclaimable` (emitted contents may be reused), and `overlap_reclaimable` (a `noemit` segment may overlap reclaimable contents) |
| `.segdef "n",end=addr[,flags]` | Define a segment whose inclusive last address is `addr`. Its start is derived from its size. Both `emit` and `noemit` are allowed; it is implicitly locked |
| `.segdef "n",after="host"[,flags]` | Define a segment whose start is the exclusive end of a previously defined non-empty segment. Chains remain contiguous and move as one unit during auto-adjust |
| `.segdef "n",reclaim="host"` | Define a reclaim segment overlaying an emitted `host`: implicitly `noemit`, inherits the host's start, sized no larger than the host, and moves with it if auto-adjust relocates the host |
| `.segment "n"` | Activate the named segment; `.segment ""` returns to native mode |
| `.assert expr[, "msg"]` | Fail assembly when `expr` is zero, after segment layout has converged. See Layout assertions |
| `.error "message"` | Fail assembly at this line with `message`. See Explicit diagnostics |
| `.warning "message"` | Report `message` and continue assembly. See Explicit diagnostics |
| `.6502` | Restrict to 6502 opcodes |
| `.65c02` | Allow 65C02 opcodes |
| `.rockwell` | Allow 65C02 plus Rockwell RMB/SMB and BBR/BBS operations |
| `.wdc` | Allow the Rockwell profile plus WDC WAI and STP |

**Paths:** `.include` and `.incbin` resolve relative to the directory of the
**including** file first. If that miss fails, they try each directory on the search
list, using the include string as written (no basename strip). Search directories come
from:

1. Host / CLI seeds: `am65 -I <dir>` (repeatable; paths are relative to the process
   working directory), or the same API used by an emulator host
2. In-source `.search "dir"` (resolved relative to the file that contains it)

`-I` entries are applied first; `.search` appends after them. Duplicate resolved
directories are ignored. `.search` only affects `.include` / `.incbin` that appear
**after** it. An empty or missing search directory fails the assemble. The
message text begins with `Warning:`.

```
.search "../shared"
.include "local.s"     ; beside this file if present
.include "shared.s"    ; else ../shared/shared.s
```

**`.byte` and strings:** `.byte` accepts strings as well as numeric expressions.
`.strcode` is not applied to string arguments of `.byte`.

### Macros

```
.macro name [arg [, arg]*]
    body
.endmacro
```

Arguments are substituted as text. Arguments that contain a comma must be wrapped in
double quotes: `"($55),y"`. Use `.local` inside a macro body to generate label names
that are unique per invocation.

```
.macro add_a_b a b
    clc
    lda a
    adc b
.endmacro

    add_a_b $12, $34
    add_a_b "($55),y", #12
```

### Scopes and Procs

`.proc` and `.scope` define namespaces that allow label reuse:

```
.proc loader
start:
    lda $C000
.endproc

.proc display
start:
    sta loader::start + 1    ; access a label in another scope
.endproc
```

Use `::` at the start of a name to resolve from the root scope. Labels in different
scopes do not collide.

A scope name may be written bare (`.scope game`) or quoted (`.scope "game"`); the two
forms are equivalent. Quoting is allowed for symmetry with `.segdef`, but because a
scope name is used in `::` qualified references (`game::start`), a quoted name must
still be a legal identifier -- it cannot contain spaces or other non-identifier
characters.

Anonymous scopes (`.scope` without a name) are useful inside
loops to prevent iteration labels from clashing:

```
.for i=0, i .lt 8, i++
  .scope
    addr = $C000 + i
  start:
    lda addr
  .endscope
.endfor
```

### Segments

Named segments let you lay out memory regions and switch between them:

```
.segdef "ZEROPAGE", $50, noemit
.segdef "CODE", $6000
.segdef "DATA", $8000

.segment "ZEROPAGE"
ptr:    .res 2

.segment "CODE"
main:
    lda (ptr),y
    ...

.segment "DATA"
table:  .byte $01,$02,$03
```

`noemit` segments advance the location counter but produce no output -- useful for
mapping zero-page variables without emitting placeholder bytes. A plain `noemit`
segment may not overlap any other segment; the explicit reuse forms below permit
intentional overlays.

An **end-anchored** segment is placed so its final byte occupies an inclusive fixed
address. This is useful for a BSS or variable area that should grow downward from the
top of available memory while code grows upward:

```
.segdef "BSS", end=$CFFF, noemit

.segment "BSS"
cursor: .res 2
buffer: .res $100
```

am65 first measures the segment, derives its start, and restarts pass 1 at the new
address. This happens whether or not segment auto-adjust is enabled, and repeats until
the start and size are stable. `end=` is inclusive, so a segment ending at `$FFFF` has
the internal exclusive end `$10000`. The segment must be non-empty and fit between
`$0000` and its requested end. It may use either `emit` or `noemit`, may be left and
re-entered with `.segment`, and acts as a locked anchor that auto-adjust never moves.

`.align` is allowed and is recalculated on every layout pass. If its constraints do
not permit a stable placement at the requested end, assembly fails with a
non-convergence error. Absolute `.org` and `* =` are rejected inside an end-anchored
segment because they would break relocation; relative `* +=` remains allowed.

An **after-linked** segment starts at the exclusive end of a previously defined,
non-empty segment. This expresses contiguous placement without inventing a seed
address:

```
.segdef "TITLE", $2000
.segdef "LOADING_ART", after="TITLE", reclaimable
.segdef "TABLES", after="LOADING_ART"
```

`after=` placement is resolved by restarting pass 1 until segment sizes and starts
stabilize, whether or not auto-adjust is enabled. An after-linked segment may itself
be named by a later `after=`, forming a chain; a segment may have only one direct
follower. Emitted and `noemit` members may be mixed in a chain.

For collision handling, the chain behaves as one layout unit. Auto-adjust changes
only its root address and recomputes every follower. A `locked` or end-anchored member
anchors the whole chain; auto-adjust reports a conflict rather than separating it.
Without auto-adjust, the relationship is still honored and any collision is reported
normally. The named host must appear earlier, must not be empty or a `reclaim=`
overlay, and a chain may not extend beyond `$FFFF`.

A **reclaim** segment piggybacks on an emitted "host" segment so a region can be
reused at runtime once the host's contents are consumed. The classic case is a title
image loaded as part of the executable and then relocated as the program starts,
freeing its load area for buffers and variables:

```
.segdef "TITLE", $2000              ; the image, emitted into the program
.segdef "REUSE", reclaim="TITLE"    ; buffers that reuse TITLE's space at runtime

.segment "REUSE"
buffer: .res $100                    ; lives at $2000, emits nothing
```

A reclaim segment is implicitly `noemit`, takes no address of its own (its labels
resolve into the host's memory), and is sized no larger than its host. It follows the
host automatically: if auto-adjust moves the host, the reclaim segment moves with it.
The host must be a previously defined, emitted segment. Consuming or relocating the
host before the reclaimed region is used is the programmer's responsibility -- the
assembler enforces only the address and size relationship, not the runtime ordering.

For independently placed storage, mark emitted segments `reclaimable` and give the
`noemit` storage segment `overlap_reclaimable`:

```
.segdef "TITLE", $B800, reclaimable
.segdef "LOADING_ART", $C200, reclaimable
.segdef "BSS", end=$CFFF, noemit, overlap_reclaimable
```

`BSS` retains its own derived address and may overlap any number of emitted
`reclaimable` segments, including different segments after an auto-adjust layout
change. It may not overlap ordinary emitted segments or other `noemit` segments.
Conversely, a plain `noemit` segment may not overlap a `reclaimable` segment. Both
sides must opt in. Auto-adjust does not move emitted segments merely to avoid an
`overlap_reclaimable` segment, and emitted segments still may not overlap each other.
Unlike `reclaim="host"`, this permission neither follows a particular host nor limits
the storage segment to one host's size. Ensuring all reclaimed contents are consumed
before the storage is used remains the programmer's responsibility.

Emitted segments are checked for overlap. Normally an overlap fails assembly and
prints a compacted set of suggested starts. With segment auto-adjust enabled, those
starts are applied temporarily and pass 1 is restarted up to three times. This
re-evaluates `.align` padding at each new start, so a first approximation that changes
segment sizes can converge on a later retry. The lowest segment remains the packing
anchor; subsequent emitted segments are packed contiguously in address order.

A `locked` segment is an anchor whose start address is never changed by auto-adjust --
use it for regions the hardware requires at a fixed address, such as an HGR page that
must stay at `$2000`. Lower segments are still packed around a locked segment, but if
they grow enough to overrun it, auto-adjust does not attempt to reshuffle the layout
around the anchor: assembly fails with an error naming the locked segment, leaving the
fix to the author. End-anchored segments are implicitly locked.

```
.segdef "CODE", $0800
.segdef "HGR",  $2000, locked   ; hires page -- must stay at $2000
```

### Layout assertions

`.assert expr` fails assembly when `expr` is zero. `.assert expr, "message"`
uses that message. The check runs after `end=`, `after=`, and auto-adjust have
settled, and a failure produces no output.

`startof("name")`, `endof("name")`, and `sizeof("name")` read a segment's final
inclusive start, exclusive end, and size. They are valid only inside `.assert`.
Names match `.segment` and are case-insensitive. `""` is the unnamed default
segment. `endof` is `$10000` when a segment ends on the byte at `$FFFF`. A
segment with no bytes has `sizeof` 0. An unknown name is an error. So is a name
that exists only on another output target.

The expression uses the usual operators (`.eq`, `.le`, and the rest). It sees
final symbol values in the scope where the `.assert` was written, not the value
a loop counter held on that source line. It cannot assign, use `++` or `--`,
read the location counter, or use anonymous labels. A query whose value is 0
fails on its own; compare it with `.eq` when address 0 is legal.

```
.segdef "TITLE", $2000
.segdef "CODE", after="TITLE"
.segment "TITLE"
    .res $1800
.segment "CODE"
start:
    .byte 0
.assert sizeof("TITLE") .le $2000, "title image is too large"
.assert endof("TITLE") .eq startof("CODE")
.assert startof("CODE") .eq start
```

### Explicit diagnostics

`.error "message"` fails assembly at that line. The diagnostic text is the
message, using the same escapes as `.string`. It is reported during pass 1,
and a failure produces no output. A `.error` in a skipped `.if` is ignored.

`.warning "message"` reports a warning and assembly continues. Output is still
written. The message uses the same escapes, and the same file and line. A
`.warning` in a skipped `.if` is ignored.

```
.if C64 .ne 1
    .error "This source requires the C64 target"
.endif
.warning "screen is not cleared"
```

### Strcode

`.strcode e` remaps string characters using the expression `e`. The variable `_` holds
the current character's ASCII value:

```
.strcode _ .ge 'A' && _ .le 'Z' ? _ - 'A' : _ .ge 'a' && _ .le 'z' ? _ - 'a' : _
.string "Hello"
```

This remaps A-Z to 0-25 and a-z to 0-25, leaving other characters unchanged. Restore
default behavior with `.strcode _`. Quoted escape sequences (`\n`, `\r`, `\t`, `\0`,
`\\`, `\xNN`, `\0NN` octal) are processed in strings but are not passed through
`.strcode`.

### Named Output Targets

A named `.scope` can send its output to a separate file or to a named memory bank, so
a single source can build several binaries in one pass -- a loader plus a game, a main
program plus overlays, and so on:

```
* = $0800
        ; ... loader code, written to the default output ...

.scope game file="game.bin" dest="main"
    * = $6000
main:
        inc $C034
        jmp main
.endscope
```

Everything between the named `.scope file="..."` / `prg="..."` and its `.endscope` is
assembled into its own output image; code outside goes to the default output. Labels
remain visible across files through the normal scope rules (`game::main`), so the
loader can reference addresses in the game and vice versa. `file=` writes a raw image;
`prg=` writes a Commodore PRG (little-endian load address = lowest address emitted for
that target, then the payload). `file=` and `prg=` are mutually exclusive.

The assembler core passes the host-file path, write format, and `dest=` to its host.
Command-line `am65` uses `file=` / `prg=` to create a separate binary and accepts but
ignores `dest=`. A `dest=`-only scope therefore continues writing into its parent file
image. Pass `--prg` on the CLI to apply the same PRG header to the default `-o` output.

In the emulator the attributes are orthogonal:

| Attributes | Effect |
|---|---|
| `dest=` only | Write bytes into the named memory bank(s) |
| `file=` / `prg=` only | Write a host file beside the assembled source (raw vs PRG); do not poke memory |
| both | Write memory and a host file |
| neither | Default unnamed output (current map view) |

Valid Apple II destinations are `map`, `main`, `aux`, `lc1`, and `lc2`
(case-insensitive), and independent selections may be combined, for example
`dest="aux,lc2"`. Unsupported names are assembly errors. Relative `file=` / `prg=`
paths resolve against the directory of the assembled source. If that directory is also
a HostFS mount root (or under one), the volume is rescanned so the guest sees the
new file.

### Build-Time Detection

The define `AM65` distinguishes how the source is being assembled: it is `1` under the
command-line `am65` tool and `0` when assembled by the in-emulator Assembler tab. The
emulator also predefines `APPLE2=1`; standalone `am65` defines no machine symbol. Use
these to switch behaviour between a live-poke session and a file build:

```
.if AM65
    * = $0800           ; standalone build: normal load address
.else
    * = $6000           ; live in the emulator: assemble into spare RAM
.endif
```

Additional build flags can be injected from the command line with `-D name[=value]`
(see below) and tested the same way.

### Command-Line Assembler (am65)

`am65` is a standalone build of the same assembler, for use in scripts and makefiles.
By default it writes raw binary files rather than poking live memory. Pass `--prg` (or
use `.scope ... prg="..."`) to write Commodore PRG files with a two-byte load-address
header.

```
am65 -i <infile> [-o <outfile>] [--prg] [-a <addr>] [-s <symfile|->]
     [-C <6502|65c02|rockwell|wdc>] [-D name[=value]]...
     [-I <dir>]... [--auto-adjust-segments] [-v] [-h]
```

| Switch | Effect |
|--------|--------|
| `-i <infile>` | Assembly source to assemble (required) |
| `-o <outfile>` | Binary output for the default (unnamed) target |
| `--prg` | Write `-o` as a Commodore PRG: 2-byte LE load address = lowest address emitted, then the payload. Named scopes use `file=` (raw) or `prg=` (PRG) instead |
| `-a <addr>` | Assembly origin of the default target (default `$0000`; accepts `$hex`, `0xhex`, or decimal). Not needed if the source sets its own origin with `* =` / `.org` / `.segdef` |
| `-s <symfile\|->` | Write an address-then-name symbol listing (four hex digits, two spaces, one name). Equates are included. `SEGMENTS` is not loaded. One output file or fewer: that path, or stdout for `-`, gets every symbol. Two or more: do not create `<symfile>`; write `<file>.sym` beside each output that was written |
| `-C`, `--cpu <name>` | Select the initial CPU profile (default `6502`) |
| `-D name[=value]` | Predefine a text define (value defaults to `1`); repeatable |
| `-I <dir>` | Add an include/incbin search directory (cwd-relative); repeatable; same list as `.search`, tried before `.search` |
| `-A`, `--auto-adjust-segments` | Retry overlapping pass-1 layouts up to three times using suggested starts |
| `-v` | Verbose: hex-dump each target's emitted bytes |
| `-h` | Show usage |

Each output file contains exactly the range of addresses the source emitted into
(plus a 2-byte PRG header when `--prg` / `prg=` is used). Named `.scope file="..."` /
`prg="..."` targets are written to their own files. Relative `file=` / `prg=` and `-o`
paths are relative to the current working directory; absolute paths are unchanged.
(In the emulator Assembler tab, relative `file=` / `prg=` still resolve beside the
assembled source -- see above.) `dest=` is accepted but ignored. `AM65` is predefined
to `1`; no emulator machine symbol is predefined.

`-s` writes address then name: four uppercase hex digits, two spaces, and one
name token (`C00D  done`). Equates (`name = expr`) are included at their final
value. Anonymous labels and macro locals are omitted. The token is the scoped
walk name (`chooser::start`); the debugger shows the leaf after the last `::`.
A `SEGMENTS` block follows the names and is not loaded as symbols. When the
assembly has one output file or none, `-s <path>` and `-s -` write that
combined listing (every symbol, every target's segments), including after a
failed assemble. When two or more output files emitted bytes, `-s -` still
prints the combined listing and also writes `<file>.sym` beside each output
whose binary was written. `-s <path>` does not create `<path>`; it writes
those sidecars and prints `-s <path> ignored; wrote symbol sidecars beside N output files`
on stderr, including when the assemble failed and no sidecar was written.
Sidecars require a successful assemble and a written binary.
Inside the emulator, a host-file target (`file=` / `prg=`) writes the same
`<file>.sym` beside the program after that binary is written. A memory-only
target does not. Loading the sidecar later keeps those names across the next
assemble, which clears assembler-sourced symbols.

When that symbol file is created and the assemble succeeded, am65 also
writes a source map beside it. A path ending in `.sym`, in any ASCII
letter case, is named with `.srcmap` instead: `prog.bin.sym` becomes
`prog.bin.srcmap`, and `FOO.SYM` becomes `FOO.srcmap`. Any other symbol
path appends `.srcmap`, so `listing.txt` becomes `listing.txt.srcmap`.
`-s -` writes no map. With one output file or none, the map is still
written when the binary write failed. With two or more, a map is written
only beside a `<file>.sym` that was written. Loading a symbol file opens
the sibling when it is present. A missing or malformed map is ignored and
is not imported as symbols. The next assemble leaves a loaded map in
place. A span from the assemble that just wrote memory wins at an
address both maps cover.

```
am65 -i alt/root.asm -I shared -o out.bin
am65 -i demo.asm -o loader.bin -a $0800 -D VERSION=3 -s symbols.txt
am65 -i demo.asm -o loader.prg --prg
```

Sample sources live in `samples/apple2/`.

## Inspector

The Inspector tab (Misc -> Inspector) records machine checkpoints so you can scrub
back through recent history. Recording is off by default; turn it on with the
**Record** checkbox on that tab (or `--inspector` / `[debug] inspector=1`).

Open Debug Mode (**F9**), select Misc -> Inspector, enable **Record**, run a bit,
**Pause**, then **Inspect**. You start at the paused live NOW endpoint. The slider
selects recorded snapshots only - never a point between them. Drag to preview the
paired picture (or pink when that picture has been evicted). The Snapshot row shows
landed and preview positions while dragging (for example `382 of 507/729`). Release
lands the snapshot; the thumb stays put while that land completes. The far-right
endpoint is live NOW. Leaving Inspector restores that NOW presentation and stays
paused, so the CRT does not jump.

**[-]** / **[+]** move to the adjacent snapshot. **F12** re-executes toward live and
stops at a breakpoint or at live; you stay in Inspect. Leaving and immediately
re-entering without a machine change reuses the same NOW endpoint. **Alt+Left**
(set PC from the Disassembly cursor) is unbound while Inspecting.

**Forensics...** (or **Alt+R**) opens the full-window FIND UI over the CPU flight
recorder. Land before / Land exact jump Inspect to a FIND hit's cycle; they do not
drive the scrubber. A successful land opens the debugger on the Inspector tab. See
**Forensics**.

Breakpoints are one list in live and time travel. **Alt+B** toggles execute at the
Disassembly cursor. Memory and register pokes are rejected while Inspect is on.

**Record** does not arm or stop the CPU flight recorder (HST1 / Forensics). Those
are independent toggles.

A guest disk write that succeeds drops earlier history: the scrubber's left edge
becomes that write. Finite and `max` turbo keep one continuous Inspector window
unless `inspector_off_on_max` is on (then Record is wiped on enter `max`).
`history_off_on_max` affects only the separate CPU flight recorder.

Budgets for the checkpoint ring and the CPU flight recorder are `[debug]`
keys and the `--inspector-memory` / `--history-memory` flags. The frame ring
budget is `[debug] frame_ring_memory_mb` only.

## Configure

The Configure dialog (opened from **[Configure...]** in **Misc -> Machine**) has three
tabs: **Machine**, **Emulator**, and **Paths**. Shared controls for the INI file sit
below the tab body on every tab.

### Machine

| Control | Effect |
|---------|--------|
| Model | `//e Enhanced` or `][+`; applying a change power-cycles the machine |
| Slot 1-7 | Card in that slot: `Empty`, `Disk II`, `SmartPort`, `Mockingboard`, or `Super Serial`. Only one Mockingboard and one Super Serial Card are allowed; choosing a second slot clears the first. Installing Super Serial implies the ImageWriter II host-page sink. Applying a changed layout power-cycles the machine |
| Keyboard Joystick | `Off`, `Stick 1`, or `Stick 2`, plus the `Numpad` or `WASD` key layout |
| Swap fire keys | While the stick is on: Space is button 0 and fire 0 is button 1 (WASD-friendly). Off when the stick is Off |
| No Slot Clock (//e) | Dallas no-slot clock under the //e CD ROM. On by default. Applies live. The ][+ keeps the switch and does not answer. ProDOS needs a clock driver |
| Turbo | Comma-separated ladder, e.g. `1,max` or `1,4,8,max` |
| History off on max | Pause only the CPU flight recorder while turbo is `max` (faster free-run) |
| Inspector off on max (wipe Record) | When on: wipe Inspector Record (+ film) on enter `max`; restore empty Record on leave if it was on (default off) |
| Pause on BRK | Auto-pause free-run at the next `BRK` (`$00`) as a crash aid; off by default; applies live |
| Show disk LEDs | Draw green (Disk II motor-on) and red (write activity) LEDs in the window corner |

The Keyboard Joystick stick selector matches the runtime **Shift+Alt+1** /
**Shift+Alt+2** assignment; either place can change the active stick. Change the
layout here or with **Shift+Alt+M**. Default is Off; the layout default is Numpad
when the stick is enabled.

### Emulator

| Control | Effect |
|---------|--------|
| Scroll Wheel Speed | Number of rows scrolled per wheel click (1-100) |
| Original DEL behaviour | Backspace sends Apple II DEL (`$7F`) instead of cursor-left (`$08`). The physical Delete key always sends DEL |
| Symbol Files | Add symbol files and display the comma-separated list of selected files. Paths load at startup and again when Configure applies a changed list; labels appear in Disassembly / Symbol Lookup after the next symbol poll (no assemble required) |
| Colour / Mono | Colour uses artefact colour (HGR neighbour LUT, DHGR 5-bit window). Mono paints discrete on/off bits in the selected phosphor. Live preview; Cancel restores the decoder that was active when Configure opened |
| Mono Mode | Phosphor for Mono, and the target **Shift+Alt+C** switches to: White, Green, or Amber. Editable while Colour is selected |
| True Aspect Ratio | Keep the Apple's square-pixel shape, 280 by 192; off stretches the picture to fill the view |
| CRT Smoothing | Filter the picture instead of showing hard pixel edges; forced on by CRT Scanlines and CRT Curvature |
| CRT Scanlines | Simulate the dark gap between raster lines; the slider sets strength from 1-100% |
| CRT Curvature | Bend the picture toward a curved CRT surface; the slider sets amount from 1-100% |

The CRT controls are a live preview: checkboxes and sliders update the Apple 2 display
while Configure remains open. Colour / Mono and Mono Mode are the same: they repaint
the current frame immediately. **[Cancel]** or the dialog close button restores the
values that were active when Configure opened. **[OK]** accepts them. All three
effects are optional and independent; with them disabled, a2m uses the original
rectangular render path.

**Shift+Alt+C** toggles Colour and the configured Mono Mode. It works with Debug Mode
closed. While Configure is open it moves the radios (Cancel still undoes). Lo-res
cells stay solid fills in 16 spaced phosphor shades; HGR and DHGR drop artefact
colour and show the raw bits.

### Paths

The Paths tab holds the default browse folders. Each field starts empty (the browser
then opens in the current working directory) and updates as you pick files. Paths are
shown and stored relative to the INI file's directory, and each row has a **[...]**
button that opens a folder picker:

| Field | Used by |
|-------|---------|
| assembler | Select Assembler Source |
| floppy | Insert Disk II images |
| smartport | Insert SmartPort volumes |
| binary | Load/Save Binary |
| basic | Load/Save Applesoft text |
| snapshot | Save/Load State - and the quicksave folder (Shift+Alt+> / <) |
| printer | ImageWriter host page output folder (default `prints`) |

Edits to the browse folders take effect on the next browse immediately. The folder
picker's **[Use This Folder]** button selects the folder currently shown. **[Save
Paths Only]** rewrites just the browse folders (and current media paths) into the
named INI file, leaving every other setting untouched; it is a silent no-op if no
INI file is set.

### INI File

Below the tab body, the Configure dialog shows the INI file path and a **[...]**
button. Changing the path prompts a2m to parse the selected file immediately.

**Auto-save INI on Quit** enables persistent save-on-quit behavior by writing `Save=yes`
under `[config]`. When that box is ticked, quitting the emulator writes the current
settings to the named INI file.

| Button | Effect |
|--------|--------|
| **[Save INI now]** | Apply the dialog settings and write the INI file immediately (including the current window size and layout splitters); Configure stays open |
| **[OK]** | Apply the dialog. When Auto-save is on, this also writes the INI. Quit still saves when Auto-save is on |
| **[Cancel]** | Discard dialog changes |

With `--nosaveini`, the Auto-save checkbox is replaced by the words **Saving disabled**.
**[Save INI now]** and **[Save Paths Only]** are still on the dialog, and neither
writes a file.

## INI Files

a2m reads `a2m.ini` from the current directory by default. Use `--inifile <path>` to
load a different file, or `--noini` to skip loading entirely. Opening `a2m.app`
from Finder uses `~/Library/Application Support/a2m/a2m.ini` instead, and appends
messages to `~/Library/Logs/a2m.log`.

Relative paths in the INI (disks, browse folders, assembler source, symbols) are
resolved against the directory that contains the INI file, not against the process
working directory. Absolute paths stay absolute. On save, paths near the INI (under
it, or a close sibling via at most two `..` steps) are rewritten relative so a
movable install stays portable; farther absolute paths are kept absolute.

Command-line media paths (`--disk`, `--hd`, and similar) stay relative to the shell's
current directory.

a2m writes the section names shown below. `[machine]` and `[Machine]` are both
read for the model and the no-slot clock. `[Window]`, `[Slots]`, `[DiskII]`, and
`[SmartPort]` also accept that same name in the other letter case. The other
sections are read with the spelling shown here. Keys are case-sensitive, except
the breakpoint tokens under `[DEBUG]`. A comment line starts with `#` or `;`.
Saving from the emulator removes comments.

### [machine]

| Key | Value |
|-----|-------|
| `model` | `enh` (//e Enhanced, default) or `plus` (][+) |
| `noslot_clock` | `true`/`false`; Dallas no-slot clock under the //e CD ROM (default `true`) |

### [Slots]

| Key | Value |
|-----|-------|
| `slot1` ... `slot7` | `empty`, `diskii`, `smartport`, `mockingboard`, or `ssc` |

Default layout: slot 4 Mockingboard, slot 6 Disk II, slot 7 SmartPort, others empty.
Only one `ssc` (Super Serial) is allowed; placing a second clears the first.
Presence of an SSC implies the ImageWriter II sink (there is no `[printer] enabled=`).

### [config]

| Key | Value |
|-----|-------|
| `Save` | `yes` -- save INI on quit |
| `turbo_speeds` | Comma-separated turbo ladder, e.g. `1,max` |
| `log_level` | `all`, `warn` (default), `error`, or `none`; host log policy (also `--log-level`). Does not mute CLI/usage errors on stderr. |
| `scroll_wheel_lines` | Integer; lines scrolled per wheel click |
| `original_del` | `true`/`false`; Backspace sends `$7F` instead of `$08` |
| `symbol_files` | Comma-separated list of symbol file paths (loaded at startup and when Configure applies a changed list) |
| `pause_on_brk` | `true`/`false`; when true, free-run auto-pauses at the next `BRK` (`$00`). Absent/false (default) executes BRK like hardware |
| `disk_leds` | `true`/`false`; show disk activity LEDs (also written as `[disk] show_disk_leds`) |

### [Video]

| Key | Value |
|-----|-------|
| `true_aspect` | `true`/`false`; true keeps the 280 by 192 square-pixel shape, false fills the view |
| `colour` | `true`/`false`; true is the artefact colour decoder (also read from `color`) |
| `mono_mode` | `white`, `green`, or `amber`; phosphor for Mono and for **Shift+Alt+C** |
| `crt_smoothing` | `true`/`false`; filter the picture rather than show hard pixel edges |
| `crt_scanlines` | `true`/`false`; enable scanlines |
| `crt_scanline_strength` | Integer 1-100; scanline darkness (default `35`) |
| `crt_curvature` | `true`/`false`; enable curved-screen distortion |
| `crt_curvature_amount` | Integer 1-100; curvature amount (default `30`) |

### [input]

| Key | Value |
|-----|-------|
| `keyboard_joystick_layout` | `numpad` or `wasd` (default `numpad`) |
| `keyboard_joystick_port` | `0` (disabled), `1`, or `2` (default `0`) |
| `keyboard_joystick_swap_buttons` | `true`/`false`; Space=BUTN0 and fire 0=BUTN1 while the stick is on |

The stick can also be set for one launch with `--kbdjoy <0|1|2>`, and the layout with
`--kbdjoy-layout <numpad|wasd>`.

### [browse]

Default folders the file browser remembers per browse type (see the Configure
dialog's Paths tab). Any missing key defaults to the current working directory.

| Key | Used by |
|-----|---------|
| `assembler` | Select Assembler Source |
| `floppy` | Insert Disk II images |
| `smartport` | Insert SmartPort volumes |
| `binary` | Load/Save Binary |
| `basic` | Load/Save Applesoft text |
| `snapshot` | Save/Load State and the quicksave folder |
| `printer` | ImageWriter host page output folder (default `prints`) |

### [printer]

Used when an SSC is installed. Presence is `[Slots] slotN = ssc` (not an
`enabled=` key). CLI: `--ssc N`, `--printer-dir`, `--printer-format`.

| Key | Value |
|-----|-------|
| `output_dir` | Host page output directory (default `prints`) |
| `format` | `bmp` only in v1 |

### [Window]

| Key | Value |
|-----|-------|
| `width` | Window width in pixels |
| `height` | Window height in pixels |

### [Layout]

| Key | Value |
|-----|-------|
| `split_display_right` | Float 0-1; vertical split between Apple 2 and debugger |
| `split_top_bottom` | Float 0-1; horizontal split between top and bottom |
| `split_memory_misc` | Float 0-1; split between memory and misc panel |

### [DiskII]

Each key is `sNdX` where `N` is the slot (`1..7`) and `X` is the drive (`0` or `1`).
The value is a path, or a comma-separated list of paths for a multi-image queue.

```
[DiskII]
s6d0 = ./disks/sideA.nib,./disks/sideB.nib
s6d1 = ./disks/util.dsk
```

The first image in the list is mounted at startup. The current position within the
queue is not saved; launching the emulator always starts from the first image.

Legacy `[disk] path=` is still accepted as Slot 6 Drive 0.

### [SmartPort]

Each key is `sNdX` where `N` is the slot and `X` is the unit (`0` or `1`).

| Key | Value |
|-----|-------|
| `s7d0`, `s5d0`, ... | Path to a block-device image **or** a HostFS directory |
| `boot_slot` | Force startup through SmartPort unit 0 in this slot |

A directory path mounts HostFS (NAPS folder volume with write-through). A file path
mounts the usual image backend. See **HostFS (folder as a ProDOS volume)**.

Legacy `[disk] hd=` is still accepted as Slot 7 Device 0.

### [assembler]

Persists the Assembler tab state. See **Assembler INI persistence**.

### [debug]

| Key | Value |
|-----|-------|
| `inspector` | Inspector recording master switch; `0` or `1` (default `0`) |
| `inspector_memory_mb` | Checkpoint-ring budget; `0` or `16..4096` (default `128`) |
| `history_memory_mb` | CPU flight-recorder budget; `0` or `16..4096` (default `256`) |
| `frame_ring_memory_mb` | Frame-ring budget; `0` or `8..4096` (default `128`) |
| `history_off_on_max` | `true`/`false`; pause only the CPU flight recorder on `max` (default true). Legacy `[config] history_off_on_max` is still read; saves migrate the key here. |
| `inspector_off_on_max` | `true`/`false`; wipe Inspector Record (+ film) on `max` and restore empty Record on leave if it was on (default false). Does not arm or pause HST1. |

Inspector recording is opt-in. Off is the normal play path. On arms the
checkpoint ring and the frame ring. It does **not** arm or stop the CPU flight
recorder. With the defaults that is about 256 MB for Inspector (`128 + 128`)
plus whatever HST1 is already using. A budget of `0` disables that recorder.
How to use Inspect and Forensics is under **Inspector** and **Forensics**.

### [DEBUG]

Breakpoints are stored as repeated `break.*` keys.

Each entry has the form:

```
break.<addr[-addr]> = <access>[,mapping][,actions][,count=N][,reset=N]
```

**Address and access:**

| Part | Meaning |
|------|---------|
| `address` | Hex address, e.g. `C000` or `$C000` |
| `-address` | Optional range end |
| `execute` | Execute breakpoint |
| `read` | Read-access breakpoint |
| `write` | Write-access breakpoint |
| `access` | Read or write |
| `map` / `main` / `aux` / `c100map` / `c100rom` / `d000map` / `lc1` / `lc2` / `rom` | Mapping filter |

**Actions:**

| Token | Meaning |
|-------|---------|
| `break` | Pause execution |
| `fast` | Switch turbo to `max` |
| `slow` | Switch turbo to 1 MHz |
| `swap=+N` | Advance the Disk II queue forward N steps (wraps) |
| `swap=-N` | Advance the Disk II queue backward N steps (wraps) |
| `swap=N` | Mount the Nth disk in the queue, 1-based |
| `type=text` | Inject text as Apple keystrokes (see **Type text format**) |
| `count=N` | Fire on the Nth hit |
| `reset=N` | Repeat interval after firing. With no `count` and no `reset`, every hit fires. If `count` is set and `reset` is omitted, the repeat reloads to that same count. `0` auto-disables after firing |
| `swap-slot=N` | Disk II slot for `swap` (drive 0). Saved with a Swap breakpoint. `swap_slot=N` is accepted when reading |
| `when=<expr>` | Extra test that must also be true. See below |
| `enabled` | Leave the breakpoint active. `disabled` is the off form |
| `disabled` | Leave the breakpoint in the list but ignore it |

Examples:

```
break.C000 = execute,map,break
break.D000-D3FF = write,map,fast
break.C100 = execute,map,break,count=10,reset=2
break.55B5 = execute,map,swap=+1
break.55B8 = execute,map,type=\r
break.C000 = read,map,break,when=a==$41
```

`when=` is optional and is not in the Breakpoint Editor. Terms are separated by
commas, with no spaces. Each term is a name, a comparison, and a number
(`$` hex, `0x` hex, or decimal). Names are `a`, `x`, `y`, `sp`, `p`, the flags
`n` `v` `b` `d` `i` `z` `c`, `value` (the byte of a read or write, not an
execute breakpoint), `mem($addr)`, `raster`, and `cycle_in_line`. Comparisons
are `==`, `!=`, `<`, `>`, `<=`, `>=`, `&` (mask set), and `!&` (mask clear).
Every term has to be true. `i==1,a==$41` is one condition.

## Keyboard

Keys listed here are intercepted by the emulator before reaching the Apple 2.
**Alt** is Option on Mac.

### Emulator Keys

| Key | Action |
|-----|--------|
| **F9** | Toggle Debug Mode on/off |
| **Alt+H** | Toggle in-emulator help on/off (**ESC** also closes it) |
| **Alt+R** | Toggle Forensics (CPU flight recorder FIND UI) |
| **Shift+Alt+A** | Assemble the configured source file using the Assembler settings |
| **Shift+Alt+M** | Toggle keyboard joystick mapping between Numpad and WASD |
| **F10** | Live: step instruction (paused) or Pause (running). Time travel: sealed step (no-op at live) |
| **Shift+F10** | Live: step out. Time travel: sealed step-out (no-op at live) |
| **F11** | Live: step over JSR. Time travel: sealed step-over (no-op at live) |
| **F12** | Live: run. Time travel: re-execute to a breakpoint or live; stay in Inspect |
| **Shift+F12** | Live: run to cursor. Time travel: run-to-cursor; stop at a breakpoint or live |
| **Alt+B** | Toggle execute breakpoint at disassembly cursor (same list in live and time travel) |
| **Alt+O** | Toggle Assembly mode in the Disassembly slot (paused only) |
| **F8** | Warm reset (CTRL+RESET) |
| **Alt+F8** | Cold reset (CTRL+Open-Apple+RESET) |
| **Right Command/Windows + F8** | Enhanced //e self-test (Closed-Apple + CTRL+RESET) |
| **Alt+T** | Cycle turbo mode |
| **Shift+Alt+C** | Toggle Colour and the configured Mono CRT (White / Green / Amber) |
| **Alt+Tab** | Cycle active view: Apple 2 -> Disassembly -> Misc -> Memory |
| **Shift+Alt+Tab** | Cycle active view in reverse |
| **Alt+1** | Map gamepad to stick 1 |
| **Alt+2** | Map gamepad to stick 2 (or swap two pads) |
| **Shift+Alt+1** | Assign the keyboard joystick to stick 1 (press again to disable) |
| **Shift+Alt+2** | Assign the keyboard joystick to stick 2 (press again to disable) |
| **Shift+Alt+0** | Disable the keyboard joystick |
| **Shift+Alt+>** | Quicksave state to the snapshot folder (Configure -> Paths) |
| **Shift+Alt+<** | Quickload the newest state from the snapshot folder |
| **Cmd+Q** | Quit (macOS) |
| **Alt+Q** | Quit (Windows / Linux) |

### Paste and Clipboard

| Key | Action |
|-----|--------|
| **Alt+Ins** | Paste OS clipboard into the Apple keyboard (`$C000` / `$C010`). //e keeps case; ][+ uppercases. Does not change turbo. |

### Apple Key Mapping

The host keyboard maps to the Apple 2 keyboard. Common mappings:

| Host Key | Apple 2 |
|----------|---------|
| Letters A-Z | Uppercase A-Z. Shift does not change a letter. Lower case arrives only through paste |
| Digits 0-9 | 0-9 |
| Shift + digit / symbol | The shifted Apple character (`!`, `@`, and so on) |
| Left Command / Windows | Open-Apple (`$C061` / BUTN0) |
| Right Command / Windows | Closed-Apple (`$C062` / BUTN1) |
| Left/Right Alt / Option | Host shortcuts only; not forwarded to the Apple 2 |
| Ctrl | CONTROL |
| Escape | ESC |
| Tab | TAB |
| Backspace | Cursor-left (`$08`), or DEL (`$7F`) if Original DEL is on |
| Delete | Apple DEL (`$7F`) |
| Return | Return |
| Arrow keys | Arrow keys |
| Space | Space |

Host function keys are product-shell shortcuts and are not forwarded to the Apple 2.

### Keyboard Joystick

The host keyboard can also act as an Apple gameport stick. It is disabled by
default; assign it with **Shift+Alt+1** / **Shift+Alt+2**, the
Keyboard Joystick control in the Configure dialog, or `--kbdjoy`.

| Layout | Directions | Diagonals | Fire 0 | Fire 1 |
|--------|------------|-----------|--------|--------|
| `numpad` | Keypad 8 / 2 / 4 / 6 | Keypad 7 / 9 / 1 / 3 | Keypad 0 | Space |
| `wasd` | W / S / A / D | (hold two keys) | Left Command / Left Windows | Space |

**Swap fire keys** (Configure, or INI `keyboard_joystick_swap_buttons`) makes Space
primary and fire 0 secondary while the stick is on. Alt/Option is never a fire
key; it stays a host modifier (turbo, Help, and the other Alt chords).

The `numpad` keys are not Apple keys, so that layout never interferes with typing.
The `wasd` keys are Apple keys, so while the stick is assigned they drive the
gameport instead of reaching the keyboard. They type normally when the stick is
disabled or when a debugger view has keyboard focus. The `numpad` layout uses
keypad key codes, so Num Lock must be on.

SDL gamepads use the left stick, and the D-pad snaps that stick to an extreme.
A is button 0, B is button 1, and X is button 2 (`$C063`). One pad starts on
stick 1. **Alt+1** / **Alt+2** move that pad, or swap two pads between stick 1
and stick 2.

## Remote

a2m has an opt-in localhost TCP control port for remote debugging and automation. It
is disabled by default. Start it with:

```sh
./a2m --control-port 6510
```

For automation without a visible window or host audio device, use headless mode.
Headless mode starts paused, so send `run` when you want the machine to go:

```sh
./a2m --headless --control-port 6510
```

To restore a machine snapshot as soon as the process starts (before remote commands),
combine headless mode with `--sna`:

```sh
./a2m --headless --control-port 6510 --sna demos/midload.a2state
```

The server always binds to `127.0.0.1` and accepts one client at a time. Network I/O
runs on a socket thread; commands are handled by the main loop, the same path the GUI
debugger uses. The protocol name is `A2M/16`.

Python helpers:

```sh
./a2m --control-port 6510
python3 tools/a2m_control_client.py --port 6510 hello get-softswitches
```

### Quick Start

A remote session is line-oriented. Each request starts with a decimal request id, then a
command, then command arguments:

```text
1 ping
2 pause
3 get-cpu
4 get-memory $0400 64 map
5 set-memory $0400 4 main
<4 raw bytes>
6 quit-client
```

Responses begin with the same id:

```text
1 ok
2 ok accepted=1
3 ok pc=FF69 a=00 x=00 y=00 sp=F8 p=34 cycles=1712136
4 data memory 64 addr=0400 length=64 mode=0
<64 raw bytes>
5 ok addr=0400 length=4 mode=1
6 ok bye
```

Unsolicited events use request id `0` and the `event` verb (not a reply to a
command). Clients must not treat them as the next response for id N:

```text
0 event state-changed reason=step session=2 cycles=12345 frame=1 epoch=1
```

`quit-client` closes the TCP client connection. It does not quit the emulator process.
Headless automation should terminate the process externally after the final client
command.

### Request Format

Requests are ASCII lines terminated by `\n`:

```text
<id> <command> [arguments...]\n
```

`<id>` is a decimal unsigned integer chosen by the client. a2m does not require ids to
be sequential, but sequential ids make logs easier to read. Commands are lower-case
words with hyphens. Hex addresses may be written as `0xC000` or `$C000`; decimal counts
and timeouts are written without a prefix.

Most commands are single-line. `set-memory` carries a length-prefixed raw payload after
the request line:

```text
<id> set-memory <addr> <length> <map|main|aux|lc1|lc2|rom>\n
<length raw bytes>\n
```

The payload may contain arbitrary bytes except that the framing still requires exactly
one trailing newline after the payload. `set-memory` payloads are limited to 1..1024
bytes. `get-memory` allows 1..65536 bytes in one call.

### Response Format

Text responses are ASCII lines terminated by `\n`:

```text
<id> ok [metadata...]\n
<id> error <code> <message>\n
0 event <name> [fields...]\n
```

Binary responses use a header line, exactly `<byte_count>` raw payload bytes, and one
trailing newline:

```text
<id> data <type> <byte_count> [metadata...]\n
<byte_count raw bytes>
\n
```

The client should parse the byte count from the `data` header and then read exactly that
many bytes before consuming the trailing newline. Do not treat binary payloads as
newline-delimited text.

The server reads one command, writes its reply, and then reads the next command.
Send the next line after the reply. Unsolicited `0 event` lines can arrive before
that reply; keep reading until the id you sent comes back.

Deferred work uses a single slot. A second deferred command while one is already
active returns:

```text
<id> error busy deferred-response-active
```

`bad-id` means the request line had no id.

Deferred commands time out with:

```text
<id> error timeout deferred response timed out
```

Headless mode wakes the main loop when a control request is queued. Prefer headless
for low-latency automation; a windowed session is still paced by present/vsync.

### Connection and Introspection

| Command | Response |
|---------|----------|
| `hello` | `ok name=a2m protocol=A2M/16` |
| `version` | `ok protocol=A2M/16 app=a2m` |
| `capabilities` | Space-separated capability names |
| `ping` | `ok` |
| `quit-client` | `ok bye`, then the server closes the client connection |

`capabilities` currently includes `connection`, `introspection`, `execution`,
`state`, `softswitches`, `step`, `turbo`, `frame`, `frame-ring`, `memory`,
`breakpoints`, `wait`, `key`, `disk`, `snapshot`, `history`, `assemble`,
`symbols`, `sessions`, `state-changed`, `inspector`, `printer-flush`, and
`mli-launch`.
`printer-flush` force-flushes a dirty ImageWriter page when an SSC is installed
(see **Printer (ImageWriter II)**).

The TCP client is bound to one runtime **session** (history FIND/NEXT cursor
state). Disconnect frees that session. Mutations (step, run, poke, reset, ...)
invalidate all history cursors and may emit `0 event state-changed ...` so other
askers notice (awareness only; no permission lock).

### Execution Control

Execution commands return after the command is accepted by the runtime, not after the
machine reaches a new state. Use `wait-*` commands when a script needs to synchronize.

| Command | Meaning |
|---------|---------|
| `reset` | Reset the emulated machine |
| `run` | Resume execution |
| `pause` | Pause execution |
| `step-cycle` | Execute one machine cycle |
| `step-instruction` | Execute one CPU instruction |
| `step-over` | Step over a JSR |
| `step-out` | Run until the current subroutine returns |
| `set-turbo <MHz\|max\|-1>` | Set turbo to a MHz target or `max` |
| `printer-flush` | Force-flush dirty ImageWriter page (no-op if clean/blank/absent) |

Accepted execution commands respond:

```text
<id> ok accepted=1
```

`set-turbo` changes only the active mode; it does not modify the configured Alt+T
turbo list. Its accepted response includes the requested mode:

```text
<id> ok accepted=1 turbo=max
```

### CPU Flight Recorder

The flight recorder continuously retains recent main-CPU execution and physical
bus accesses in a bounded memory arena. The default budget is 256 MiB. Set it
with `--history-memory=<MiB>` or `[debug] history_memory_mb`; `0` disables the
feature and other valid values are 16 through 4096.

In the debugger UI, **Forensics** (**Alt+R**) is the interactive FIND surface
over this recorder (see **Forensics**). The control-port verbs below are the
same engine for scripts.

| Command | Meaning |
|---------|---------|
| `history-info` | Report availability, recording state, epoch, timelines, retained IDs, records, and bytes |
| `history-record <on\|off>` | Resume or stop recording without discarding retained records |
| `history-clear` | Clear retained records and start a new epoch |
| `history-find [key=value ...]` | Search retained execution and markers |
| `history-next <cursor> [limit=1..256]` | Continue the current search |
| `history-read <id> [epoch=N] [before=0..256] [after=0..256]` | Read one record with surrounding context |
| `history-close <cursor>` | Close a cursor; closing an absent cursor is harmless |

Find, next, and read require the machine to be paused. Searches run newest-first
unless `direction=forward` is specified. Find options are whitespace-separated
`key=value` tokens. Defaults: `direction=backward`, `limit=64`. Unknown keys are
rejected.

```text
pc address access direction limit from epoch timeline cycle value opcodes
```

| Key | Value |
|-----|--------|
| `pc` / `address` | u16 or inclusive `lo-hi` range; `$` hex ok (`-` delimiter, not `..`) |
| `access` | see access names below |
| `direction` | `forward` or `backward` |
| `limit` | decimal `1..256` |
| `from` | `oldest`, `newest`, or a retained record ID (`1..`) |
| `epoch` | u64 (decimal or `0x`) |
| `timeline` | u32 |
| `cycle` | u64 or inclusive `lo-hi` range (`-` delimiter); decimal or `0x` (not `$`) |
| `value` | byte: decimal, `$NN`, or `0xNN`. Hex forms may use `?` nibble masks (`$2?`, `??`) |
| `opcodes` | 1..32 comma-separated bytes (`A9`, `??`, `8?`); no `$` inside the list |

Access names: `execute` (alias `fetch`; instruction stream / PC filters),
`opcode`, `operand`, `data-read` (alias `read`), `data-write` (alias `write`),
`data`, `dummy-read`, `rmw-dummy-write`, `stack-read`, `stack-write`,
`vector-read`.

Find, next, and read return a counted binary `data history` response with
metadata:

```text
epoch=N count=N cursor=N more=0|1 oldest=N newest=N
```

The payload is little-endian HST1: a 24-byte header followed by records with a
48-byte header and 8-byte bus-access entries. Use
`tools/a2m_control_client.py` to validate and decode it. There is one search
cursor; execution, reset, recording control, state load, or direct machine
mutation makes it stale.

By default the recorder pauses while turbo is `max` and resumes when you leave
`max`.

### Frame Ring

The flight recorder retains what the CPU did; the frame ring retains what the
screen showed. It keeps the most recent completed frames in memory so a glitch
that lasted a single frame can still be retrieved after you notice it and pause.

The default budget is 128 MiB. Set it with `[debug] frame_ring_memory_mb`; `0`
disables the ring and other valid values are 8 through 4096. Frames are 560 x 192
ARGB.

| Command | Meaning |
|---------|---------|
| `frame-ring-info` | Report capacity, retained count, dropped frames, recording state, and the retained frame and cycle range |
| `frame-ring-record <on\|off>` | Resume or stop recording without discarding retained frames |
| `frame-ring-clear` | Discard retained frames |
| `get-frame-at <frame=N\|cycle=N>` | Fetch one retained frame |

The target must be named as either a frame number or a machine cycle, because a
bare number could be either and the wrong reading returns a plausible but wrong
frame. The lookup resolves to the nearest frame at or before the target. A target
past the newest returns the newest; a target older than the retained window
returns `not-found` rather than a substituted neighbour. Payloads are identical
to `get-frame`.

These commands answer immediately and work while the machine runs, although the
retained window keeps moving until you pause. Loading a machine state clears the
ring.

Each retained frame carries its machine cycle, which is the key for searching the
flight recorder for the same moment.

### State and Snapshots

| Command | Response |
|---------|----------|
| `get-state` | Text state summary: runtime state, CPU availability, frame, cycle, stop reason, turbo, `mode=live\|inspector`, `focus_cycle`, window `start` / `start_arg1` |
| `enter-inspector` | Enter Inspect at live NOW (requires a Record window). Fire-and-forget; UI also uses `runtime_client`. |
| `leave-inspector` | Leave Inspect and restore live NOW (does not auto-resume). Any session may call this. |
| `land-inspector cycle=<n>` | Land at the nearest Record checkpoint at or before `cycle` (quantized). From live, implies enter. Requires a non-empty Record catalog. |
| `land-inspector-exact cycle=<n>` | Land exactly at `cycle` (checkpoint then sealed re-execute to that cycle). From live, implies enter. |
| `get-cpu` | Text CPU snapshot |
| `get-softswitches` | Latched soft-switch flags plus beam (not `$C0xx` memory) |
| `get-frame` | Binary 560 x 192 ARGB frame |
| `get-memory <addr> <length> <mode>` | Binary memory snapshot |
| `set-memory <addr> <length> <mode>` | Poke bytes (raw payload; auto-pauses) |
| `set-reg <name> <value>` | Set a CPU register (`pc`, `sp`, `a`, `x`, `y`, `p`; `status` is the same byte as `p`) |
| `load-state <path>` | Load a `.a2state` snapshot |
| `save-state <path>` | Write a `.a2state` snapshot |

`get-state` is answered from the main loop's cached frontend debug state.
While `mode=inspector` (time travel), `get-cpu` / `get-memory` / `get-frame` show the landed Apple
(THEN). Pokes and other true mutators (`set-memory`, `set-reg`, mount, reset, ...) fail
with `error read-only-inspector`. Socket `run` / `step-*` while Inspecting are sealed
execute clamped to live (same idea as the UI F10/F12 family). `enter-inspector` /
`leave-inspector` enter at live NOW and restore live NOW. `land-inspector` /
`land-inspector-exact` position the Record tape (and enter from live when needed).
Leave does not resume execution.
`get-frame` uses the latest completed frame cached by the main loop, or requests one
if no cached frame exists yet.

**Gotcha:** `get-memory` of `$C0xx` peeks RAM and never hits the soft-switch
handler. Use `get-softswitches` for video and banking state.

Memory modes:

| Mode | Meaning |
|------|---------|
| `map` | CPU-visible memory after current banking |
| `main` | Main RAM at `$0000-$BFFF`. `$C000` and up follow the CPU map |
| `aux` | Auxiliary RAM at `$0000-$BFFF`. `$C000-$C0FF` stays the main I/O image |
| `lc1` | Language-card bank 1 at `$D000-$FFFF` |
| `lc2` | Language-card bank 2 at `$D000-$FFFF` |
| `rom` | System ROM at `$C100-$FFFF`. `$0000-$BFFF` follows the CPU map |

### Waiting

| Command | Meaning |
|---------|---------|
| `wait-paused [timeout-ms]` | Return when the machine is paused. The timeout defaults to 2000 ms |
| `wait-running [timeout-ms]` | Return when the machine is running. The timeout defaults to 2000 ms |
| `wait-frame <delta> [timeout-ms]` | Return after `delta` frames. `delta` is required and at least 1. The optional timeout defaults to 2000 ms |
| `wait-event <name>` | Return when a named runtime event arrives |

Named wait-event tokens include `paused`, `running`, `step-complete`,
`run-complete`, `reset-complete`, `breakpoints`, `frame`, `assemble-complete`,
and `assemble-error`. Completion events are sticky until consumed.

### Assembler and Symbols

The control port can assemble a source file into the running machine and look up
the labels that result. This drives the same assembler and settings as the Misc
-> Assembler tab, so a script can build code, find where a routine landed, and set
a breakpoint on it.

| Command | Meaning |
|---------|---------|
| `assemble [address=<hex>] [run-address=<hex>] [auto-run=0\|1] [mli-launch=0\|1] [reset=0\|1] [auto-adjust-segments=0\|1] <source-path>` | Assemble a source file into the machine |
| `find-symbol <name>` | Resolve a label from the published enabled symbol set |

Optional `key=value` settings precede the source path and may appear in any
order. Any token that is not a recognized option begins the source path, which
runs to the end of the line and may contain spaces. Defaults match the Assembler
tab:

| Setting | Default | Meaning |
|---------|---------|---------|
| `address` | `$8000` | Host default origin; source may re-anchor with `* =` / `.org` |
| `run-address` | same as `address` | PC used when `auto-run` is on |
| `auto-run` | `0` | Set PC to `run-address` and resume after a successful build |
| `mli-launch` | `0` | Gate auto-run on CPU-visible `$BF00 == $4C`; implies `auto-run=1` and forbids `reset=1` |
| `reset` | `1` | Warm-reset the machine before assembling |
| `auto-adjust-segments` | `0` | Allow the assembler to retry segment placement |

Before assembling, the control port pauses the machine so the result lands in a
defined state. The assembler's own reset, auto-run, and MLI-launch handling then
applies.

`assemble` is deferred. On success the reply carries the assembly address:

```text
1 assemble reset=0 address=$6000 samples/test1.asm
1 ok address=$6000
```

On failure the reply is an error whose message is the assembler diagnostic:

```text
2 assemble reset=0 badsource.asm
2 error assemble-error File: badsource.asm L:00001 C:012: Unexpected token after expression
```

A successful assembly publishes the resolved symbol table. Symbol files from
`symbol_files` / Configure **Symbol Files** (and `--symbols`) also publish into
the same table. `find-symbol` resolves a label from the **enabled** published set
by the full published name (Symbol Filter soft-disables omit that source).
A label inside a scope is requested as `scope::name`.

```text
3 find-symbol loop
3 ok address=$6004 name=loop
```

If the name is not present the reply is `error not-found`. If no assembly or
symbol file has published symbols yet, the reply is `error not-ready`. In the GUI
a successful remote assembly or file load refreshes Disassembly and Symbol Lookup
just as the Assembler tab and Configure symbol reload do.

### Input, Disks, and Breakpoints

| Command | Meaning |
|---------|---------|
| `key <byte>` | Inject one Apple keystroke (`$C000` path). `$8D` / CR becomes Return |
| `mount [kind=diskii\|smartport] [numbers] <path>` | Mount media. `disk` means Disk II; `hd` and `sp` mean SmartPort. Omit `kind=` to infer from path (floppy extensions to Disk II; a directory, `.hdv`, or `.2mg` to SmartPort; `.po` needs `kind=`). One number is the drive (`0` or `1`). Two numbers are the slot (`1`..`7`) and then the drive. No numbers pick the installed card and drive 0 |
| `mount-disk ...` | Alias for `mount kind=diskii ...` |
| `unmount [kind=diskii\|smartport] [numbers]` | Eject media. The numbers follow the same drive / slot-then-drive rule. Omit `kind=` only when exactly one Disk II or SmartPort card is installed |
| `select-disk <index>` | Make that 1-based image current on drive 0 of the installed Disk II. `select-disk <drive> <index>` chooses the drive. `select-disk <slot> <drive> <index>` chooses both |
| `set-disk-writable <0\|1>` | Set drive 0's write-protect notch (`0` read-only, `1` writable). `set-disk-writable <drive> <0\|1>` chooses the drive. `set-disk-writable <slot> <drive> <0\|1>` chooses both |
| `break-exec <addr>` | Set an execute breakpoint |
| `break-create <definition>` | Create a full breakpoint (same tokens as `[DEBUG]`) |
| `break-update <id> <definition>` | Replace an existing breakpoint |
| `break-list` | List breakpoints. `get-breakpoints` is the same command |
| `break-enable <id> <0\|1>` | Enable or disable a breakpoint |
| `break-clear <id>` | Clear one breakpoint (`0` = all) |
| `break-clear-all` | Clear every breakpoint |
| `rearm-oneshots` | Re-enable auto-disabled one-shot breakpoints |

## Details

This section covers how the emulator works internally. Skip it for day-to-day use.

### Architecture

a2m is layered C: Machine -> Runtime -> Frontend, with a shared Tools layer. The
machine (CPU, banking, video, Disk II, SmartPort, Mockingboard) runs on a dedicated
runtime thread. The UI and renderer run on the main thread. No live machine pointers
cross threads - inter-thread data travels as copied snapshots through a command/event
queue. The frontend reads only runtime-provided copies, never live machine state.

### CPU

Apple ][+ uses an NMOS 6502. Apple //e Enhanced uses a 65C02. The core is
cycle-stepped with the video beam: each CPU Phi0 advances one video cell, then
horizontal position, then vertical position. IRQ is level-sensitive. The //e
Enhanced instruction set is the documented 65C02 additions; Rockwell bit ops and
WDC WAI/STP are assembler profiles, not the emulated CPU.

### Memory and Banking

The machine has 64K of main RAM and, on the //e Enhanced, 64K of auxiliary RAM
plus Language Card banks at `$D000-$FFFF`. Soft switches in `$C000-$C0FF` select
the CPU-visible map (RAMRD, RAMWRT, ALTZP, 80STORE, CXROM, C3ROM, Language Card
read/write/bank). Slot ROM at `$Cn00` and the `$C800` shared space follow those
switches. SmartPort uses a `$C800` host trap for block commands.

### Video

Timing is NTSC Phi0: 65 cycles per line, 262 lines per frame, 17030 cycles per
frame. Visible lines are 0..191; VBL (`$C019`) is line 192 and above. Horizontal
active is scanner columns 0..39 (14 host pixels each, 560 wide). The floating bus
returns the scanner byte during active video and the last latch during blanking.
Mid-frame PAGE2 and mode switches are sampled at paint time.

Double low-resolution graphics use aux/main 7-pixel half-columns and the same
16-colour LORES palette. Composite NTSC artifact colour is not simulated; HGR
and DHGR use a digital neighbour-bit lookup.

### Disk II

A Disk II card can occupy any slot. Images are nibble streams (`.nib`), 140K DOS
order / ProDOS order (`.dsk` / `.do` / `.po`), or WOZ. Writes flush dirty
tracks back to `.nib`, `.dsk`, `.do`, and `.po`. WOZ images are read-only.
Each drive keeps an ordered multi-image queue; only one image is mounted at a time.

### SmartPort

A SmartPort card exposes two block units. ProDOS `$C0s4` / `$C0s5` and the `$C800`
trap handle the common read/write/status commands. `boot_slot` starts execution at
`$CN00` after unit 0 of that slot has mounted. Each unit is either an image file or
a HostFS directory (ProDOS map over NAPS-tagged host files, with access-triggered
refresh and write-through).

### Mockingboard

A Mockingboard is two AY-3-8910 chips behind a pair of 6522 VIAs. Only one card is
installed at a time. Enabling it costs host time even when silent. Host output is
stereo; at turbo `max` chip time advances without host PCM.

### Gameport

Paddles, buttons, a keyboard stick, and SDL pads feed `$C061`/`$C062`/`$C064`/`$C065`.
Open-Apple is button 0; Closed-Apple is button 1. Disk II motor-on lights the green
LED; write activity lights the red LED.

### Joystick

See **Keyboard Joystick**. One gamepad starts on stick 1. **Alt+1** / **Alt+2**
reassign it, or swap two pads. A gamepad and the keyboard stick may share the
same stick, in which case their directions and fire are combined.

### Display and Scaling

The Apple 2 display is scaled to fit its panel. The display settings are under
**Misc -> Machine -> Configure -> Emulator**, and all of them preview live, with
Cancel restoring their previous values.

The `CRT` prefix marks the difference between them. **CRT Smoothing**, **CRT
Scanlines** and **CRT Curvature** are deliberate imitations of a CRT: they add
artifacts that were never in the Apple 2's digital signal, for looks. **True Aspect
Ratio** carries no prefix because it is not an imitation of anything - it is the
classic square-pixel geometry, 280 wide by 192 tall.

**CRT Smoothing** filters the picture instead of drawing hard-edged pixels. CRT
Scanlines and CRT Curvature both force CRT Smoothing on, and show it ticked and
greyed out while they are enabled.

**True Aspect Ratio** decides the shape of the picture:

- **On** - the picture keeps a 280 by 192 shape, which is the framebuffer with
  square pixels. Letterbox or pillarbox fills the unused space (black).
- **Off** - no correction at all: the picture stretches to fill the view, whatever
  shape you have made it, and there are no bars.

In Debug Mode, clicking the corner handle at the bottom-right of the display region
without dragging snaps the region to the true aspect (see **Layout**), so the
correct geometry is one click away in either mode.

### Vendored third-party code

- `stb/stb_ds.h`, `stb/stb_image.h` - https://github.com/nothings/stb (public domain or MIT)
- `inih/ini.c`, `inih/ini.h` - https://github.com/benhoyt/inih (BSD-3-Clause)
- `logc/log.c`, `logc/log.h` - https://github.com/rxi/log.c (MIT)
- `argparse/argparse.c`, `argparse/argparse.h` - https://github.com/cofyc/argparse (MIT)
- `whereami/whereami.c`, `whereami/whereami.h` - https://github.com/gpakosz/whereami (MIT or WTFPL v2)
- `tiny-regex-c/re.c`, `tiny-regex-c/re.h` - https://github.com/kokke/tiny-regex-c (The Unlicense)
- Nuklear (`src/shell/frontend/nuklear.h`) - immediate-mode debugger UI (public domain / MIT; see the header)
