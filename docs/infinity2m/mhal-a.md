# open_mhal.ko (infinity2m): GE, DIVP, CMDQ, IMI heap, frame, display, regions

`kernel/infinity2m/mhal` holds the part of `mhal.ko` for which the SDK has no
source: `cmdq` (command queue service), `imi_heap`, `divp`, `ge` and `init`
(order of the sub-inits, module version, parameters). `kernel/disp`,
`kernel/panel` and `kernel/rgn` are the display, panel and region drivers of
the 2020-05 boot release, completed with what the driver of the 2020-03 NVR SDK
has beyond them. Exports (284), parameters, ioctls, `/proc` and sysfs files are
those of the SDK's `mhal.ko`.

`venc/` and `aio/` bring their own `build.kbuild` with `I2M_MHAL_VENC_OBJS` and
`I2M_MHAL_AIO_OBJS`. Once both lists are there, the module is linked from source
alone; until then `obj/infinity2m/mhal.o` is linked in, with every symbol that
has a source made weak. In that state the parameter `drv_codec_module.clk_gating`
is missing.

## Added to the boot release's drivers

- disp: `MHAL_DISP_DeviceSetTimeZoneConfig` works (it was accepted and dropped):
  the point in the frame for the "time zone" interrupts, as periods in
  microseconds or as percentages. Pictures are flipped by SigmaStar's rule: a
  flip in the front porch is refused and counted (`FrontCnt` in `dbgmg`).
  Contrast, brightness (now R, G and B), hue and saturation use the curves of the
  SDK. The colour values are also written to the high bytes of MOPG bank 1.
  sysfs `pq` has the 3x3 matrix and picture groups and prints only the groups
  that were set; new file `turndrv`.
- panel: MIPI DSI channel polarity and packet type (DCS or generic), the clock
  setup for parts without TTL/MIPI output.
- rgn: OSD port 0 and 1 are accepted (the boot release refuses every port, so the
  OSD was never switched on or off), the pipe delay depends on the chip version,
  a window is disabled in SigmaStar's order, the cover of DIVP is accepted, the
  parameters `rgn_module.geGopOsdFlag` and `drv_rgn_os.gGopDmaThd`, three exports.

Kept from the boot release, not in the 2020-03 driver: HDMI and VGA output
(timing tables, DAC trimming, VGA plug interrupt, clocks `hdmi`, `dac`,
`disp432`, `disp216`, sysfs `ptgen`). The SDK's driver knows three clocks, finds
five in the device tree and then sets the clock registers itself.

## How it was checked

- Compiled with SigmaStar's compiler (GCC 8.2.1) and options, before the fixes
  listed under "Bugs of the original"; functions with the same machine code:
  CMDQ 182 of 197, IMI heap 3 of 4, DIVP 144 of 147, GE 392 of 422, init 4 of 4. The others of these parts were run in a CPU emulator next to
  the SDK's: same calls, memory and return values.
- disp: `mhal_disp` 46 of 46, `drv_disp_ctx` 23 of 23, `drv_disp_if` 62 of 66,
  `drv_disp_irq` 10 of 12, `drv_disp_os` 22 of 24, `disp_sysfs` 11 of 18, `hal_disp_irq` 13 of 17,
  `hal_disp_if` 83 of 102 (register offsets in tables left out of the
  comparison), registers and colour (`hal_disp`) 184 of 209. panel: 174 of 177.
  rgn: 132 of 172. The others differ by the HDMI/VGA parts above, five clocks
  for three, one file split into four, and in rgn tables of function pointers
  where the boot release has calls.
- disp, panel and rgn, both whole modules in a CPU emulator with the same calls
  in the same order, comparing register writes, calls out of the module, return
  values, texts and changed memory:

  | part | chains | calls | register writes and outside calls |
  | --- | --- | --- | --- |
  | rgn (OSD, palette, colour key, alpha, stretch, base address, cover) | 3300 | 368837 | 2155203 |
  | disp, random | 500 | 56724 | 230940 |
  | disp, 36 timings on 5 kinds of output | 180 | 3780 | 22680 |
  | disp, window flips against a moving beam | 80 | 6960 flips | |
  | panel, link types of the 2020-03 driver | 1500 | 46500 | 739227 |

  The differences are listed below. Not reached this way: the module and sysfs
  entry points (QEMU covers them), the VGA plug interrupt and the clock calls of
  sysfs. `HalGopSetClkEnable` and `HalGopSetClkDisable` have no caller; called
  directly 3000 times they are the same.
- All 284 exported names, the 148 imports and all global function names of the
  SDK's module are there.
- QEMU, the same tests with the SDK's `mhal.ko` and with this one: loading, GE,
  DIVP, frame buffer, display (windows, pause, hide, 16 windows, colours, VGA and
  HDMI timings). Every register of the display, OSD, GE and DIVP banks gets the
  same values in the same order, except the HDMI/VGA banks (0x1126 to 0x1129) and
  two clock registers (0x1038, 0x53 and 0x54), which are the additions above. GE
  register 0x1e is the interrupt acknowledge; its count depends on timing.
- QEMU, sysfs: all parameter values, `dbgmg`, `turndrv`, `pq` with each of the
  nine groups: same text, same registers.
- QEMU, against SigmaStar's `mi_*` modules on the boot release's display code:
  screenshots of all display, frame buffer and 4, 9 and 16 camera scenes are the
  same byte for byte.

Two results of the DIVP test change from run to run with the SDK's module too
(memory that is not initialised). MIPI DSI and the cover windows of the region
driver were compared in the CPU emulator only, and the hardware's reaction is not
tested: QEMU has no model of them, and nothing in the image uses them.

After the fixes: compared with the state before, with GCC 8.2.1, only the
functions named under "Bugs of the original" and their neighbours in the same file
(inlining, line numbers, offsets) changed; 56 of 71 object files of these parts are
the same. disp was run against that state in the emulator again (500 chains, 17651
calls on handles that exist) and panel (300 chains, 9300 calls): the only register
writes that differ are the spread spectrum of user timings and the generic DSI
packets.

## Differences found in the CPU emulator

Closed:

- `_HalDispIfSetDeviceOutputTiming`: the boot release switched the display PLL
  off and set the display reset for panel and CVBS outputs too, and left it to
  the panel driver to release the reset. The 2020-03 driver does not touch them;
  now they are written for HDMI and VGA only.

Later additions of the boot release, kept:

- `MHAL_DISP_DeviceSetOutputTiming` programs HDMI and VGA timing (the 2020-03
  function is empty), waits 300 ms and sets the DAC pad. For 720p, 1080p,
  1024x768, 1280x1024 and 1440x900 at 50 and 60 Hz the timing generator gets the
  totals, sync and picture positions of the requested mode. A mode given as a
  user timing prints "Not Support Timing" because it has no line in the PLL
  table; its timing generator values are still written.
- `MHAL_DISP_DeviceSetHdmiParam` and `MHAL_DISP_DeviceSetVgaParam` set the colour
  matrix and picture values; the 2020-03 driver answers "not supported". Later
  colour temperature and LCD parameter calls then start from other register
  values. Without these two calls they are the same.
- panel: link types BT656, BT601 and TTL with SPI are known; the 2020-03 driver
  turns them into TTL and refuses the parameters. `u8DeinterMode` is copied;
  nothing reads it.

Without effect:

- `MHAL_RGN_GopSetVideoTimingInfo` before `MHAL_RGN_GopInit`: nothing in the
  2020-03 driver, one register here. The frame buffer driver calls the init first.
- `MHAL_RGN_SetupCmdQ` for the LDC queue: refused by the 2020-03 driver, accepted
  here. The chip has no LDC and no module of the SDK calls it.
- `MHAL_RGN_GopSetColorInverseParam` keeps the values for a function the chip does
  not have; nothing reads them.
- Debug texts: line numbers, the number for "no OSD" (8 for 6), the output format
  in `HalGopUpdateParam`, which is printed before it is set.
- Unused bytes of the frame structure that a flip copies from the stack.

The rule that refuses a window flip in the front porch is the 2020-03 driver's
own: no flip was answered differently, in ten modes, with the interrupt on time,
late, joined with the next one or missing, with and without rotation. A refused
flip was accepted 1 to 2 ms later (with rotation within two frames), and
`mi_disp` tries a refused flip again. Only if the time zone interrupt stops
completely is a flip without rotation refused for good, with the SDK's driver as
well.

`mi_disp` itself asks for the time zone first and keeps a picture back, without a
word, when it is the front porch. Only when the front porch begins between that
question and the flip some microseconds later does `mhal` refuse it; on a recorder
with seven windows at 720p60 that was about once in 20 seconds. `mi_disp` keeps the
refused picture and tries again. "flip task failed, retry later" is a debug trace
now and does not appear in the kernel log by itself.

The modules the firmware shipped before never refuse a flip: their `mhal` has the
boot release's flip, which does not look at the time zone (disassembly: the SDK's
test is in the file, but nothing calls it). They flip in that moment as well.
Their `mi_disp` is the SDK's, and ours makes the same calls in the same order.
In QEMU, with pictures put into 16 windows as fast as they were taken, the
firmware's modules printed nothing; with only `mhal` replaced by the SDK's or by
this one the message came, and `FrontCnt` counted the same number.

## Bugs of the original

"Seen" says where the bug was shown before the fix and gone after it: QEMU (a
test through sysfs, proc or a small module that calls the exports), or the CPU
emulator.

Fixed:

- unloading: `camdriver_exit` left the devices of panel, display and GE in sysfs,
  with files that pointed into memory that was gone, and loading the module again
  stopped the kernel (QEMU: oops). The command queue has a call that gives its
  buffer back to mi_sys, `MHAL_CMDQ_DeinitCmdqMmapInfo`, as on newer chips.
- disp, sysfs `pq`: reading printed up to 4.6 KiB into the 4096-byte page, now it
  stops at the end of the page (QEMU: oops). The parameter file could hold names,
  values and lines of any length, and a file that could not be opened left the
  item list uninitialised; long ones are reported and left out, a file that
  cannot be read changes nothing (QEMU: oops).
- disp, sysfs `clk`: whatever name was given, the first clock was changed, so
  `dac 0 1` switched the picture's clock off (QEMU).
- disp and panel, sysfs `clk clktree`: a clock parent that does not exist was a
  NULL pointer (QEMU: oops).
- disp and panel, sysfs arguments: the last character was cut off even if it was
  no newline, and the byte in front of an empty argument written. More than 200
  blanks overran the panel's list (QEMU: oops).
- disp: a call with a device, layer or window that was destroyed used freed
  memory; rotate, attributes and enable crashed (QEMU: oops). The current device
  pointed to the freed one (QEMU). Such handles are refused with FALSE.
- disp: a layer's table of windows had 17 places and was indexed up to 33. From
  the 23rd window of both layers together other kernel memory was written
  (by reading: 108 bytes in a piece of 128).
- disp: spread spectrum step and span of a user timing came from the stack
  (emulator); 0 now, like all timings of the table.
- `MHAL_CMDQ_GetSysCmdqService`: after a request without a fitting buffer the
  engine stayed in use and the next request crashed with the lock held (QEMU:
  oops); now the next one works.
- cmdq, proc `stat`: engine number not checked (QEMU: oops). `dumpcmd` 100: 1 MiB
  whatever the buffer's size. `CmdqProcInit` removed the wrong entries on error
  (by reading).
- divp, proc `hvsp`: any length went into 256 bytes, missing arguments or values
  were NULL pointers (QEMU: oops), more than 640 values overran the list, the
  wait for the hardware had no end (QEMU: it ends after about 2 seconds).
  `DivpProcInit` removed the wrong entry on error (by reading).
- `MHAL_DIVP_WaitCmdQFrameDone` without a queue: NULL pointer (QEMU: oops).
  `MHAL_DIVP_CreateInstance` counted the refused 35th channel (by reading).
- `HAL_XC_DIP_CheckCropEnable`: crop registers got old values; fixed separately
  ("start with the crop switched off").
- `MDrv_GE_SetDstColorKey`: halves of the low and high colour mixed up
  (emulator). `mi_gfx` uses it for a destination colour key; a single colour is
  as before, a range now matches the colours asked for.
- `MApi_GFX_GetTAGID`: never filled in the tag (QEMU).
- `MApi_GFX_TextOut` with variable width: read one glyph past the list, no check
  for NULL (by reading; nothing in the image calls it).
- panel, `HalPnlSetMipiDsiShortPacket`: generic packets are sent as 0x23 with one
  parameter and 0x13 without (emulator; no panel was tried).
- panel, `__HalPnlIfSetMipiDsiPacket`: the length byte of a command and the
  value of a delay were not compared with the size of the list, so a wrong list
  sent the kernel memory behind it to the panel, and the program got no error
  (QEMU, register trace). The list now ends at the command that does not fit;
  nothing of that one is sent. The clocks and the timing are still set up in
  full, and `MI_PANEL_SetMipiDsiConfig` returns an error. Correct lists, with or
  without the end mark, give the same register writes as before.

Kept, because nothing goes wrong in this system:

- Division by zero for a user timing with frame rate 0: the processor's divide
  gives 0 and all periods are 0; no crash, no message.
- `free_irq` before the interrupt is masked: the line is not shared. The layer's
  memory is cleared with the size of another structure, which is smaller; it is
  cleared in full when it is used again.
- panel, `DrvPnlIfCreateInstance`: the wrong pointer goes to an init query that
  does not use it; a failed clock setup stays hidden, as callers do not expect it.
- GE, `_GE_Reg_Backup` (0x5a, 0x5b): the driver does not use these registers.
  `MDrv_GE_Exit` gets a wrong pointer that is not used. `MApi_GE_Exit` leaves its
  instance pointer; it has no caller.
- `_DrvGeModuleInit` adds the device only if the class exists.
- `MHAL_DIVP_DestroyInstance` without a free function: the address it would free
  is never set.
- rgn: `RgnSysfsInit` is never called, so `/proc/mrgn` does not exist;
  `gGopDmaThd` is not read.
- A reader of proc or sysfs at the very moment a channel or window is destroyed
  may still use it; closing this needs a lock around all calls.

Kept, because a program may rely on it or the picture would change:

- `Ioctl_GFX_TLB` returns success and failure the wrong way round,
  `Ioctl_GFX_MISC` returns 1 for exit, a second `MHAL_DIVP_Init` fails.
- `GFX_ConvertRGB2PCFmt` and `GFX_ConvertRGB2DBFmt` take the blue of RGBA5551 from
  green; `MApi_GFX_RectFrame` ignores the line format and is one pixel too long on
  two sides; `MApi_GFX_SetTLBMode` clears too little;
  `MApi_GFX_EnableAlphaBlending_U02` maps a coefficient twice; the gap of
  `TextOutEx` uses the wrong field.
- `HAL_XC_DIP_SetScaling` takes the horizontal ratio for the vertical one when
  only the width is scaled: that scaler is switched off.
- The GE clock is never switched off; `turndrv` has no effect;
  `HAL_XC_DIP_Clk_On` prints a name as a number.

### Text written to a proc or sysfs file

Every file below `/proc` and `/sys` that this module makes was gone through,
with the writable module parameters. All of them need root. "Stops" means that
the kernel stopped, with SigmaStar's module and with this one before the change.
`mdisp` and `mpnl` are folders in `/sys/class/mstar`.

| File | Text | Before | Now |
|---|---|---|---|
| `mdisp/pq` | file with a name or value of 64 bytes or more | stops: written behind the buffers | reported and left out |
| | a file that cannot be read | stops | nothing changes |
| | reading it | up to 4.6 KiB written into the page | cut at the end of the page |
| `mdisp/clk` | `<name> <on> <rate>` | the first clock was changed, whatever the name | the clock with that name; an unknown name is refused |
| `mdisp/clk`, `mpnl/clk` | `clktree` with the number of a parent that does not exist | stops | reported, the clock stays |
| all in `mdisp` and `mpnl` | no line end, or an empty word at the end | the last character was lost, or the byte before the text written | taken as it is |
| all in `mpnl` | more than 200 words | stops | the first 200 count |
| `/proc/cmdq/stat` | an engine that does not exist | stops | refused |
| `/proc/cmdq/dumpcmd` | `100`, then reading | 1 MiB, whatever the size of the buffer | the buffer, or nothing without one |
| `/proc/divp/hvsp` | 256 characters or more | written behind the buffer | refused |
| | only one word | stops | shows the usage |
| | file with more than 640 values | written behind the table | the first 640 count |
| `/proc/mrgn/dbglv` | any | no end behind the text, digits that lay there counted | ends there |
| all in `/proc/cmdq`, `/proc/divp`, `/proc/jpe`, `/proc/mrgn` | first byte is zero | returned 0, so the shell wrote it for ever, with a message each time | returns the length |

`/proc/mrgn` is not made today; for the test its init function was called.

Right already: the length and the end of the text in the other files of cmdq,
divp and jpe (11 characters); the numbers for `/proc/divp/chan_info`,
`/proc/cmdq/dumpcmd` and `/proc/jpe/*`, which are compared with the range or
with the list; `mdisp/dbgmg`, `mdisp/ptgen`, `mpnl/dbgmg` and all values in a pq
file, which are masks or fields of a fixed register; `/sys/jpeg/jpe_clock`,
which only takes one of the clock's own parents. GE and audio have no such files.
What reads print fits: at most 2 KiB for the sysfs files other than `pq`, the
rest are seq files.

Kept: `/proc/cmdq/irqevt`, `mdisp/ptgen`, the clocks and the filter table write
registers, that is their purpose. A number of more than 10 characters is written
in two parts by the shell, and the second one counts. `/proc/mrgn/dbglv` keeps
only on or off.

Test: 18 texts (blanks, letters and digits up to 70000 bytes, 2000 words, zero
byte, format characters, negative and too large numbers, with and without line
end) into every file and parameter, each read afterwards, in QEMU; right commands
give the same result before and after.

The same for the two HDMI modules, `open_hdmitx.ko` (SigmaStar's source, files in
`/sys/class/mstar/mhdmitx`) and `open_hdmi.ko` (`/sys/kernel/open_hdmi`):

| File | Text | Before | Now |
|---|---|---|---|
| all in `mhdmitx` | more than 100 words | stops | the first 100 count, with a message |
| | no line end, or an empty word at the end | the last character was lost, or the byte before the text written | taken as it is |
| `ptgen` | `<on> <width>` | each number was written with 4 bytes into a variable of one; `256 1` was "off" | only the variable itself; everything but 0 is "on" |
| `clk` | `<name> <on> <rate>` with an unknown name | the hdmi clock was changed | `EINVAL`, nothing changes |
| | the same with a right name, or `clktree` | the on/off number was written with 4 bytes into a variable of one | only the variable itself |
| | `clktree` with the number of a parent that does not exist | stops | reported, the clock keeps its parent |

`open_hdmi/output` and `audio` were right already and are untouched: the text is
compared in full with the names in the list, anything else gets `EINVAL`; `hpd`
and `edid` can only be read, and all four fit into the page.

Test in QEMU: each row before and after; 18 wrong texts into every file; all
timings and audio rates, wrong names, and the right commands of `mhdmitx` with
the same results before and after.

## Modes without a line in the PLL table

1024x768, 1280x1024 and 1440x900 at 50 Hz reach the driver as user timings. The
PLL registers are not written then: the output runs with the clock of the last
mode that has a line, or the boot loader's, but with the totals of the new mode.

| mode | totals | clock needed | after 1080p60 (148.5 MHz) | after the same size at 60 Hz |
| --- | --- | --- | --- | --- |
| 1024x768 | 1264 x 797 | 50.37 MHz | 147.4 Hz | 64.5 Hz |
| 1280x1024 | 1696 x 1057 | 89.63 MHz | 82.8 Hz | 60.2 Hz |
| 1440x900 | 1872 x 929 | 86.95 MHz | 85.4 Hz | 61.4 Hz |

The 24-bit value in the display PLL's registers 0x10 and 0x11 is

    27 MHz * 2^23 * 2 / (pixel clock * divider)

with the divider in DAC register 0x37 (1, 2 or 4) and another half if DAC register
0x33 is 1. It gives all lines of the table to within one unit, except 2160p30,
which has the value for 148.5 MHz and another HDMI divider (0x1D). By the formula the missing values are 0x268E96
(1280x1024) and 0x27BEB6 (1440x900), both with divider 2 and well inside the
range the table uses. 1024x768 gives 0x449C9A with divider 2, above the largest
value of the table (0x400000), or 0x224E4D with divider 4. Not known: which of the
two the PLL locks to, HDMI register 0x1D for 50 MHz (0x12 or 0x13), and register
0x1A, which follows no formula found. Nothing was added; it needs a monitor.

## Newer SigmaStar versions

The source follows the SDK of 2020-03. It was compared function by function with
the `mhal.ko` of the SDK of 2020-12 and with the one of SigmaStar's modules of
2022/2023. The last one is not simply the newest state: command queue, DIVP,
panel and parts of the regions in it are a branch older than 2020-03. So each
difference was judged for itself. What was there before keeps its numbers,
structures and results; everything new is beside it.

### Taken

| part | what | from |
| --- | --- | --- |
| GE | colour key modes 4 and 5 (colour and alpha together), "off" clears both enable bits | 2020-12 |
| | `MApi_GFX_SetAlphaThr_ARGB1555`, `MApi_GFX_SetScallingCoeff`, `MApi_GFX_SetNearestMode`; RGBA8888 and BGRA8888 buffers | 2022/2023 |
| display | 2560x1440 at 30 Hz; it and 3840x2160 run at half the horizontal timing | 2022/2023 |
| | colour matrix, several sets and sharpness of the PQ text file | both |
| | `MHAL_DISP_DeviceSetPqConfig`, `DeviceSetConfig`, `*GetHwCount`, `GetDevIrqById`, sysfs `dispconfig` | 2022/2023 |
| | VGA gain as a signed trim of the DAC | 2022/2023 |
| | flip of a turned window refused at once instead of waiting; line buffer starts | 2022/2023 |
| | no layer reset under a boot logo, if one is declared; internal interrupt requested once | 2022/2023 |
| regions | `MHAL_RGN_GopSetOutputFormat`; window size set again after a format change | 2022/2023 |
| panel | pixel clocks 2.66 to 12.5 MHz; DSI start commands in low power mode; TTL pads before the timing | 2020-12 |

### 2560x1440 and 3840x2160

The display pipe is 1920 pixels wide, the HDMI side doubles the pixels. Layers,
windows and the OSD of these two modes must be **half as wide** as the mode:
1280x1440 and 1920x2160.

The totals of a mode come from the panel settings that `mi_sys` was given. Older
sets have no 2560x1440 at 30 Hz, then `mhal` uses its own numbers: 3300 x 1500 at
148.5 MHz, as the settings that come with the modules of 2022/2023.

### Different from SigmaStar's newer code on purpose

- Destination colour key, modes 0 to 3: the sense was turned round in 2020-12.
  Programs rely on the old one. Modes 4 and 5 are as in 2020-12.
- ARGB1555 alpha and threshold are not set to 2 when the GE starts: pictures of
  programs that never set them would change.
- Brightness, contrast, saturation and hue keep the end points of their curves
  (contrast 160 at 50 and 200 at 100; 2022/2023 has 192 and 255), and no colour
  correction matrix is written at the start. Both change the picture. It cannot
  be told whether these numbers are SigmaStar's or the board maker's.
- The gap of 4 units between columns of windows is used up to five columns; with
  more the last one would run over the line buffer.
- PQ text file: an unknown `pq_id` is refused (theirs writes behind its table),
  the hue starts at its own lowest value, one type does not wipe the others.
- The trim of the VGA DAC starts from the value of the chip, theirs from 0.
- The PLL divider of small panels is worked out from 10 kHz steps.

### Not taken

| what | why |
| --- | --- |
| software double buffer for turned windows (2020-12) | dropped again by SigmaStar in 2022/2023 |
| command queue of 2022/2023 | older: no crash record, no choice of the interrupt, other timeout base; no change from 2020-03 to 2020-12 |
| DIVP of 2022/2023 | older: wants width and stride in steps of 16 where ours rounds up, no input source check, no channel and frame number for the hardware |
| GE: pixel packing of 2022/2023 | formats 16, 17 and 31 are missing or wrong there; no trapezoid smoothing |
| panel: one instance, no channel polarity, no packet type | older |
| panel test files in sysfs, FPGA panel, ini files | test code |
| VGA plug interrupt | no board uses it, nothing calls it |
| cover registers of the second display | the functions only report that there is no cover |
| attribute, crop, flip or rotation of a port that was destroyed or has no layer | theirs writes registers or stops the kernel, ours returns an error |
| IMI heap, frame, start | same behaviour in all three |

1024x768, 1280x1024 and 1440x900 at 50 Hz have no PLL line in any of the three.

### How it was checked

Every taken part ran in the CPU emulator next to the newer module with the same
input: key modes, scale factors, formats, timings, PQ files, flips in all zones,
window layouts, format changes, LPLL table. About 750 functions that need no
set-up ran with 24 random arguments each, and 120 random sequences of 90 display
calls compared the registers after each call. What is left are the differences
above. Not proven without hardware: TTL and DSI panels, the low pixel clocks, and
the picture of 2560x1440 and 3840x2160.
