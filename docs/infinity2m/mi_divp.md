# mi_divp (infinity2m)

`open_mi_divp.ko`, the image processing module (scaling, crop, mirror, format
conversion, and scaling from buffer to buffer), is built from
`kernel/infinity2m/mi_divp`. It does what the module of the 2020-03 NVR SDK
does: the same ioctls, export, parameters, `/proc/mi_modules/mi_divp` file and
commands. The driver of the block (`MHAL_DIVP_*`) is in `open_mhal.ko`.

On this chip the driver refuses noise reduction, deinterlacing and rotation
("is not support"); the module offers them and prints an error for every frame.

## How it was checked

- Before the bugs below were fixed: compiled with SigmaStar's compiler (GCC
  8.2.1) and options, 58 of the 65
  functions give the same machine code. The other seven differ in the order of
  blocks and the choice of registers: `_MI_DIVP_EnqueueInputTask`,
  `_MI_DIVP_MultiStepScalingFunc`, `_MI_DIVP_CheckOutputTaskStatus`,
  `_MI_DIVP_OnPreProcessInputTask`, `_MI_DIVP_OnDumpChannelAttr`,
  `MI_IMPL_DIVP_CreateChn`, `MI_IMPL_DIVP_StretchBuf`. These were run in a CPU
  emulator next to the SDK's, with random and with sensible inputs: the same
  calls with the same arguments, the same memory and return values.
- The numbers in all log messages and the 35 data objects are the same; the
  export, the imports and the 5 parameters are the same sets.
- In QEMU: 12 kinds of channel, four frames each, and eight scalings from buffer
  to buffer. Built with GCC 8.2.1, all results and all register writes of the
  block (banks 0x123a to 0x123c) are the same as with the SDK's module. Built
  with the release compiler, the crop registers (0x123a, 0x60 to 0x64) differ,
  and with them the pictures of four of the channels, because of the last bug
  below; the other registers get the same writes. With that bug fixed the
  pictures no longer depend on the compiler.
- With the fixes, the other functions still give the same machine code, and the
  tests in QEMU the same results.

## Bugs of the original

Worth fixing:

- `mi_divp_impl.c`, the channel checks (`MI_IMPL_DIVP_*`): channel 7 passes the
  check, the arrays have 7 entries (0 to 6; 18 now, see the last section). Reached from user space with
  `MI_DIVP_SetChnAttr(7, ...)` and the like: reads and writes the neighbouring
  field as a channel. Negative numbers passed as well. **Fixed**:
  `MI_DIVP_ERR_INVALID_CHNID`.
- `mi_divp_impl.c`, `MI_IMPL_DIVP_CreateChn`, `MI_IMPL_DIVP_StopChn`, `MI_IMPL_DIVP_RefreshChn`,
  `_MI_DIVP_BarrierInputTask`, `_MI_DIVP_OnBindInputPort`: no check of the
  channel number at all: a wild number writes outside the device structure.
  **Fixed**.
- `mi_divp_impl.c`, `_MI_DIVP_ProcessOneChnl`, `_MI_DIVP_StopOneChnl`: the proc
  commands take any channel number up to 255 and use the channel without
  checking that it exists: kernel crash (root only). **Fixed**, also in
  `_MI_DIVP_CheckFrameID`: numbers out of range are refused, and stopping a channel
  that is not running.
- `mi_divp_impl.c`, `_MI_DIVP_CheckOutputTaskStatus`: a task whose channel is
  gone resets the hardware and lowers the count of running tasks, although
  another channel's task may be the one that runs. Kept, because the chip runs
  one task at a time: the task that is asked about is the running one.
- `mi_divp_impl.c`, `_MI_DIVP_OnDumpChannelAttr`, `_MI_DIVP_OnDumpInputPortAttr`,
  `_MI_DIVP_OnDumpOutPortAttr`: reading the files in `/proc` used the memory of a channel
  that another program was destroying. **Fixed**: in QEMU, three programs that open and
  close channels while others read the files stopped the kernel within seconds, and now
  make 11000 rounds in 40 s.
- `mi_divp_impl.c`, `mi_divp_Init`: when mi_sys had no memory for the device, the
  proc commands were given to a device that did not exist: `BUG`. Without the
  memory cache for the channels the module counted as initialized. **Fixed**:
  what was taken is given back. The open cannot report it, so every call of a
  program first tries the initialization again and returns
  `MI_DIVP_ERR_NO_RESOUCE` as long as it fails. `mi_divp_EnqueueSclTask` drops the
  task when the module is not initialized.

Harmless in practice, kept unless marked:

- `_MI_DIVP_EnqueueInputTask`, `_MI_DIVP_CheckOutputTaskStatus` and others use
  the task pointer before they test it for NULL.
- `mi_divp_Isr`: asks for a thread that does not exist when its pointer is
  NULL, which never happens.
- `mi_divp_DeInit`: the semaphores of the channels are taken down a second
  time after `MI_IMPL_DIVP_DestroyChn`; the scaling buffer is freed last.
- `MI_IMPL_DIVP_CreateChn`: allows one channel more than the maximum (no longer
  reached, there is no number for it); an error of
  `mi_sys_SetInputPortBufExtConf` is printed and forgotten.
- `_MI_DIVP_OnBindInputPort`: a source that cannot run in real time is set to
  DRAM, but the bind still fails.
- In `open_mhal.ko`, `MDrv_XC_DIVP_GetCropInfo` / `HAL_XC_DIP_CheckCropEnable`:
  the "crop" switch is set when needed but never cleared, so for a full picture
  it is what the stack held, and that changes with every build of the modules.
  The crop window written then is the full picture. Not tried on a recorder.
  **Fixed**: the switch starts off.

## Newer SigmaStar versions

Compared function by function with SigmaStar's modules of the 2020-12 SDK and of 2022. 2020-12 changed nothing but log
levels; all of this is from 2022.

Taken:

- **17 channels** (0 to 16; 2020-03: 0 to 5). Channel 17 belongs to the module itself, for `MI_DIVP_StretchBuf` and the
  decoder's scaling; it was channel 6. Number 6 is a normal channel now. The device costs 57 kB more while a program uses it.
- **Input widths the block refuses.** open_mhal.ko has had a list of 34 input widths that give an error (1072, 1136,
  1264, 1808 and others, all an odd multiple of 16); mi_divp aligned to 16 and so dropped every frame of a 1072 wide
  picture. Now it takes the next multiple of 16; the picture stays the same, the crop window leaves the extra columns out.
  Input buffers get a stride of a multiple of 32, so there is room. Done for all formats and for `MI_DIVP_StretchBuf`.
- **An odd input height** loses its last line.
- **Software crop in finer steps**: start at 32 columns and 2 lines, end at 16 columns and 2 lines (was 64, 64, 32, 32). Less is
  read from memory. Different here: tiles, compressed and rotated pictures keep the old steps (SigmaStar's computes a wrong
  address for a tile row that does not start at a tile), interlaced pictures use 4 lines, an odd first line stays with the
  hardware crop (SigmaStar's takes the colour from half a line off), and lines above the window alone are skipped too.
- **`MI_DIVP_RefreshChn`** did nothing in 2020-03. It scales the last input frame of the channel again, for instance with a
  new crop window while the source pauses. For this the channel has to keep its last input frame. Different here: a channel
  keeps it only from its first `MI_DIVP_RefreshChn` on, so call it once after `MI_DIVP_CreateChn`; other channels behave
  as before. SigmaStar's scales the kept frame again every second and throws the result away; here the block rests. A kept
  frame is one buffer less for its source (`MI_SYS_SetChnOutputPortDepth`: at least 2). It is given back by the next
  frame, `MI_DIVP_StopChn` and `MI_SYS_UnBindChnPort`. 0x1f for a channel that does not exist.
- **Scaling in several steps** (module parameter `EnMultiStepScaling`, off by default as before) works for
  `MI_DIVP_StretchBuf` too, and a failed step drops the frame instead of a wait of one second. A step that fails or comes
  too late no longer leaves the later tasks waiting. Tasks of mi_vdec are still done in one step: only StretchBuf can start
  the next one.
- `MI_DIVP_StretchBuf` waits up to 2 s for the block (was 100 ms).
- proc command `debug on|off`: prints the addresses, sizes and crop of every job. An unknown word changes nothing
  (SigmaStar's: off).

Not taken:

- Real time input (bound to VPE port 3) is gone in 2022. Kept.
- "No resource for stretch" returns success. Here it is an error, as in 2020-03.
- The buffer for several steps comes from a private heap of the program, which does not exist yet when the module starts.
- Calls of mi_sys with fewer arguments; log levels and line numbers.

Checked in the emulated machine against the module of 2020-03: 12 crop windows give the same pictures, and widths 1072, 1136, 1264
and 1808 and a stretch from 1072 work where the old module drops the frame; 17 channels at a time; refresh after 3 s of pause, with other
channels running and while bound; 1280x720 to 64x36 in several steps. In the older `divp` test the pictures
after the cropped one differ from those of 2020-03: there the emulated block keeps the crop, because open_mhal.ko clears
only one of its two enable bits; here the software crop needs no hardware crop, and they equal the uncropped picture byte for
byte. SigmaStar's own module of 2022 does not run with this
mi_sys; its behaviour is from its machine code. No board has run this.
