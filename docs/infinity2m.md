# infinity2m: the NVR media stack from source

SSD201, SSD202D and SSR621Q. All 13 kernel modules and 24 user-space libraries
of SigmaStar's i2m NVR SDK (2020-03) are built from source here; no object of
the SDK is linked. The two files of the decoder core's program
(`chagall-*.bin`) are SigmaStar's and are not part of this repository.

The interfaces are those of the 2020-03 SDK. What SigmaStar improved later, in
the SDK of 2020-12 and in its modules of 2022/2023, was compared function by
function and taken where it helps; see "Newer SigmaStar versions" on each page.

| Part | Source | Details |
|------|--------|---------|
| `open_mhal.ko`: display, panel, regions (GOP, OSD, cover) | SigmaStar's own, from the SSR621 boot release (`boot_621_release_20200522`), brought to the state of the 2020-03 module (`kernel/{disp,panel,rgn,common}`) | [mhal-a.md](infinity2m/mhal-a.md) |
| `open_mhal.ko`: command queue, IMI heap, DIVP, GE, frame | rebuilt from the SDK's module (`kernel/infinity2m/mhal`) | [mhal-a.md](infinity2m/mhal-a.md) |
| `open_mhal.ko`: JPEG encoder, audio | the same | [mhal_venc.md](infinity2m/mhal_venc.md), [mhal_aio.md](infinity2m/mhal_aio.md) |
| `open_mi_common.ko`, `open_mi_sys.ko` | `kernel/infinity2m/mi_{common,sys}` | [sys.md](infinity2m/sys.md) |
| `open_mi_vdec.ko` | `kernel/infinity2m/mi_vdec` | [mi_vdec.md](infinity2m/mi_vdec.md) |
| `open_hdmitx.ko`; `open_mi_hdmi.ko` and `libmi_hdmi`, optional | `kernel/hdmitx`, `kernel/infinity2m/mi_hdmi` | [hdmi.md](infinity2m/hdmi.md) |
| `open_mi_vdisp.ko` and `libmi_vdisp`, optional | `kernel/infinity2m/mi_vdisp` | [mi_vdisp.md](infinity2m/mi_vdisp.md) |
| `open_mi_disp.ko`, `open_mi_panel.ko`, `open_fbdev.ko` | `kernel/infinity2m/{mi_disp,mi_panel,fbdev}` | [disp.md](infinity2m/disp.md) |
| `open_mi_gfx.ko`, `open_mi_divp.ko` | `kernel/infinity2m/mi_{gfx,divp}` | [mi_gfx.md](infinity2m/mi_gfx.md), [mi_divp.md](infinity2m/mi_divp.md) |
| `open_mi_venc.ko`, `open_mi_ipu.ko` | `kernel/infinity2m/mi_{venc,ipu}` | [mi_venc.md](infinity2m/mi_venc.md), [mi_ipu.md](infinity2m/mi_ipu.md) |
| `open_mi_ai.ko`, `open_mi_ao.ko` | `kernel/infinity2m/mi_{ai,ao,aio}` | [audio-ko.md](infinity2m/audio-ko.md) |
| `libmi_*.so`, `libcjson.so`, `libcam_{os,fs}_wrapper.so` | `userspace/infinity2m` | [libs.md](infinity2m/libs.md) |
| sound libraries and codecs | `userspace/infinity2m`, mostly shared with other chips | [audio-libs.md](infinity2m/audio-libs.md) |

Each page lists the checks, what is not checked, and SigmaStar's bugs that
were found. Nothing loads or needs the two optional modules, which SigmaStar
has since 2022.

## What a program may notice

- Memory from `MI_SYS_MMA_Alloc`, and pictures a program took and did not give
  back, are freed when the program ends. A block can no longer be left behind
  for another program. SigmaStar's modules of 2022 do the same; those of 2020
  kept both. See [sys.md](infinity2m/sys.md).
- Decoder calls after `MI_VDEC_DeInitDev` return an error; they crashed the
  kernel. A decoder that stops answering is started again. See
  [mi_vdec.md](infinity2m/mi_vdec.md).

## What the chip can do

- **Decoding**: H.264 and H.265, up to 32 channels.
- **Encoding**: JPEG only. The H.264 and H.265 encoder functions of `mhal`
  answer "not support", as SigmaStar's do; the registers of those encoders
  read zero on an SSR621Q.
- **Neural networks**: `mi_ipu` exists in the SDK, but the unit answers with a
  bus error on an SSR621Q. The module is kept so that the set is complete.

## How it was checked

SigmaStar's modules carry their debug information and name their compiler, GCC
8.2.1. The functions were first written so that this compiler gives the same
machine code as SigmaStar's for almost every one of them; then bugs were fixed
and newer code was taken. The pages above count both and say how the others
were compared. All exports, module parameters and library exports of the SDK's set
are there. The build for OpenIPC firmware's compiler runs the same tests as
SigmaStar's set in qemu-bench's `ssr621q` machine: decoding (one to 16
cameras), display, framebuffer, graphics, scaler, JPEG and sound, with
pictures, texts and register writes compared.

On a recorder (SSR621Q, HDMI monitor, seven cameras) an earlier state of the
modules, before the newer code was taken, ran for 8.7 hours with OpenIPC's
recorder program: live view, changes of the layout, playback of four cameras,
snapshots and sound, with the frame rates and the load of SigmaStar's modules
and no kernel fault.

The present state, modules and libraries built for musl, ran on the same
recorder for a first hour: seven cameras live, recording to the disk and
snapshots, no kernel fault and no restart. HDMI reported 720p60; the picture
and the sound on the monitor were not looked at in that run. Unloading the
modules was tried in QEMU only, DSI and TTL panels on no hardware.

A few small functions of SigmaStar's `mhal.ko` have no counterpart by name.
`Drv{Disp,Pnl}Module*`, `rgn_init` and `rgn_exit` belong to start-up code a
module never runs. `Hal{Gop,Osd,Cover}{Init,Query}`, `Hal*Trans*Id` and
`_DrvOsdExecQueryFunc` only look up which function to call next, which the boot
release does directly. `HalGopEnsureIdle` and `__HalDispIf*DacTrim` are empty.

## The decoder's channel messages

`mi_vdec` prints a `[WRN]` line for every step of a decoder channel's life
(create, start, a buffer's allocation and release, stop, destroy), a dozen for
one picture decoded on the side. They do not follow `debug_level`: the module
keeps a print level of its own in `_stVdecDbgInfo`, which
`_MI_VDEC_CreateDevice` sets to 1 whenever an application opens the decoder,
so a level set from a script lasts only until the application's next start.
`open_mi_vdec` sets it to its parameter `print_level` there instead, 0 unless
asked: those lines only. The module's errors, decode timeouts and a full
stream buffer do not follow this level and are printed as before.

- `insmod open_mi_vdec.ko print_level=1`, or
  `/sys/module/open_mi_vdec/parameters/print_level`: from the application's
  next start.
- `echo setprint 0 1 > /proc/mi_modules/mi_vdec/mi_vdec0`: now (the first
  number is where to: 0 `printk`, 1 `mi_sys`'s log).

## The display interrupt

`fbdev` has no interrupt of its own. It asks the display HAL for display
device 0's (`MHAL_DISP_GetDevIrq`), `INT_IRQ_DISP0` (GIC SPI 52, level),
and requests it shared as `fbdev_dispVsync`; `mi_disp` requests the same
line as `mi_disp_isr` when an application enables the device. The line is
the MOP vsync flag (bank `0x1405` reg `0x02` bit 0, mask reg `0x0C` bit 0,
`hal_disp_irq.c`):

- `mi_disp` unmasks it while a display device is enabled
  (`MHAL_DISP_EnableDevIrq`) and masks it again when the device is
  disabled. Its ISR reads the flag and acks it (`MHAL_DISP_ClearDevInterrupt`:
  mask, unmask), which drops the line. Called with no flag set, it prints
  the line above with a bare `printk`, whatever its `debug_level`.
- `fbdev`'s handler reads no status and acks nothing: it counts a vsync,
  wakes `FBIO_WAITFORVSYNC` and returns `IRQ_HANDLED`. It must not ack:
  `mi_disp` takes a new picture only on a vsync whose flag it has seen.

So the framebuffer's vsync ticks once a frame, and only while an
application has an MI_DISP device enabled. Panning, cursor
(`FBIOSET_CURSOR_ATTRIBUTE`), colour key and show/hide calls wait for the
next tick, uninterruptibly, once display device 0 exists. Nothing in
`fbdev` can keep `mi_disp`'s ISR from running: it runs whenever the line
does.

## Without `/config`

The SDK installs a `/config` directory that three of the modules reach. OpenIPC firmware has none; this is where each use went.

**`mi_sys` and `config_tool`.** While it loads, `mi_sys` registers the
files of `/proc/mi_modules/common/` and runs, through
`call_usermodehelper(..., UMH_WAIT_PROC)`, its parameter
`default_config_path` (`/config` when unset) + `/config_tool` twice:
argv `{<dir>/load_mmap, <dir>/mmap.ini}` (`MI_SYSCFG_SetupMmapLoader`) and
`{<dir>/load_config}` (`MI_SYSCFG_SetupIniLoader`); the SDK's tool picks the
job from `argv[0]`. Without the tool the module never finishes loading.
What the tool writes, and what reads it:

| File | Format | Kept in `mi_sys` | Read by |
|------|--------|------------------|---------|
| `memory_info` | text, `total miu0 miu1 boundary items 4k_align miu1_enable` | `_stMemoryInfo` | `MI_SYSCFG_GetMemoryInfo` (mi_sys) |
| `mmap_info` | text per entry, `name gid addr size layer align type miu cma`; the file offset of each write is the entry's index, which must be below `items` (24 at most) | `_stMmapInfo[24]` | `MI_SYSCFG_GetMmapInfo`, by name: fbdev, mi_gfx, mi_ao, mi_ai, mi_vdec, mi_venc, mi_disp |
| `config_info` | binary `MI_SYSCFG_Config_t`, 441896 bytes, copied to the write's offset; one that ends behind the 441896 bytes gets `EINVAL` | `_stConfig` | `MI_SYSCFG_GetPanelInfo` (mi_disp): the panel table (count, `PanelInfo_t[100]`), searched by `EN_DISPLAYTIMING_RES_TYPE`; `MI_SYSCFG_GetDLCTableCount` (no importer) |
| `pq_info` | binary, first 32 bytes of `MI_SYSCFG_PQConfig_t`: DBC values, rows and columns of each table | `_stPQConfig` | nothing but its read handler |
| `noise_table`, `motion_table`, `motion_hdmi_dtv_table`, `motion_comp_pc_table`, `misc_table`, `misc_luma_table`, `misc_param_table` | binary, rows x cols bytes, refused unless the size matches `pq_info` | `_stPQConfig` | nothing but their read handlers |

The read handlers do not honour the file offset as `cat` expects (`cat`
on them never ends; a read of `config_info` stops at its last byte);
a single read of the exact size, at offset 0 (for `mmap_info`, at the
entry's index), is safe. The SDK's `config_tool` read `mmap.ini`,
`model/Customer_1.ini`, `board.ini`, the 26 `panel/*.ini`, `DLC/DLC.ini`,
`ColorMatrix/ColorMatrix.ini` and `PQ_general/PQConfig.ini` (an `LD_PRELOAD`
log of its `fopen`s); `pq/*.bin`, also in the SDK's `/config`, are read by
nothing. OpenIPC firmware builds its own `config_tool` with the resulting
tables compiled in (sigmastar-osdrv-infinity2m, `src/config_tool.c`) and
loads `open_mi_sys` with `default_config_path=/usr/lib/sigmastar`. `mi_sys`
also looks for `<default_config_path>miuprotect.txt` (no slash; the SDK has
none either) and quietly goes on without it.

**`fbdev`** reads the file its parameter `default_config_path_file` names
(`/config/fbdev.ini` when unset).

**`mi_vdec`** opens its decoder firmware at `/lib/firmware/chagall-normal.bin`
and `/lib/firmware/chagall-latency.bin`; SigmaStar's module looks in
`/config/vdec_fw/{normal,latency}/chagall.bin`. Two register-dump commands of
`mi_vdec` and one of `mi_sys` ran an SDK tool, `/config/riu_r`, through
`/bin/sh -c`; they run `: riu_r` with the same arguments, which does nothing.

Left as they are: the fallbacks without parameters (`/config` and
`/config/` in `mi_sys`, `/config/fbdev.ini` in `fbdev`), unused when the
parameters are passed.

Checked in qemu-bench's `ssr621q` machine, OpenIPC firmware without
`/config`: all modules load with no oops, `open_mi_vdec` decodes the four
test cameras (three H.264, one H.265) into the 2x2 view, and the state
`mi_sys` keeps (every file of `/proc/mi_modules/common`, read once at the
exact size) is the same as with the SDK's `config_tool` and `/config`,
except three members of `config_info` nothing reads: `m_pCurrentPanelInfo`
(the SDK tool's own pointer), `m_PQPathName` (`/config/pq/`) and
`m_stMatrx` (stack leftovers of the SDK tool; they differ between two of its
own runs too).
