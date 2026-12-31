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
  check, the arrays have 7 entries (0 to 6). Reached from user space with
  `MI_DIVP_SetChnAttr(7, ...)` and the like: reads and writes the neighbouring
  field as a channel. Negative numbers passed as well. **Fixed**:
  `MI_DIVP_ERR_INVALID_CHNID`.
- `mi_divp_impl.c`, `MI_IMPL_DIVP_CreateChn`, `MI_IMPL_DIVP_StopChn`, `MI_IMPL_DIVP_RefreshChn`,
  `_MI_DIVP_BarrierInputTask`, `_MI_DIVP_OnBindInputPort`: no check of the
  channel number at all: a wild number writes outside the device structure.
  **Fixed**, except `MI_IMPL_DIVP_RefreshChn`: kept, because it does not use the
  channel.
- `mi_divp_impl.c`, `_MI_DIVP_ProcessOneChnl`, `_MI_DIVP_StopOneChnl`: the proc
  commands take any channel number up to 255 and use the channel without
  checking that it exists: kernel crash (root only). **Fixed**, also in
  `_MI_DIVP_CheckFrameID`: numbers from 7 on are refused, and stopping a channel
  that is not running.
- `mi_divp_impl.c`, `_MI_DIVP_CheckOutputTaskStatus`: a task whose channel is
  gone resets the hardware and lowers the count of running tasks, although
  another channel's task may be the one that runs. Kept, because the chip runs
  one task at a time: the task that is asked about is the running one.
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
