# machines agent handoff

Implementation brief for the **monorepo**. Source is authoritative. If a
note and the code disagree, fix the note (or the code) in the same change.

An agent given **only this file** can find the shared shell versus Apple
versus C64. Do not open `src/c64` to decide Apple silicon. Do not open
`src/apple2` to decide C64 silicon.

## Read order

1. This file (layout, freeze, what is shared).
2. The product handoff for the tree you are changing:
   - a2m: [`apple2/README.md`](apple2/README.md)
   - c64m: [`c64/README.md`](c64/README.md)
3. Shared shell shape, when the work is chrome / control framing / HST1 /
   Inspector *tab*: [`shell/frontend.md`](shell/frontend.md) ·
   [`shell/control.md`](shell/control.md) · [`shell/history.md`](shell/history.md) ·
   [`shell/inspector-shape.md`](shell/inspector-shape.md)

## Where things live

Unbounded host directory iteration is `src/shell/util/host_dir.*`: Windows
uses the CRT find APIs; macOS/Linux use dirent. C64 HostFS and directory-scanning
tests use it without introducing a machine-to-platform dependency. Shared
shell math functions link `m` on non-Windows hosts.

**`src/` is emulator / linked C only.** Link-into-both and no machine ifdef →
`src/shell/`. Link-into-one → `src/apple2/` or `src/c64/`. Repo-root
`external/` is the one vendor copy (including C64 TrueType fonts).

Root `CMakeLists.txt` is `project(machines)` (CMake **3.24**). It
`add_executable(a2m)` and `add_executable(c64m)`. Nested leftover
`project(a2m)` / `project(c64m)` is **not** the CI entry — product CMake is
library + tests included from the root (prefixed `apple2_*` / `c64_*`
targets so names do not collide).

| Path | What it is |
|------|------------|
| `src/shell/` | Shared util / platform / nuklear vendor / `control/` framing + verb runner + memory-source type / `runtime/` history+BP conditions + `runtime_client_subset.h` / `frontend/` forensics+disk LEDs+help source + debugger chrome (layout, 6502 CPU pane, disasm pane, memview pane, BP list, window title, Inspector tab) / `tools/{am65,disasm_6502,symbols,gen_help.py}` (linked C + help generator). Static `shell` plus named tool targets. `help_view.c` is compiled by product frontend (per-binary `help_content.inc`). Product picture/key/media/Inspector-film client APIs stay in the product tree. Exclusive Misc tabs (Machine/Debugger/Hardware/Assembler/Config) stay product-local. Inspector clocks stay product-local. |
| `src/apple2/` | a2m silicon, `runtime_thread`, HostFS util, `platform_audio`, product frontend chrome. Flattened (no nested `src/`). Domain package `machine/` holds CPU/video/disk. |
| `src/c64/` | c64m silicon, `runtime_thread`, BASIC/paste util, `platform_audio`, product frontend chrome, format parsers under `tools/{d64,g64,t64,crt}/`. Flattened (no nested `src/`). |
| `external/` | argparse, inih, logc, stb, tiny-regex-c, whereami, C64 TrueType font pack. |
| `roms/` | Flat C64 ROM set (`system.rom`, `character.rom`, `1541.rom`). |
| `samples/apple2/` | Clone-shipped Apple demos (core tracked; local HostFS scratch ignored). |
| `samples/c64/` | Placeholder for curated C64 demos. |
| `symbols/{apple2,c64}/` | Debugger symbol files. |
| `tools/{apple2,c64}/` | Scripts, corpora, profile/helper side binaries (not linked into the emulators as libraries). |
| `assets/` | Personal playground; **not** git-tracked. |
| `manual/a2m/` | Apple user book (`manual.md` + `HELP_MARKDOWN.md`). |
| `manual/c64m/` | C64 user book (`manual.md` + `HELP_MARKDOWN.md`). |
| `a2m.ini.example` / `c64m.ini.example` | Commented INI templates at the **repo root** (not generated). Copy to `a2m.ini` / `c64m.ini` or pass `--inifile`. |
| `tests/shell/` | Tests for shared shell TUs. Registered under both `a2m.*` and `c64m.*` ctest names where they already were. |
| `tests/apple2/` | a2m tests + fixtures. |
| `tests/c64/` | c64m tests + fixtures. Asset SKIP 77 still uses gitignored `assets/`. |
| `mcp/` | Separately installed Python stdio MCP adapter for A2M/16 and C64M/10; typed agent tools, local attach/launch, PNG/HST1 presentation, and protocol drift tests. Setup and contract guidance: `mcp/README.md`. Optional to emulator builds. |
| `agents/apple2/` | a2m product-as-is notes. Paths are repo-root literal (`src/apple2/...`, `src/shell/...`). |
| `agents/c64/` | c64m product-as-is notes. Same literal path convention. |
| `agents/shell/` | Shared debugger *shape* only. Not a silicon story. |

`runtime_thread.c` lives at:

- `src/apple2/runtime/runtime_thread.c`
- `src/c64/runtime/runtime_thread.c`

## Do not mix product trees

- Do not open `src/c64` to decide Apple silicon. Do not open `src/apple2`
  to decide C64 silicon. Shared *shape* is `src/shell/` plus `agents/shell/`.
- Do not "fix" a remaining twin in only one product tree. Remaining twins
  (product `runtime_client` extras, CRT, exclusive tabs) still exist in
  **both** until a later EXTRACT deletes a copy. The shared client
  *subset* is `src/shell/runtime/runtime_client_subset.h`; do not re-fork it.
  Debugger chrome lives in `src/shell/frontend/`; do not re-copy layout/disasm/memview.
- Leftover C64 memory-mode aliases in a2m are gone (`DRIVE8_MAP` et al.).
  The `vic_cycle` BP alias is already gone.
- Do not smash Inspector clocks (Apple F/S vs C64 `film_cycle`) or product
  `runtime_thread` command handling. Shape: [`shell/inspector-shape.md`](shell/inspector-shape.md).
  Clocks: [`apple2/timemachine.md`](apple2/timemachine.md) and
  [`c64/runtime-control.md`](c64/runtime-control.md).
- Do not unify `cpu65` with `c6510` or turn on `CPU_65c02` in C64 execution.
- Do not `add_subdirectory` two leftover `project()` files into one CMake
  invocation (those `project()` calls are gone; product CMake is included
  from the root).
- Do not configure `-S src/apple2` or `-S src/c64` as CI. Nested trees at
  `build/a2m/` / `build/c64m/` collide with the product binaries
  (`./build/a2m`, `./build/c64m`).
- Do not leave a second `thread.c`, `nuklear.h`, or `am65/` in a product tree.
- Do not merge the two user manuals. Do not put `agents/` links in manuals.

## Git

Prefer working on `master`. Do not create branches, PR stacks, or isolated
worktree branches unless the user specifically asks to work on branches.

## am65 is one copy

`src/shell/tools/am65/` is the only assembler source tree.
`src/c64/tools/` keeps d64/g64/t64/crt parsers only.

`.assert` checks a final-layout expression after segment placement converges
and before pass 2, so a failure emits nothing. `startof`, `endof`, and
`sizeof` are valid only in that expression. `.error "message"` fails at that
line during pass 1 and also emits nothing. `.warning "message"` is recorded
and does not fail the build.

Symbol listings the debugger loads are address then name (`%04X  %s`). The
walk emits `SYMBOL_ADDRESS` and `SYMBOL_VARIABLE` and skips macro locals and
anonymous labels. `-s` with one file target or fewer (`N <= 1`) is one
combined dump, including after a failed assemble. With two or more file
targets, `<file>.sym` sidecars are written beside each output whose binary
was written, and a non-`-` `-s` path is not created (one stderr line, even
when the assemble failed and no sidecar was written). In-emulator host-file
output writes the same `<file_path>.sym` after a successful binary flush.
The memory-only default target does not. Do not add a c64 `--symbols` flag.
One primary label per address; the loader drops the second name.

Pass 2 records a source span for each emitted byte and coalesces a contiguous
run of one user-visible line. An allocation failure calls `asm_warn` with
`source map recording failed; emitted bytes kept, session map unchanged` and
sets `source_map_record_failed`. That does not fail the assemble. The session
image keeps `write_memory` spans only. Hosts install a non-NULL image beside
symbol publish and leave the previous image when the pointer is NULL. Symbol
poll does not clear it. Alt+O is a mode of the Disassembly slot; the window
stays Disassembly. Entering Assembly mode follows the PC's file and line, and
a step follows again after a scroll, including into an included file. There
is no sixth pane. A `.srcmap` sibling is written beside a symbol file the
matrix created, and loading that symbol file opens the sibling. A missing
or malformed map is ignored and is not a symbol import. The next assemble
does not drop a loaded file map.

Nuklear is **one** copy under `src/shell/frontend/`. Disasm CPU class is
NMOS vs 65C02 on `disasm_6502_decode_line`; C64 call sites always pass NMOS.

Help overlay: one `src/shell/tools/gen_help.py`, two books
(`manual/a2m/manual.md`, `manual/c64m/manual.md`). ASCII-only
(`HELP_MARKDOWN.md` beside each book).

## INI example templates

`a2m.ini.example` and `c64m.ini.example` at the repo root are **hand-maintained**
commented templates for users. They are not emitted by save-ini / `--saveini`.

When INI keys or value vocabularies are added, removed, or renamed in
`src/apple2/app_options.c` or `src/c64/app_options.c`, update the matching
`*.ini.example` in the **same change** so the templates stay accurate.

## Freeze

Feature work on `a2m.git`, `c64m.git`, and `am65.git` has stopped. Those
GitHub repos are archived. Hotfixes land in `machines` first.

Control **framing + verb runner + memory-source type** is `src/shell/control/`.
Product binaries supply verb tables and memory-source tables. `capabilities`
is generated from the product table (static advertisement). Deferred
capacity (a2m 1, c64m 16) and product `control_server.c` loops stay product-local.
`hello` is `A2M/16` / `C64M/10`.

HST1 store / find grammar / wire, breakpoint-condition parse (published
LHS table: Apple `cycle_in_line`, C64 `vic_cycle` / `raster`), Forensics,
and disk LED bitmaps are `src/shell`. `runtime_breakpoint_ini.c` stays
product-local (mapping / swap / save-ini policy). FIND is not Inspector.

Shared `runtime_client` subset (run/pause/step, get-cpu, get-memory
`source_id`, breakpoint id-ops, history FIND, inspector enter/leave/land/step
*names*) is `src/shell/runtime/runtime_client_subset.h`. Implementations
stay product-local. Do not include `apple2.h` / `c64.h` from that header.
Both products wire `enter-inspector` / `leave-inspector` /
`land-inspector` / `land-inspector-exact`. Record does not arm HST1.
Both products share `[debug] history_off_on_max` / `inspector_off_on_max`
(see [`shell/inspector-shape.md`](shell/inspector-shape.md)).

## Verification

Portability verification (2026-09-07): complete Debug builds pass with Windows
MSVC 14.51 and Ubuntu GCC 13.3 (WSL). Full-suite runs plus affected-test reruns
leave 179 passing tests, 10 missing-asset skips, and two C64 failures:
`history_control_integration` (documented below) and
`frame_ring_control_integration` (still requests retired turbo mode 3).
All 89 Apple tests pass. macOS was not available for revalidation.
The older suite counts below predate the added tests.

From the **machines repo root**:

```bash
cmake -B build -S . -DCMAKE_BUILD_TYPE=Debug
cmake --build build -j
ctest --test-dir build --output-on-failure
./build/a2m --help
./build/c64m --help
```

Or `make test`. Product groups: `ctest --test-dir build -L a2m` and
`ctest --test-dir build -L c64m`.

ctest: a2m **82/82**. c64m **78 pass + 10 SKIP** (CTest 77 without
gitignored `assets/`) **+ `c64m.history_control_integration` fails**.
Do not "fix" that fail. Hello shows A2M/16. Help overlay still builds from
each manual.

ctest does not check the MCP adapter. Run the protocol manifest check in
the same change, before you finish, if you edit any of these:

- `src/shell/runtime/runtime_history_query_parse.c`
- `src/shell/runtime/runtime_breakpoint_condition.c`
- `src/apple2/control/` or `src/c64/control/`
- history-find or control dispatch in `src/apple2/runtime/runtime_thread.c`,
  `src/c64/runtime/runtime_thread.c`, or `src/c64/main.c`
- `mcp/src/machines_mcp/schemas/protocol_manifest.py`

```bash
mcp/.venv/bin/python mcp/tools/check_protocol_manifest.py
```

Create that venv with the install steps in `mcp/README.md` when the
interpreter is missing. If the command reports a changed source hash, read
that diff and update the adapter tests and descriptions in this change.
Update the stored hash only after that. Do not finish while the command
fails. Do not add a GitHub Actions workflow to run it.

## Design docs

Merge Stages 0–11 are done. Speculative and program-of-work writeups live under
[`design/`](../design/); see [`design/README.md`](../design/README.md) for the
index and status legend. Do not put speculative writeups in `agents/`; lasting
invariants belong here and in `manual/`.
