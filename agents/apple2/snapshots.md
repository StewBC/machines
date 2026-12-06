# Machine snapshots

Durable Apple II snapshots: **`.a2state`** only (drop, `--sna`, quicksave,
control, Machine tab).

Serialize on the **runtime thread**. Host never touches `apple2_t`.

## Surfaces

| Surface | Path |
|---------|------|
| Drop `.a2state` on the window | `main.c` `handle_drop_file` → `runtime_client_load_state` |
| `--sna path` | After start + mounts |
| Alt+Shift+`.` / `,` | Quicksave / newest in the snapshot browse folder |
| Control | `save-state` / `load-state` |
| Misc → Machine | Unified Load/Save |

## Machine blob

`src/apple2_snapshot.c`: little-endian magic **`A2ST`** (`0x41325354`),
**version 3** (loads v1+). Chunked; not `memcpy` of `apple2_t`.

| Tag | Contents |
|-----|----------|
| `META` | flags, content mode, model, `mb_slot` |
| `CPU_` | CPU + micro state; **v2+** trailing `uint32_t prng` (v1 load keeps seed `0xA2A2A2A2`) |
| `RAM_` | **//e**: full **128K + 32K LC**. **][+ (v3)**: **main 64K + main LC 16K** only (no aux). Payload sizes `(64K\|128K)` × `(16K\|32K)`. Load accepts either; omitted aux restores the cold-reset baseline (zeros + floating-IO underlay). v1/v2 loads are always full. |
| `SOFT` | `state_flags`, key, strobed_slot, speaker, gameport |
| `VID_` | Beam H/V, frame_number/gen, last_video_byte, paint_enabled — **not** framebuffer / mono / phosphor |
| `SLOT` | per-slot type (incl. SSC) + diskii_present + mb_slot |
| `DSKs` | Disk II path queue + mechanical state |
| `SPrt` | SmartPort paths + handshake buffer |
| `MBrd` | VIA + AY chip state |
| `NSCK` | No-slot clock presence, matcher, and host-time offset. Omitted on old files: keep presence, clear offset and matcher |

SSC slot type is restored like other cards (`detach` then `attach_ssc` when the
type differs). ImageWriter raster / ACIA shift state are **not** persisted —
load re-attaches and resets the printer sink. Host `[printer] output_dir` comes
from options, not the snapshot blob.

**Referenced media only.** Snapshots store paths (`A2_SNAPSHOT_CONTENT_REFERENCED`);
there is no self-contained blob mode. Missing media path on load is a **hard
failure**. Dirty Disk II images are flushed to their files before save; a
failed flush fails the save.

Never serialize: host pointers, page maps, framebuffer, paste, write_history,
mono/phosphor, ImageWriter page buffer. After load: `softswitch_apply_full_map`,
rebind CPU callbacks, paint one frame.

Host `main.c` may append a **HOST** trailer (window/layout) outside the machine
blob. That is not part of `apple2_snapshot_*`.

## Runtime policy

On load: clear CPU history and frame ring (cycle epochs are wrong); invalidate
the Inspector tape; clear paste; **preserve** was-running vs paused.
Breakpoints are **not** inside the machine snapshot (they survive load; the
PC may no longer make sense).

Save prefers an instruction boundary when the CPU is mid-instruction.

## Tests

`apple2_snapshot` (machine round-trip, bad magic/version), `runtime_savestate`.
