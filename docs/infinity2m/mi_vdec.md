# mi_vdec (infinity2m)

`open_mi_vdec.ko`, the video decoder module (H.264, H.265), is built from
`kernel/infinity2m/mi_vdec`. It does what the module of the 2020-03 NVR SDK
does: the same ioctls, structures, parameters, register accesses, messages and
`/proc/mi_modules/mi_vdec` files. It exports nothing.

| Files | What |
|---|---|
| `vdec_ioctl.c` | device, ioctls |
| `mi_vdec_impl.c` | channels, stream ring buffer, time stamps, tasks for mi_sys, error handling, scaling through mi_divp, `/proc` commands, dumps |
| `vpuapi/`, `vdi/`, `debug/` | driver of the decoder core, a Chips&Media WAVE511: firmware loading, the mailbox, frame buffers, interrupts, registers |

The core's firmware stays a binary, `/lib/firmware/chagall-normal.bin`, or
`/lib/firmware/chagall-latency.bin` with `bDisableLowLatency`.

There is no JPEG decoder in the SDK's module: `MI_VDEC_CreateChn` refuses JPEG
(`0xA0082003`). Only the names of dump files and a `/proc` text know the type.

## Licence

`vpuapi/`, `vdi/`, `debug/` and the headers with that notice derive from the
Chips&Media VPU API, published for this core by StarFive (`soft_3rdpart`,
`wave511/code`) under "LGPL-2.1 OR BSD-3-Clause, Copyright (c) 2019,
Chips&Media". Some functions of `mi_vdec_impl.c` follow the sample decoder of
the same package; its head names them and has the same notice.

## What is OpenIPC's own

- 32 channels always. The SDK's module gives 4 when the chip's efuse UUID is
  set, and every SSR621Q has one set.
- `print_level` (0): the `[WRN]` lines about each channel's life are off; the
  SDK's module prints them always.
- The firmware paths above, instead of `/config/vdec_fw/*/chagall.bin`, and
  no call of `/config/riu_r`, a tool that is not in the firmware.

## How it was checked

- Compiled with SigmaStar's compiler (GCC 8.2.1) and options, 331 of the 346
  functions compared give the same machine code as the SDK's module. All 26
  groups of data objects (tables, constants, start values) have the same
  content, and so have the names, sizes of variables, imports and texts.
- The other 15 differ in registers, the order of independent instructions or
  the place of blocks. A symbolic comparison of the two machine codes shows
  that they do the same on every path, for any input and any number of loop
  turns: the same calls with the same arguments, the same memory writes
  between them, the same register accesses, results and `BUG()`s. These are
  `CreateDecoder`, `CreateChn`, `AllocateDecFrameBuffer`,
  `CheckOutputTaskStatus`, `OnPollingAsyncOutputTaskConfig`, `StartChn`,
  `DeInit`, `UpdateBitStreamBuffer`, `GetPtsFromQueueHead`,
  `EnqueueDIVPScalingTask`, `Interrupt_Handler`, `DebugDetileYUV`,
  `vdi_wait_interrupt`, `_vdi_allocate_MMA_common_alloc` and
  `Wave5VpuDecRegisterFramebuffer`. Every instruction of both versions was
  reached, none is left out. The comparison takes for granted that a called
  function does the same when called the same way, that a channel number that
  passed its check is below 32, and that pointers from outside do not point
  into the function's own stack frame. To see that it can fail, 137 single
  instructions of six of the functions were changed: it found all of them.
- In QEMU, with the release compiler, next to the SDK's module: H.264 and
  H.265 of several sizes, B frames, frame and stream mode, 1, 4 and 16
  channels, stop and start, reset, flush, broken streams, and 4, 9 and 16
  cameras on a screen. The decoded pictures, return values and screenshots are
  the same. With one channel so is every write to the decoder's mailbox and to
  the interrupt and clock registers, in order. With more channels, and in
  stream mode, the order and a few results depend on timing, in the SDK's
  module as well.
- All `/proc` commands were run with an H.264 and an H.265 channel open, right
  and wrong arguments: answers, kernel messages and the dumped streams and
  pictures are the same, also with `print_level=1`. Only measured times and
  rates differ, as between two runs of the SDK's module.
- Not checked: a real chip. QEMU answers for the core's firmware, so its
  timing, frame buffer compression and hang recovery are not covered.

## Bugs of the original, kept

Worth fixing. The first two were tried in QEMU, with the same result in both
modules; the others were read in the code.

- `mi_vdec_impl.c`, `MI_VDEC_IMPL_ResetChn`: cannot work. It accepts only a
  stopped channel, then closes the decoder `StopChn` has closed already:
  `_MI_VDEC_IMPL_CloseDecoder` repeats for ever on "invalid handle", with the
  channel's lock held. On a channel that was never started the kernel crashes
  (NULL pointer). Reached with `MI_VDEC_ResetChn`; use stop and start instead.
- `_MI_VDEC_IMPL_SetDpbBufModeVal`: `BUG()` for an unknown `eDpbBufMode`, which
  nothing checks before: a wrong number in `MI_VDEC_CreateChn` crashes the
  kernel.
- `_MI_VDEC_IMPL_CloseDecoder`: the loop count (`VDEC_CLOSE_LOOP_MAX`) only
  prints an error. When the core does not answer or keeps refusing,
  `MI_VDEC_StopChn` never returns.
- `MI_VDEC_IMPL_StopChn`, `MI_VDEC_IMPL_FlushChn`: wait again and again for the
  channel's tasks, without an end if one stays in mi_sys. `StopChn` also looks
  at `bStart` before it takes the lock: two callers at once both close the
  decoder, the second for ever.
- `vdi.c`, `vdi_wait_bus_busy`, `vdi_wait_vcpu_bus_busy`,
  `vdi_wait_interrupt`: the time limit is not used, a hung core keeps the CPU
  in the loop.
- `_MI_VDEC_IMPL_FreeFrameBuffers`: two static work buffers are shared by all
  channels, but each channel has its own lock. Two streams that change size at
  the same time can free each other's frame buffers.
- `_MI_VDEC_DumpBitstream`, `_MI_VDEC_DumpFrameBuffer`,
  `_MI_VDEC_DumpStreamBuffer`: the path is copied into 128 bytes without a
  limit. Reached by root with a long path in `/proc`.
- `_DIVP_SCALING_ISR_CALLBK_FUNC`: always wakes channel 0, not the channel
  whose picture was scaled, which then waits for the next event.

Harmless in practice:

- `_MI_VDEC_Interrupt_Handler`: with several instances finished at once it
  prints "it must error" and counts and wakes only the highest one's channel
  (seen with 16 channels; the others are found by the next wake-up). When one
  look-up fails, the interrupt's other reasons are dropped.
- `MI_VDEC_IMPL_CreateChn`: the limit is compared with `>`, one channel late;
  the channel number is checked anyway.
- `_MI_VDEC_IMPL_StartChn`: goes on after a failed `OpenDecoder`, but returns
  the error. `MI_VDEC_IMPL_Init` counts as done when `CreateDevice` failed.
- `_MI_VDEC_IMPL_AllocateDecFrameBuffer`: returns success when a frame buffer's
  size is 0. `_MI_VDEC_DoReset` returns "no memory" when a reset fails.
- `_MI_VDEC_IMPL_GetPtsFromQueueHead`: deletes every time stamp before the
  match, and all of them when nothing matches.
- `_MI_VDEC_PrepareSkip`: uses `outputInfo` even when `VPU_DecGetOutputInfo`
  failed.
- `Wave5VpuDecGetRdPtr`: ignores the result of the query. `vdi_clear_memory`:
  ignores the offset for memory that is not mapped. `vdi_free_dma_memory`:
  logs address 0. `ReadRegVCE`, `WriteRegVCE`: always core 0 (there is one).
- Commands in `/proc`: a word that is not a number is taken as the old value,
  for `setprint` as whatever was on the stack.
- `_MI_VDEC_IMPL_DebugWriteFile`: a failed write leaves the file open and the
  address limit at `KERNEL_DS`. The dump by `MapMemToFile` repeats for ever on
  a full disk. Both only while dumping.
- `MI_VDEC_IMPL_GetChnStat`, `MI_VDEC_IMPL_ResetChn`: return a plain 2 for a
  wrong channel number instead of `0xA0082002`.

## The later SDK (ssd20x, December 2020)

For reference, not used here. Its module has the same interface, plus:
parameter `enable_max_slice_number`, a "custom policy" and an error percentage
per channel (`ErrMBPercentThreshold`), a timer against tasks that never end
(`_MI_VDEC_EnqTaskTimeoutMonitor`), and time stamps in the warnings.
