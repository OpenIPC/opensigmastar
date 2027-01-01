# mi_vdec (infinity2m)

`open_mi_vdec.ko`, the video decoder module (H.264, H.265), is built from
`kernel/infinity2m/mi_vdec`. It does what the module of the 2020-03 NVR SDK does:
the same ioctls, structures, parameters, register accesses, messages and
`/proc/mi_modules/mi_vdec` files, apart from the bugs fixed below and from what
was taken from newer SigmaStar versions, in the last section. It exports nothing.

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

The comparisons of the machine code and of `/proc` were made before the bugs
were fixed and newer code was taken. The fixes change 44 functions and add 9.
What was taken from newer versions, and the check after `MI_VDEC_DeInitDev`, then
change 47 and add 15; with GCC 8.2.1 the other 314 are still the same when both
are built with the same structures.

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
  stream mode, the order of the writes depends on timing, in the SDK's module as
  well; the results are the same.
- All `/proc` commands were run with an H.264 and an H.265 channel open, right
  and wrong arguments: answers, kernel messages and the dumped streams and
  pictures are the same, also with `print_level=1`. Only measured times and
  rates differ, as between two runs of the SDK's module.
- Not checked: a real chip. QEMU answers for the core's firmware, so its
  timing and frame buffer compression are not covered, and a hung core only as far
  as the model of it goes.

## Bugs of the original

Fixed. "Tried" means in QEMU, with the module before and after the fix; for a
hung core with a model of it that stops finishing pictures, answering commands
or leaving the bus.

- Close: the device was unregistered, and its memory freed, before the
  interrupt was. (Read in the code.)
- `MI_VDEC_ResetChn` could not work: an endless loop on a stopped channel, a
  crash on one that was never started. Now it succeeds on both and leaves the
  channel stopped, as the encoder's reset does in the later chips' SDKs; start
  it with `MI_VDEC_StartChn`. A running channel is refused with
  `MI_ERR_VDEC_NOT_PERM`, as before. (Tried.)
- `MI_VDEC_CreateChn` with an unknown `eDpbBufMode`: `BUG()`. Now
  `MI_ERR_VDEC_ILLEGAL_PARAM`. (Tried.)
- `MI_VDEC_StopChn`, `MI_VDEC_FlushChn`, `MI_VDEC_StartChn` and the end of the
  program waited for a hung core for ever. Now see below. (Tried.)
- A channel call after `MI_VDEC_DeInitDev`: `MI_VDEC_CreateChn` succeeded and
  `MI_VDEC_StartChn` then crashed the kernel. Now all channel calls return
  `MI_ERR_VDEC_NOT_INIT` until `MI_VDEC_InitDev`. A program that never calls
  either works as before: the device is ready once the module is opened. (Tried.)
- `vdi.c`: the waits for the bus and for an interrupt did not use their time
  limit. (Tried for the bus.)
- Two threads that stop one channel at once: both closed the decoder. (Read;
  twenty tries did not hit the window before the fix either.)
- `VPU_SWReset` wrote to the core without its lock when the instance had a
  command waiting. The table of core buffers and the static work buffers of
  `FreeFrameBuffers` were used by several channels at once. (Read.)
- Cameras that stay black: a task clears its bit in `done_inst` with a plain
  read and write, and what the interrupt sets in between is lost. If those were
  first headers, their channels waited until they were stopped (seen once with
  16 cameras: four black ones). A lock guards the bits now, and a header that
  is not reported in 10 s is asked for. (Tried: with the interrupt forced
  between the read and the write, the SDK's module loses four channels of
  five, this one none.)
- `_MI_VDEC_Interrupt_Handler`: with several instances finished at once only
  the highest one's channel was marked for mi_sys, the others came late; if no
  channel used that instance, all completions were thrown away. (Tried: four
  at once.)
- The one VLC buffer all channels share was freed by the address the core
  reported, whoever had it, and kept by a channel whose picture the core had
  refused. Only the channel that has it frees it now. (Tried: a refused
  picture, another channel's picture in work, a stop, a third channel.)
- After an unanswered question for a header the error of the attempt before
  was taken for its result. (Tried: a stream joined in the middle, then a
  silent core.)
- `VPU_DecOpen` kept the instance when opening failed. (Tried after the fix
  only: forty refused starts, then a good one. Before, the first refused start
  already hung.)
- A decoder instance counted as free too early. `FreeCodecInstance` cleared
  `inUse` first and ran without the core's lock, so a channel that started
  just then could lose its new `CodecInfo`: a null pointer in `VPU_DecOpen`.
  The entry in `au8Inst2ChnMapping` was cleared later still: a `BUG()` in
  `MI_VDEC_IMPL_StartChn`, or the new channel's entry was erased. It takes a
  channel that is closed for want of memory while another one starts; two calls
  of a program wait for each other. Now the entry goes before anybody else can
  get the instance. (Tried: the closing CPU stopped in between, both crashes
  with the SDK's module too, none with this one.)
- After such a close the channel's old instance was still used: closing went on
  with it when the close had come from a missing VLC buffer, and in the
  low-latency mode a picture given back cleared a display flag. (Read.)
- Low-latency mode: a picture held over a stop and start of its channel cleared
  a display flag of the restarted channel when it was given back, because
  `u32FastChnId` went down at the stop and up again at the start. The core
  decoded over a picture still in use, and after that one was given back too,
  the channel stood still: its count of shown pictures was wrong. Each start
  has a number of its own now. (Tried: over a stop, a forced close, destroy
  and create.) Kept: a stop frees the picture memory while a paused window
  still shows it, so the window shows the first new picture after the start.
- `GetCodecInstance` and `VPU_DecOpen` kept the instance when it could not be
  counted or the codec is unknown. (Read; neither happens today.)
- `Wave5VpuDecGetRdPtr` returned an uninitialised pointer when the core did not
  answer, which ended in a `BUG()`. (Read.)
- A finished scaling always woke channel 0. (Read.)
- Dumps: a path of more than about 80 letters wrote over the stack; now up to
  127, and "path too long". (Tried.) On a full disk a picture dump left its file
  open and the thread's address limit at `KERNEL_DS`, and a bitstream dump
  tried the same bytes many times over. (Read; decoding goes on in both.)

With a hung core:

- `MI_VDEC_StopChn` takes up to about 16 s for the first channel and about 1 s
  for each further one, and returns `MI_ERR_VDEC_FAILED`. The channel is
  stopped then and can be destroyed.
- `MI_VDEC_FlushChn` returns `MI_ERR_VDEC_SYS_TIMEOUT` after 15 s.
- `MI_VDEC_StartChn` returns `MI_ERR_VDEC_BUSY` while a picture from before the
  stop is still in work.
- A picture that does not end in 10 s, or a command without an answer: the core
  is started again by itself, see "Newer SigmaStar versions". If it does not
  start, channels fail until a later try works.
- `MI_VDEC_DeInitDev` or the end of the program during such a restart waits for
  it. If one was still due, the core's clocks are switched off for a second, so
  that the next program finds it ready. (Tried: both, and `kill -9`, with the
  restart held at the worst moment and at 18 others.)

Kept:

- `MI_VDEC_IMPL_CreateChn`: the limit is compared with `>`, one channel late.
  Kept, because the channel number is checked anyway.
- `_MI_VDEC_IMPL_StartChn` goes on after a failed `OpenDecoder`, and
  `MI_VDEC_IMPL_Init` counts as done when `CreateDevice` failed. Kept, because
  the caller gets the error.
- `_MI_VDEC_IMPL_AllocateDecFrameBuffer` returns success when a frame buffer's
  size is 0, `_MI_VDEC_DoReset` "no memory" when a reset fails. Kept, because
  the first does not happen and the second is only a wrong word.
- `vdi_clear_memory` ignores the offset for memory that is not mapped,
  `vdi_free_dma_memory` logs address 0, `ReadRegVCE` and `WriteRegVCE` always
  take core 0. Kept, because no caller is hurt.
- Commands in `/proc`: a word that is not a number is taken as the old value,
  for `setprint` as whatever was on the stack. Kept, because only root can
  give them and the value only selects messages.
- `MI_VDEC_IMPL_GetChnStat`, `MI_VDEC_IMPL_ResetChn` return a plain 2 for a
  wrong channel number instead of `0xA0082002`. Kept, because a program may
  look for it.

## Newer SigmaStar versions

Compared function by function with the module of the SDK of 2020-12 and with
SigmaStar's modules of 2022/2023, and libmi_vdec with the libraries of both.
"Tried" means in QEMU, before and after.

Taken from the SDK of 2020-12:

- The custom policy: a channel's own limit for broken macroblocks
  (`ErrMBPercentThreshold`). `MI_VDEC_CreateChn` and `GetChnAttr` grew from 36
  to 40 bytes; both sizes work, a program that uses the old one sees no change.
  (Tried.)
- Parameter `enable_max_slice_number`, 0 as there. (Tried with 1: decodes as
  before; there was no stream with that many slices.)
- The look at a waiting stream every 30 ms. One timer for the device instead of
  one for each channel.
- The sizes and the crop of pictures without low latency. Where the output is
  larger than the picture that module stops with a `BUG()`; here the output
  gets the picture's size, as in 2022. (Tried.)

Taken from the modules of 2022/2023:

- A core that does not answer is started again, and all channels go on with the
  next header in their streams. (Tried: pictures again after about 11 s on
  every channel, also with low latency and twice in a row; before, none until
  the program closed the decoder.) There the thread sleeps 15 s first and a
  core that does not come back is a `BUG()`. Here it does not sleep, and the
  next try is a minute later.
- A new size within a stream: its first picture goes into a buffer of that size.
  It needs the core program of 2022. (Tried.)
- An output port that is bound twice stays on when one bind goes. (Tried.)
- A stream position from the core that makes no sense is corrected, not a
  `BUG()`. (Tried.)
- The times of stream that is still to come are kept when older ones are
  thrown away. (Tried outside the module, with 2020's function next to it.)
- `MI_VDEC_GetChnStat` fills the fields that were always -1, and the error code
  says "out of memory" when the channel stopped for it. (Tried.)
- Both output ports in use: port 0 says which part of the picture is visible.
  (Tried: 320x184 before, 320x180 now.)
- With two thirds of the stream buffer full mi_sys is asked for an output buffer
  whatever the bind's frame rate. It needs
  `mi_sys_SetOutputPortBufForceAlloc`; without it nothing changes. (Tried with
  and without it, no difference to see: mi_sys did not hold the bind back.)
- The decoder's shared and work memory is cleared before use.

Also repaired, in no version of SigmaStar: a flush while the header was read
blocked the channel. (Tried.)

Ours kept, because it is the better one:

- `done_inst`: the interrupt handler of 2022 still has no lock and serves one
  instance for each interrupt, so a completion can be lost as before.
- Stop and flush: theirs wait for a picture without a real limit, and flush
  closes and opens the decoder. Ours have a limit and keep the decoder open.
- Restart without a pause: theirs has a second lock around every start and
  stop, so all channels wait for the slowest.
- `MI_VDEC_ResetChn` is empty there.
- Low latency is gone there, and with it the numbers that keep a held picture
  apart from a new start's.
- libmi_vdec sleeps 30 ms when the stream buffer is full, whatever the caller
  asked for. Ours waits as long as the caller said.

Not taken:

- The output size recomputed to keep the picture's proportions after a change
  of size (2020-12): dropped again in 2022.
- `MI_VDEC_DecRepeatFrame`: a new ioctl in the middle of the numbers, in no
  public header, and it needs an option of the core program that QEMU cannot
  show. It may not be SigmaStar's own.
- The new ioctl numbers and the longer `MI_VDEC_ChnStat_t` of 2022: they
  contradict those of 2020-03, and the new fields have no known names.
- Three pictures in the core's queue instead of one: it needs the program of
  2022 and a real chip to try.
- `period_ms` with its hardware timer, the software UART thread and the write
  protection of the core's memory: aids for debugging, or for another kernel.

### The core program of 2022

It names itself at offset 0x1000, `VDEC30.` and a date. The module looks for
that name, shows it in `/proc/mi_modules/mi_vdec/mi_vdec0`, and uses the command
for a new size only then. If the program refuses the command the module does as
with the older one. Both programs load into the same buffers. QEMU answers in
place of the program and never runs it: how it behaves on a chip is not known.
