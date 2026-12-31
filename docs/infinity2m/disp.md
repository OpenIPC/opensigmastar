# infinity2m: display, panel and framebuffer kernel modules

`open_mi_disp.ko`, `open_mi_panel.ko` and `open_fbdev.ko` are built from C
source that does what `mi_disp.ko`, `mi_panel.ko` and `fbdev.ko` of the i2m NVR
SDK (2020-03) do. No SigmaStar object is linked into them. The hardware layer
below them (`MHAL_DISP_*`, `MhalPnl*`, `MHAL_RGN_*`) is in `open_mhal.ko`.

| Folder | Content |
|---|---|
| `kernel/infinity2m/mi_disp` | `disp_ioctl.c` (46 ioctls), `mi_disp_impl.c` (device, layers, 16 input ports, tasks, interrupt, `/proc`), headers shared with the other two |
| `kernel/infinity2m/mi_panel` | `panel_ioctl.c` (19 ioctls), `mi_panel_impl.c` (panel, back light, MIPI DSI, GPIO, `/proc`) |
| `kernel/infinity2m/fbdev` | `mdrv_graphic_fbdev.c` (framebuffer driver), `mdrv_graphic_adapter_RGN.c` (graphics layer and cursor), `iniparser.c` (`fbdev.ini`) |

`*_layout_check.c` compares size and member offsets of the private structures
with those of SigmaStar's modules at build time.

The interrupt and `fbdev.ini` work as described in `docs/infinity2m.md`: both
modules request the same line of display device 0; `mi_disp` reads and clears
the status, `fbdev` only counts the vsync and wakes `FBIO_WAITFORVSYNC`.

## How it was checked

- **Machine code**, SigmaStar's compiler (GCC 8.2.1) and options:

  | Module | Functions | Identical | Same blocks, other order | Proven the same another way |
  |---|---|---|---|---|
  | mi_disp | 149 | 147 | `MI_DISP_IMPL_DeviceSetGammaParam` | `_MI_DISP_EnqueueInputTask`: other registers and block order; both versions run together with symbolic values give the same calls, stores, branch conditions and return values on every path |
  | mi_panel | 60 | 60 | | |
  | fbdev | 88 | 85 | `sstarfb_init` (also under the name `init_module`), `_MI_FBDEV_IMPL_OnDumpDevAttr` | |

  All tables and initial values are the same (18, 13 and 30 objects).
- **Interface**: the same exports (fbdev 9, the others none), parameters and
  imported symbols.
- **QEMU**, release compiler, SigmaStar's modules and these ones in the same
  machine, every screen picture and every text compared byte for byte:
  - The test suite, 13 tests, no difference: all output timings on VGA and
    HDMI, windows up to 16 at once, scaling up and down, zoom, position,
    pause/step/hide, colour matrix, colour temperature, gamma; framebuffer with
    alpha, colour key, pages, position, stretching, five formats, modes and the
    hardware cursor; 4, 9 and 16 decoded cameras with the user interface on top.
  - Own tests: four overlapping windows (picture in picture) with zoom and
    resizing; the `/proc` commands of `mi_disp` and `mi_panel`; LCD, CVBS, YPbPr,
    BT656, BT1120 and VGA outputs with their parameters; every panel call on
    five link types (TTL, LVDS, MIPI DSI, EXT, DAC); every ioctl number with a
    zero argument; debug messages at each level. The pictures of the windows, the
    return values and the values written to the registers are the same. What
    differs are frame and interrupt counters with the number of buffer switches
    that goes with them, addresses, uninitialised values (see below) and the
    picture during rotation, which the emulator does not model: both module sets
    point the window at address 0 and it shows the kernel's memory there.
  - For panel, HDMI, DAC and PLL registers, blank, per-pixel alpha and an
    ARGB8888 cursor the emulator has no picture, only the recorded register
    writes; these are the same.
  - Open: in one of 38 runs of the zero argument test with these modules the test
    program stopped between closing and opening the device (the kernel went on).
    It did not come back in the later runs and was never seen with SigmaStar's
    modules; the place is in `mi_common` or the emulator, the cause is not known.
- **Not checked**: anything on a real recorder or panel; rotation as a picture;
  unloading (it fails in the emulator with SigmaStar's modules as well).

## Bugs of SigmaStar's modules

The source keeps them.

### Worth fixing

| File | Function | What happens | How reached |
|---|---|---|---|
| `disp_ioctl.c` | `ioctl_table` | Entry 12 is empty and is called without a check: jump to address 0. Seen in QEMU | ioctl 12 on the device, from any process that can open it |
| `mi_disp_impl.c` | all calls with a device, layer or port number | The check is `id > number of ids` on signed numbers: device 1, layer 2, port 16 and negative numbers pass and select memory outside the tables. Seen in QEMU: `echo clear 0 16` crashes | wrong number from any process |
| `mi_disp_impl.c` | `MI_DISP_IMPL_GetPubAttr` | The semaphore is released twice on success: its count grows and the lock no longer excludes anyone | every successful `MI_DISP_GetPubAttr` |
| `mi_disp_impl.c` | `MI_DISP_IMPL_GetPubAttr` | Inverted check: `eIntfSync` is filled in only for an invalid interface type, then from outside the array | every call; the caller never gets the timing |
| `mi_disp_impl.c` | `MI_DISP_IMPL_EnableVideoLayer` | Returns with the semaphore taken when the bound device number is wrong: every later call hangs | wrong `MI_DISP_BindVideoLayer` before |
| `mi_disp_impl.c` | `MI_DISP_IMPL_DeviceSetGammaParam` | `memdup_user` result compared with NULL only: an error pointer is used and freed. A table with no entries crashes too (seen in QEMU) | bad table address, or `u16EntryNum` 0 |
| `mi_disp_impl.c` | `_MI_DISP_DebugDumpFrame` | The path is copied without a limit into 50 bytes, before the numbers are checked | `echo dumpframe 0 0 <long path>` |
| `mi_panel_impl.c` | `MI_PANEL_IMPL_SetMipiDsiConfig` | The same `memdup_user` mistake; a failed copy returns success | bad command buffer address |
| `mdrv_graphic_fbdev.c` | cursor dump command | `strncpy` of the `/proc` argument without a limit into a 256-byte stack buffer | long argument |
| `mdrv_graphic_fbdev.c` | ini file reading | A missing key gives NULL to `kstrtou8`/`kstrtou16`: crash while loading | incomplete `fbdev.ini` |

### Others

`mi_disp`:

- `SetInputPortDispPos` refuses a window that touches the right or bottom edge;
  `SetZoomInWindow` returns 0 for wrong numbers too; `SetInputPortSyncMode`
  stores nothing; `SetVideoLayerAttrBegin`/`End` ignore failures of single ports.
- Pointers are read for the debug message before the NULL check (`SetPubAttr`,
  `SetVideoLayerAttr`, `SetInputPortAttr`, the parameter setters);
  `SetVideoLayerRotateMode` and `GetOutputTiming` do not check all of them.
- `GetOutputTiming` always reports the HDMI timing. `GetScreenFrame` and
  `ReleaseScreenFrame` always fail. 1080I60, 480i60, 576i50 and 960H NTSC have
  no hardware timing.
- `/proc` command `getcapframe` writes a buffer that was never filled and does
  not free it. `dumpframe` leaves the file open when a write fails.
- `DeInit` removes MMU client 0x2a twice and 0x2b never.
- Messages: `GetLcdParam` says HDMI, `ResumeInputPort` prints the port as layer,
  the menuload buffer is called "Main buffer".

`mi_panel`:

- `GetTimingConfig` swaps width and height; it and `GetPowerOn` return success
  on failure. `GetBackLight` does not fill in duty and period: the
  caller gets whatever the kernel's buffer held before. `SetIndex` and `GetTotalNum` always fail.
- `GPIO_Init` does not free the pins when it fails, does not check `kmalloc` and
  starts a new `idr` at each call. `SetGpioStatus` never records the direction.
- `GetPanelParam` leaves out the PWM fields.

`fbdev`:

- `FBIOSET_DISPLAYLAYER_ATTRIBUTES` with the destination mask always fails;
  `check_var` sets `yres` from the current `xres`; the 16-bit alpha command does
  nothing; failed copies to the user return a positive number.
- The GUI commands accept one layer number too many.
- `Init` reports success when the interrupt was not granted; a failed load leaves
  device, class and number behind; `free_irq` can get another device id than
  `request_irq`; the framebuffer memory is never freed.
- `FBIO_WAITFORVSYNC` waits for ever, and cannot be interrupted, when the
  display is off.

The later SSD20x release has more than this module set: in `mi_disp` rotation
and flipping by the 2D engine and more `/proc` commands, in `mi_panel` a PWM
ioctl, in `fbdev` a changed cursor and open/release path. None of it is here.
