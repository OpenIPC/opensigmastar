# infinity2m: display, panel and framebuffer kernel modules

`open_mi_disp.ko`, `open_mi_panel.ko` and `open_fbdev.ko` are built from C
source that does what `mi_disp.ko`, `mi_panel.ko` and `fbdev.ko` of the i2m NVR
SDK (2020-03) do, without the bugs listed below and with what SigmaStar added
in its later versions, see the end of this page. No SigmaStar object is linked into them. The hardware layer
below them (`MHAL_DISP_*`, `MhalPnl*`, `MHAL_RGN_*`) is in `open_mhal.ko`.

| Folder | Content |
|---|---|
| `kernel/infinity2m/mi_disp` | `disp_ioctl.c` (48 ioctls), `mi_disp_impl.c` (device, layers, 16 input ports, tasks, interrupt, `/proc`), headers shared with the other two |
| `kernel/infinity2m/mi_panel` | `panel_ioctl.c` (20 ioctls), `mi_panel_impl.c` (panel, back light, MIPI DSI, GPIO, `/proc`) |
| `kernel/infinity2m/fbdev` | `mdrv_graphic_fbdev.c` (framebuffer driver), `mdrv_graphic_adapter_RGN.c` (graphics layer and cursor), `iniparser.c` (`fbdev.ini`) |

`*_layout_check.c` compares size and member offsets of the private structures
with those of SigmaStar's modules at build time.

The interrupt and `fbdev.ini` work as described in `docs/infinity2m.md`: both
modules request the same line of display device 0; `mi_disp` reads and clears
the status, `fbdev` only counts the vsync and wakes `FBIO_WAITFORVSYNC`.

## How it was checked

- **Machine code**, SigmaStar's compiler (GCC 8.2.1) and options, before the
  bugs were fixed:

  | Module | Functions | Identical | Same blocks, other order | Proven the same another way |
  |---|---|---|---|---|
  | mi_disp | 149 | 147 | `MI_DISP_IMPL_DeviceSetGammaParam` | `_MI_DISP_EnqueueInputTask`: other registers and block order; both versions run together with symbolic values give the same calls, stores, branch conditions and return values on every path |
  | mi_panel | 60 | 60 | | |
  | fbdev | 88 | 85 | `sstarfb_init` (also under the name `init_module`), `_MI_FBDEV_IMPL_OnDumpDevAttr` | |

  All tables and initial values are the same (18, 13 and 30 objects). After the
  fixes the functions that no fix touched still give the same code, but for the
  new addresses of a few variables and one inlined function.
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
  - One of 38 runs of the zero argument test stopped between closing and opening
    the device. That fits the interrupt bug of `DeInit` below; it did not come
    back in 90 runs with the fix.
  - Two programs that open and close the display at the same time could still
    crash or stop the kernel, with SigmaStar's modules too: `mi_common` ran the
    set-up of one against the take-down of the other. That is fixed there; with
    it 14 rounds passed.
- **Not checked**: anything on a real recorder or panel; rotation as a picture;
  unloading `mi_disp` and `mi_panel`.

## Bugs of SigmaStar's modules

Bugs that crash or stop the kernel, use memory they do not own, or make a call
useless are fixed; each fix is a commit of its own. Every "seen in QEMU" was
seen with the unfixed code and is gone with the fixed one, same test. The rest is
kept, see below.

### Fixed

`mi_disp`:

| Function | What happened | How it was reached | Proof |
|---|---|---|---|
| `MI_DISP_IMPL_DeInit` | The device was unregistered, and so freed, before `free_irq()`. A display interrupt in between used freed memory: crash, or a wait without end | every close of `/dev/mi_disp` | QEMU: panic with 60 ms of delay after the unregistering, and without any delay now and then; none with the same delay now, and none in 90 runs of the zero argument test |
| all calls with a device, layer or port number | The check was `id > number of ids` on signed numbers: device 1, layer 2, port 16 and negative numbers passed | wrong number from any process, `echo clear 0 16` | QEMU: five calls crashed, all return an error now |
| `MI_DISP_IMPL_GetPubAttr` | The semaphore was released twice: its count grew and the lock no longer excluded anyone | every successful call | QEMU: count 6 after five calls, now 1 |
| `MI_DISP_IMPL_GetPubAttr` | Inverted check: `eIntfSync` was filled in only for an invalid interface type, from outside the array | every call | QEMU, with the ioctl itself. `MI_DISP_GetPubAttr()` of `libmi_disp` does not pass the interface type on, so through the library the timing is still that of type 0 (CVBS) |
| `MI_DISP_IMPL_EnableVideoLayer` | Returned with the semaphore taken when the bound device number was wrong | cannot happen any more, the bind refuses the number | by reading |
| `MI_DISP_IMPL_DeviceSetGammaParam` | `memdup_user` result compared with NULL only: an error pointer was used and freed. A table with no entries crashed too, and one shorter than 33 was read past its end | bad address; gamma switched off without a table | QEMU: both crashed; an error and success now |
| `_MI_DISP_DebugDumpFrame` | The path was copied without a limit into 50 bytes, before the numbers were checked | `echo dumpframe 0 0 <long path>` | QEMU: corrupted stack, refused now |
| `_MI_DISP_DumpFrame` | The file stayed open after an error; the address of a removed mapping stayed in the picture's description | full disk, unknown format; every dump | QEMU: the full disk could not be unmounted, now it can; same files. The address: by reading |
| `_MI_DISP_EnqueueInputTask` | A step was used up although the picture was put back for later | `MI_DISP_StepInputPort` | QEMU: with the scripted 60 steps, several runs each: up to 4 steps a run showed nothing (more on a busy computer), now every step of 840 shows exactly one picture |
| `_MI_DISP_EnqueueInputTask` | A picture that was dropped because the port could not be switched on stayed the port's next picture, and all later ones waited for it | failure of the display HAL | by reading |
| `/proc` commands `getcapframe`, `bgcolor` | The layer or device number was not checked: NULL pointer | `echo getcapframe 0 2 /tmp/a`, `echo bgcolor 1 0` | QEMU: both crashed, an error now |
| `/proc` command `getcapframe` | The buffer was never given back, and a failed write was reported as success | every call, also with a path that cannot be opened | QEMU: after 39 calls at 1080p no memory was left, now 100 of 100 work; an error now on a full disk |
| all `/proc` commands with a layer or port number | The number was cut to 8 bits before the check: 256 was taken for 0 | `echo hide 256 256` | QEMU: hid port 0 of layer 0, an error now |
| `/proc` commands `hide`, `show`, `pause`, `resume`, `step`, `clear`, `colortemp` | The result was thrown away, a command that failed reported success | `echo hide 0 5` with port 5 disabled | QEMU: success, an error now |

`mi_panel`:

| Function | What happened | How it was reached | Proof |
|---|---|---|---|
| `MI_PANEL_IMPL_SetMipiDsiConfig` | The same `memdup_user` mistake; a failed copy returned success | bad command buffer address | QEMU: crashed, an error now |
| the same | The copy of the panel's commands was freed while the panel HAL kept its address | `echo setmipidsi hpw 12` after it | QEMU, register trace: other memory of the kernel was sent to the panel, now the commands |
| `MI_PANEL_IMPL_Init` | When it failed it had already cleared the module's state: every program that used the panel lost it, their calls and `DeInit` failed from then on | a third `MI_PANEL_Init` while two are in use | QEMU: the first program's calls failed, now they go on |
| the same | A program that ended without `MI_PANEL_DeInit` left its instance behind. The panel HAL has two, so after two such programs every `Init` failed until the modules were loaded again | program killed or ended without `DeInit` | QEMU: 300 random kills, then `Init` failed; now it works. See below |
| `MI_PANEL_IMPL_GPIO_Init` | Every call forgot the pins that were already taken: they were never freed again, and `SetGpioStatus` and `SetCmd` stopped working | a second call, by any program | QEMU: `GPIO_Init` failed for ever, now it works after the programs are gone |
| `MI_PANEL_IMPL_Init` | When mi_sys had no memory for the device, the proc commands were given to a device that did not exist: `BUG` | out of memory at `MI_PANEL_Init` | QEMU, mi_sys refused once: `BUG`, now `Init` returns an error and the next one works. The device comes first, so a failed `Init` touches no panel |
| `/proc` command `settiming` | A name without a value: NULL pointer | `echo settiming width 720 hpw` | QEMU: crashed; refused now, and nothing is set |
| `/proc` text | The panel name was printed up to a zero byte that need not be there | `SetPanelParam` with a name of 48 characters | QEMU: bytes of the stack behind the name were printed, now 48 characters at most |

What happens to the panel when a program ends without `MI_PANEL_DeInit`:

- `mi_disp` takes its device down when the last program closes it. `mi_panel`
  does not: destroying the instance gives back the panel's clocks, and the
  picture would go. It only notes that nobody is left. The panel's state stays,
  so a program can still set it without an `Init`, as before.
- The next `Init` takes the instance over and writes no register. An instance
  that is left over beside it is given back, and the GPIOs are free for
  `MI_PANEL_GPIO_Init`. An `Init` for another link type builds the instance anew.
- While any program has the device open nothing changes, whoever ends: as with
  SigmaStar's module a second `Init` succeeds and a third one fails. A helper
  that inherited the open device from its parent counts as a user.
- In QEMU (LCD output, register trace) the kill wrote no register of the panel
  or its clocks, and the screen was the same before, after, and at the end of
  all restarts.

`fbdev`:

| Function | What happened | How it was reached | Proof |
|---|---|---|---|
| cursor dump command | The path was copied without a limit into 256 bytes on the stack | long path | QEMU: corrupted stack, refused now |
| `/proc` commands | Arguments were used without counting them: NULL pointer | `echo GUI_SHOW` | QEMU: crashed, refused now |
| `fbdev.ini` | A missing key gave NULL to the number parsers or to the search in `mmap.ini`. After a failed load the character device, class and device stayed and pointed to freed memory | incomplete file | QEMU, five files: all crashed. Now a missing layer number refuses the load and leaves nothing behind; a missing cursor or layer order key is reported and skipped; without `FB_MMAP_NAME` the memory comes from the heap |
| `FBIOSET_CURSOR_ATTRIBUTE` | Every line was copied with the pitch the program gives, without a limit: kernel memory behind the cursor overwritten | large `u32Pitch` | QEMU: crashed; now a line is cut at 512 bytes, cursor pictures as before |
| cursor calls | NULL pointer without an `FB_CURSOR` section | either ioctl | QEMU: crashed, an error now |
| `sstar_fb_mmap` | The size was not checked: all memory behind the framebuffer could be mapped | `mmap` of `/dev/fb0` | QEMU: 8 MB more were mapped, refused now |
| wait for a vsync | Without a limit and not even ended by a kill | `FBIO_WAITFORVSYNC`, cursor and layer calls with the display interrupt off | QEMU: still there 3 s after a kill, now it ends |
| `sstar_FB_DeInit` | `free_irq` got another owner than `request_irq`: the handler stayed after unloading | `rmmod` after `mi_disp` was closed | QEMU: crashed, now it does not |
| the same | A window update queued by the interrupt handler was not waited for before its data was freed | `rmmod` right after a change of the output timing | by reading |
| `DrvDispCtxInit`, `DrvPnlCtxInit` | without memory the contexts were left half made and counted as ready | start without memory | by reading |
| `MI_Moduledev_RegisterDev` | When mi_sys had no memory for the device, the proc commands were given to a device that did not exist: `BUG` | out of memory when the module is loaded | QEMU: `BUG`, now the frame buffer works without its proc entry |
| `/proc` commands `GUI_SHOW`, `GUI_SET_CLRKEY`, `GUI_DISABLE_CLRKEY` | One number too many was accepted. The framebuffer of another driver there was used as one of ours | `echo GUI_SHOW 1 on` | QEMU with a second framebuffer driver: its data was used, an error now |
| `/proc` command `CURSOR_DUMP` | The end of the first cursor buffer was counted as part of it, so the first buffer was written when the second was shown | every second cursor picture | QEMU, five pictures: the 2nd and 4th dump had the picture before, now all five are right |

The empty entry 12 of `mi_disp`'s ioctl table needs nothing here: `mi_common`
checks for empty entries, see [sys.md](sys.md).

### Kept

`mi_disp`, because a working program may rely on it, or no harm comes of it:

- `SetInputPortDispPos` refuses a window that touches the right or bottom edge;
  `SetZoomInWindow` returns 0 for wrong numbers too; `SetVideoLayerAttrBegin`/`End` ignore failures of single
  ports.
- Pointers are read for the debug message before the NULL check (`SetPubAttr`,
  `SetVideoLayerAttr`, `SetInputPortAttr`, the parameter setters);
  `SetVideoLayerRotateMode` and `GetOutputTiming` do not check all of them. The
  ioctls always pass an address in the command's own buffer.
- `GetOutputTiming` always reports the HDMI timing. `GetScreenFrame` and
  `ReleaseScreenFrame` always fail: they were never written. 1080I60, 480i60,
  576i50 and 960H NTSC have no hardware timing.
- `/proc` command `getcapframe` writes a buffer that was never filled (root
  only).
- `DeInit` removes MMU client 0x2a twice and 0x2b never.
- `_MI_DISP_EnqueueInputTask` drops a picture that comes when the port was
  disabled and enabled again and its old picture is not given back yet. This is
  one of the two places where a window can stay dark after 16 cameras were
  stopped and started at once ([sys.md](sys.md) has the other and usual one).
  Keeping such pictures was tried and taken out again: a picture that had to
  wait before the restart is not among those `mi_sys` clears, so it comes here
  too, and it looks like a new one. In QEMU, with a delay added to reach this
  place at all, all 8 pictures that were kept were from before the restart and
  were shown; all 6 that the original drops were old as well. Without the delay
  the place was not reached in 30 runs of the 16 camera test. In 17 of them the
  cameras were restarted at once; the windows were dark after the first restart
  in every one of these, with and without the change (with the older emulator,
  see [sys.md](sys.md)).
- Messages: `GetLcdParam` says HDMI, `ResumeInputPort` prints the port as layer,
  the menuload buffer is called "Main buffer".

`mi_panel`, for the same reasons:

- `GetTimingConfig` swaps width and height; it and `GetPowerOn` return success
  on failure. `GetBackLight` does not fill in duty and period. `SetIndex` and
  `GetTotalNum` always fail.
- `GPIO_Init` does not free the pins when it fails (`DeInit` and the next
  take-over do) and does not check `kmalloc`. `SetGpioStatus` never records the direction.
- `GetPanelParam` leaves out the PWM fields.
- With two `Init` in use all calls go to the later instance, and the first
  `DeInit` takes it away from both programs.

`fbdev`, because the fix would change pictures or return values:

- `FBIOSET_DISPLAYLAYER_ATTRIBUTES` with the destination mask always fails;
  `check_var` sets `yres` from the current `xres`; the 16-bit alpha command does
  nothing; failed copies to the user return a positive number.
- `Init` reports success when the interrupt was not granted.

## Newer SigmaStar versions

Compared function by function with SigmaStar's SDK of 2020-12 and its modules of
2022/2023. Numbers, structures, exports and return values of the 2020-03
interface are unchanged; what is new has numbers of its own.

### Taken

`mi_disp`, `libmi_disp`:

| What | Since | Ours |
|---|---|---|
| A picture is given to the display when its turn has come, not when it arrives. One the display refuses stays and is tried again with the next vsync; before, it was lost ("flip task failed") or a busy loop waited for the right moment | 2020-12, 2022/2023 | the same. A picture on the screen is given again only when its window or zoom changed, the later module does it at every vsync |
| The old pictures of windows closed together are given back after one common wait of two to three frames, which sleeps. It was a busy loop of two frames for each window, one after the other, and as a new window size now goes in from the same thread, 4 windows enlarged after 12 others were closed came up to 24 frames late | ours | no change for a single window |
| A new window, position or zoom shows at once, also while paused; the source is as large as the picture, whatever the port was told; a window over the edge is cut | 2022/2023 | only the direction that is too large is cut, the later module cuts both |
| `MI_DISP_SetInputPortSyncMode`: with `CHECK_PTS` late pictures are dropped, `MI_DISP_SetPlayToleration` is the limit for a jump of the time stamps | 2020-12 | the same; free run stays the default |
| Turning by 180 degrees with the blitter. It returned an error before | 2020-12, gone again later | a buffer per layer, each picture turned once, zoom mirrored, error without `mi_gfx` or memory. Port 0 of a layer, YUV 4:2:0 |
| `MI_DISP_ClearInputPortBuffer(.., bClrAll)`: waiting pictures go; with `TRUE` the one on the screen too | 2020-12, 2022/2023 | programs built for 2020-03 send a shorter command and get what they had |
| `MI_DISP_GetInputPortPts`, `MI_DISP_DeviceSetPqConfig` | 2022/2023 | ioctls 47 and 48. The later module put them in the middle and moved 20 numbers |
| Pictures taken at the rate given with the bind | 2022/2023 | needs the frame rate call of `mi_sys`, without it as before |
| Windows in 2560x1440 and 3840x2160 use half the columns, as the pipe is 1920 wide | 2020-12 | position halved as well. A picture wider than half its window has to be scaled down before |
| A user timing without sizes keeps the last one; disabling a port resets pause and counters; an unbind forgets the source | both | the same |
| Parameter `thread_priority`, commands `syncmode`, `debug on/off`, `rotate <layer> 3`, columns for retries | both | the same |

`mi_panel`, `libmi_panel`: `MI_PANEL_PWM_Init` (2020-12, ioctl 19), and the
shorter MIPI structure of 2022/2023 beside the old one, told apart by its size.

`fbdev`: the graphics layer is told the timing of the display; the cursor goes
with the last program and comes back with the next; framebuffer memory is given
back; palette for 8 bit pictures; alpha of ARGB1555 on the second layer and the
longer alpha command; the boot picture's memory is freed at the first change of
page (`default_reserved_mem_name`).

### Already there

The interrupt is freed before the device, opening and closing exclude each
other (`mi_disp`); cursor without a memory area of its own, interrupt cookie,
half the width above 1920 pixels (`fbdev`).

### Not taken

| What | Why |
|---|---|
| The later numbers of ioctls 26 to 46 of `mi_disp` | old programs would call the wrong function |
| `MI_DISP_*` functions inside the kernel, screen frame helpers | nobody calls them, the screen capture still returns an error |
| Half width asked from the source, larger input buffers | 2020-12 only, taken out again by SigmaStar |
| A turned layer shows only sources that confirm the turning | a source that does not know the message would stay dark |
| `mi_panel`: take-down with every program that ends; no spread spectrum from `SetPanelParam` | the picture of the other programs would go; a loss |
| `mi_panel`: slower clock of `SetCmd` | same data; whether it is SigmaStar's or made for one device cannot be told |
| `fbdev`: key `FB_HWLAYER_OUTPUTCOLOR` | every `fbdev.ini` has it and 2020-03 ignores it: the user interface would change to another colour path everywhere, which only a real screen can prove |
| `fbdev`: `resume` | the kernel is built without power management |
| `fbdev`: memory at the first open, success without memory | a program would find a framebuffer it cannot use |
| `fbdev`: another cursor structure under the same number | old programs |
