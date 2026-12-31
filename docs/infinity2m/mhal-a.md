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

- Compiled with SigmaStar's compiler (GCC 8.2.1) and options; functions with the
  same machine code: CMDQ 182 of 197, IMI heap 3 of 4, DIVP 144 of 147, GE 392 of
  422, init 4 of 4. The others of these parts were run in a CPU emulator next to
  the SDK's: same calls, memory and return values.
- disp: `mhal_disp` 46 of 46, `drv_disp_ctx` 23 of 23, `drv_disp_if` 62 of 66,
  `drv_disp_irq` 10 of 12, `drv_disp_os` 22 of 24, `disp_sysfs` 11 of 18, `hal_disp_irq` 13 of 17,
  `hal_disp_if` 83 of 102 (register offsets in tables left out of the
  comparison), registers and colour (`hal_disp`) 184 of 209. panel: 174 of 177.
  rgn: 132 of 172. The rest was compared by reading: the HDMI/VGA parts above,
  five clocks for three, one file split into four, and in rgn tables of function
  pointers where the boot release has calls. It is not run in the CPU emulator.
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
(memory that is not initialised). MIPI DSI, the OSD and cover windows of the
region driver and the hardware's reaction are not tested: QEMU has no model of
them, and nothing in the image uses them.

## Bugs of the original, kept

Worth fixing:

- `drv_disp_os.c`, `DrvDispOsParsingTxt`: names and values of any length go into
  64-byte fields, lines into a 1024-byte buffer; if the file cannot be opened the
  item list is not initialised. Reached by writing to sysfs `pq` (root).
- `disp_sysfs.c`, `DispPqShow`: up to 10 KiB are printed into the 4096-byte sysfs
  page. Setting all groups up to 0x40 and reading `pq` overwrites kernel memory
  (seen in QEMU as an oops with the SDK's module).
- `cmdq/cmdq_proc.c`, `CmdqStatProcWrite`: the engine number is not checked.
- `cmdq/mhal_cmdq.c`, `MHAL_CMDQ_GetSysCmdqService`: goes on with a NULL pointer
  when the init failed.
- `divp/divp_proc.c`, `DivpDumpHvspProcWrite`: copies as many bytes as written
  into a 256-byte buffer, does not limit or check the arguments, waits forever.
- `divp/mhal_dip.c`, `HAL_XC_DIP_CheckCropEnable`: never clears the flag, and the
  caller's structure is not initialised: crop registers get old values.
- `ge/drvGE.c`, `MDrv_GE_SetDstColorKey`: low and high colour are mixed up.
- `ge/drvGE.c`, `_GE_Reg_Backup`: register 0x59 is saved twice, 0x5a/0x5b never.
- `ge/mapiGFX.c`, `Ioctl_GFX_GetInfo`: the tag request returns the address of a
  local variable.
- `ge/apiGFX.c`, `MApi_GFX_TextOut_U02`: reads one entry past the glyph list, no
  check for NULL.
- `hal_pnl.c`, `HalPnlSetMipiDsiShortPacket`: a generic packet with command and
  one parameter is sent as 0x13 (one parameter) instead of 0x23, without
  parameter as 0x03 instead of 0x13.

Others:

- CMDQ: `CmdqProcInit` removes the wrong entries on error; `CmdqDumpAllCmdProcShow`
  uses a fixed 1 MiB.
- DIVP: `MHAL_DIVP_WaitCmdQFrameDone` with a NULL queue; `MHAL_DIVP_CreateInstance`
  leaves its counter raised on error; a second `MHAL_DIVP_Init` fails;
  `MHAL_DIVP_DestroyInstance` without a free function leaks;
  `HAL_XC_DIP_SetScaling` takes the horizontal ratio for the vertical one when
  only the width is scaled; `HAL_XC_DIP_Clk_On` prints a name as a number;
  `DivpProcInit` removes the wrong entry on error.
- GE: the clock is never switched off; `MDrv_GE_Exit` gets the wrong pointer;
  `_DrvGeModuleInit` adds the device only if the class exists, the exit path
  unregisters only in the platform driver's remove; `GFX_ConvertRGB2PCFmt` and
  `GFX_ConvertRGB2DBFmt` take the blue of RGBA5551 from green; `Ioctl_GFX_TLB`
  returns success and failure the wrong way round; `Ioctl_GFX_MISC` returns 1 for
  exit; `MApi_GFX_RectFrame` ignores the line format and is one pixel too long on
  two sides; `MApi_GE_Exit` leaves its instance pointer set; `MApi_GFX_SetTLBMode`
  clears too little; `MApi_GFX_EnableAlphaBlending_U02` maps a coefficient twice;
  the gap of `TextOutEx` uses the wrong field.
- disp: division by zero for a user timing with frame rate 0; `free_irq` before
  the interrupt is masked; `turndrv` has no effect.
- panel: `DrvPnlIfCreateInstance` passes the address of the context pointer
  instead of the context to the init query, and that query's result hides a
  failed clock setup.
- rgn: `RgnSysfsInit` is never called, so `/proc/mrgn` does not exist;
  `gGopDmaThd` is not read by anything.
