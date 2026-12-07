# Testing and verification

## Baseline

From the machines repo root:

```sh
cmake -B build -S . -DCMAKE_BUILD_TYPE=Debug
cmake --build build -j
ctest --test-dir build -L c64m --output-on-failure
```

Root `project(machines)` registers 89 c64m tests (`c64m.<name>`): **78 pass +
10 SKIP** (CTest 77 without leftover gitignored `assets/`) **+
`c64m.history_control_integration` fails**. Do not "fix" that fail. Count drifts
as targets land. Do not configure `-S src/c64`. ctest does not check the MCP
adapter. If the change touches control, history FIND parsing, or breakpoint
conditions, the protocol manifest check in [`../README.md`](../README.md)
has to pass before you finish.

### Asset SKIP, not fail

Copyrighted media under `assets/` is gitignored. Tests that need a fixture
return `C64M_TEST_SKIP` (77) when it is missing; CMake marks those tests
`SKIP_RETURN_CODE 77`. Helper: `tests/c64/test_asset.h`. Leftover gitignored `assets/` still lives
under `src/c64/assets/`.

The ten asset-gated tests:

```text
c64_snapshot_1541_midload  c64_disk_load  c64_real_1541_load
c64_robocop_g64  c64_arkanoid_g64  c64_arkanoid_alt_g64
d64  t64  runtime_disk  runtime_real_1541_autorun
```

`d64` and `t64` still run in-memory parser cases and skip only fixture-backed
parts. A run that reports those ten as Skipped is a missing-asset environment,
not a regression.

## High-value groups

- Machine/CPU/bus: `c64_bus`, `c64_cpu_validation`, `c64_cpu_observer`,
  `c64_boot_progression`, `c64_vicii`, `c64_cia`, `c64_keyboard`, `c64_snapshot`
- SID/audio: `sid`, `audio_buffer`, `runtime_scheduler`
- Disk/IEC: `d64`, `g64`, `c1541`, `c1541_gcr`, `c1541_media`, `c64_hostfs_mount`,
  `c64_disk_load`, `c64_real_1541_load`, `c64_robocop_g64`, `c64_arkanoid_g64`,
  `c64_arkanoid_alt_g64`, `runtime_disk`, `runtime_real_1541_autorun`
- Runtime/control: `runtime_*`, `control_protocol`,
  `history_control_integration`, `run_to_raster_control_integration`,
  `guarded_breakpoint_control_integration`, `frame_ring_control_integration`,
  `vic_ring_control_integration`, `inspector_control_integration`
- Frontend: `frontend_input`, `frontend_joystick`, `help_view`, `forensics_view`,
  `window_title`, `crt_renderer`, `disasm_pc_lock`
- Tools/util: assembler tests, `disasm_6502`, `symbol_table`, `t64`, `crt`,
  `basic_v2`, `paste_parser`

Localhost control integration tests need loopback. Sandboxes that block
127.0.0.1 will fail them.

`test_assembler_opcode_matrix` is built but is **not** an `add_test` gate. After
opcode-table edits:

```text
cmake --build build --target test_assembler_opcode_matrix
./build/test_assembler_opcode_matrix
```

## PAL geometry pins (`c64_vicii`)

These are in-process and deterministic. Each was confirmed to fail with its fix
reverted:

- `test_live_d011_mode_write_resolves_at_vice_edge` — same-cycle `$D011`
  ECM/BMM: dots 0..3 keep the old mode, 4..7 take the new one.
- `test_live_full_line_paints_pre_wrap_band` — VIC X 496..503 is composed
  content, not begin-frame fill.
- `test_live_viewport_left_border_is_32_dots` — X 496..503 plus X 0..23 are
  border and X 24 is display (32/320/32).

Edge of Disgrace checker remains a **manual** VICE compare. Match models
(`-VICIImodel 6569`) first. See `vice-oracle.md`.

## Focused workflows

- Binary smoke: `./build/c64m --help` (repo-root CMake; not `build/c64m/c64m`)
- Automation: `./build/c64m --headless --control-port PORT`
- SID: `tools/capture_sid_audio.py` and `tools/compare_sid_audio.py`
- CIA races: `tools/cia-timing-corpus/` (optional fetch into
  `external/cia-timing-corpus/`; not a ctest gate)
- VIC traces: build with `C64M_VIC_TRACE` and use `C64M_VICLOG`, `C64M_BALOG`,
  `C64M_SPRDMA`, `C64M_LINELOG` / `C64M_LINELOG_FULL`
- EoD capture: `build/eod_regression_capture` with `roms/system.rom`,
  `roms/character.rom`, `roms/1541.rom`, and the Edge of Disgrace D64s under
  `assets/c64/disks/`. Fine-checker bar: no mono column at x=24, `ones@24` about
  50%, seam 23/24 = 0. Top/bottom black bars solid at x=0.
- `assets/prg/` vs VICE: `vice-oracle.md` (`-autostartprgmode 1`, `-autoload`,
  `-VICIImodel 6569`)

## Performance

Turbo **2** / **`max`** (free-run, live pixels) is the throughput bar for full
correctness. Turbo `3` is hard-rejected. Breakpoint `fast` is turbo max.
There is no paint-off path.

Always bench **Release** (`-O3`) for speed claims. Debug inflates the VICE gap.

Same-host bake-off vs VICE `x64sc` warp (idle BASIC + `assets/c64/prg/lft-nine.prg`,
history off, Inspector off, 1541 off):

```text
cmake -B build-release -S . -DCMAKE_BUILD_TYPE=Release
./tools/c64/bake_max_vs_vice.sh
```

VICE knobs are in the script (`-warp`, SID off, true-drive off,
`-VICIImodel 6569`). VICE throughput uses remote-monitor `stopwatch` after
boot (the 2026-08 method); `-limitcycles` under-counts warp on the GTK3
binary. A VICE window opens for those recipes. Set `X64SC=` if the binary is
not auto-detected; `SKIP_VICE=1` runs the c64m side only. Default heavy title
is lft-nine (PRG, drive-off).

Measure serially (contention and thermal noise dominate):

```text
./tools/c64/bench_core_mhz.sh 20000000
./build-release/profile_c64_hotloop 20000000
./build-release/profile_runtime_hotloop 3 config-off
./build-release/profile_runtime_hotloop 3 config-off assets/c64/prg/lft-nine.prg
./build/profile_history_query
```

`profile_c64_hotloop` flags (any order after cycle count): `1541`,
`1541-one`, `media` (alias: turns on `emulate_1541` with the 1541 flags). Pure-core
cannot measure runtime/recorder/rings. Unpowered 1541s are not stepped; a powered
drive with ROM can dominate free-run. `get-state` during free-run is cached;
prefer `profile_*` or this bake script.

Absolute MHz is host-specific. Re-measure on the same class of machine after
performance work. Kill with `ctest` plus the demos that exercise the changed
path. Do not land VIC/CPU changes on bench-only evidence.
