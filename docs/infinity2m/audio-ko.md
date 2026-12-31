# infinity2m: audio input and output kernel modules (mi_ai, mi_ao)

`open_mi_ai.ko` and `open_mi_ao.ko` are built from C source that does what
`mi_ai.ko` and `mi_ao.ko` of the i2m NVR SDK (2020-03) do. No SigmaStar object
is linked into them any more.

| Folder | Content |
|---|---|
| `kernel/infinity2m/mi_ai` | `ai_ioctl.c` (35 ioctls), `ai_api.c` (kernel API, 48 exports), `mi_ai_impl.c` (devices, DMA and temporary buffers, polling, output tasks, `/proc`) |
| `kernel/infinity2m/mi_ao` | `ao_ioctl.c` (34 ioctls), `ao_api.c` (34 exports), `mi_ao_impl.c` |
| `kernel/infinity2m/mi_aio/include` | private headers of both |

AI has 6 devices: 0 analog microphone, 1 digital microphone, 2 I2S in, 3 line
in, 4 analog microphone + I2S in, 5 digital microphone + I2S in. AO has 4:
0 line out, 1 I2S out, 2 HDMI, 3 HDMI + line out.

**The 92 KB of data in mi_ai** are not filter tables. They are the state of the
devices in two arrays, all zero but for the device and channel numbers:
`_gastAiDevInfoUsr` (kernel API, 6 x 9968 bytes) and `_gastAiDevInfo` (driver,
6 x 5312 bytes). There is no audio algorithm in either module: resampling, voice
processing, encoding, decoding, event detection, beam forming and source
localisation are in the user libraries. The kernel API functions for them
answer "Kernel mode not support!!!".

The private debug header has the API message level at 3 and the kernel message
level at 4, as in this SDK's modules; the public header has other numbers.

## How it was checked

- **Machine code** before the fixes below, SigmaStar's compiler (GCC 8.2.1) and options:
  - mi_ao: 131 functions, 126 identical, two are the module entry points under
    their second name, 3 proven to do the same (`_MI_AO_SendToChnInputPort`,
    `MI_AO_IMPL_SetChnParam`, `MI_AO_SendFrame`: order of independent
    instructions).
  - mi_ai: 152 functions, 148 identical, two entry points as above,
    `_MI_AI_EnqueueAsyncOutputTask` has the same 2140 instructions with four
    stack variables in other places, `MI_AI_Enable` has the same blocks in
    another order.
  - Every string, table and initial value was compared: no difference.
- **Interface**: the same exports, module parameters and imported symbols, with
  both compilers.
- **QEMU**, release compiler, SigmaStar's modules and these ones, same test
  program: every AI and AO device with several formats through the user
  libraries, `/proc` output and commands, playing frames, loading and unloading
  three times, and about 9300 ioctls with random arguments. Same return
  values, same data, same kernel messages; only the run times in `/proc` and
  the play position differ from run to run.
- **With the fixes**: the functions that no fix touches still have SigmaStar's
  machine code, except five small ones of the module frame (`module_init`,
  `module_exit`, the debug filters) where the variables lie elsewhere. The same
  QEMU tests give the same results; the only other answer is the error for a
  wrong echo channel. Playing, and recording a known signal through the
  processing libraries, give the same sound data and the same register writes.
- **Not checked**: nothing was run on a recorder.

## Bugs of SigmaStar's modules

"QEMU" = seen with SigmaStar's own module and gone with this one, same test; "read" = found and checked by reading the source.

### Fixed

| File | Function | What happened | Now | Evidence |
|---|---|---|---|---|
| `mi_ai/ai_ioctl.c` | `mi_ai_process_init`, `MI_AI_IOCTL_Init` | every open of `/dev/mi_ai`, and the init ioctl, cleared the state of all devices. When another program was recording, the running timers lost their function: jump to address 0, kernel panic | see "Several programs" | QEMU |
| `mi_ao/ao_ioctl.c` | `mi_ao_process_init`, `MI_AO_IOCTL_Init` | the same for `/dev/mi_ao`: the playing program got "not enabled", its buffers were lost | the same | QEMU |
| `mi_ai/ai_ioctl.c`, `mi_ao/ao_ioctl.c` | `mi_ai_process_exit`, `mi_ao_process_exit`, the deinit ioctls | any program that closed the device switched it off for all others | the same | read; the open alone already broke the other program |
| `mi_ao/mi_ao_impl.c` | `MI_AO_IMPL_SendFrame` | the length given by the program was not checked against the temporary buffer (64 KB or more): kernel memory overwritten | "illegal parameter" | QEMU |
| `mi_ao/ao_ioctl.c` | `MI_AO_IOCTL_SendFrame` | a kernel address as the frame was read as it came: oops, or kernel memory as sound | "illegal parameter" for programs | QEMU |
| `mi_ao/mi_ao_impl.c` | `MI_AO_IMPL_SendFrame` | device and channel used before they were checked | checked first | read |
| `mi_ao/mi_ao_impl.c` | `MI_AO_IMPL_SendFrame` | starting the output was tried again without end and without a pause, with the lock held | "busy", the next frames try again | read; no way found to make the start fail |
| `mi_ao/mi_ao_impl.c` | `MI_AO_IMPL_UpdateQueueStatus` | device and channel not checked: write outside the array, oops | the usual errors | QEMU |
| `mi_ai/mi_ai_impl.c` | `MI_AI_IMPL_SetExtAecChn`, `MI_AI_IMPL_MuteChn` | the same with device, channel and echo channel | the usual errors | QEMU |
| `mi_ai/mi_ai_impl.c` | `MI_AI_IMPL_SetPubAttr` | an echo channel stayed set when the device got fewer channels: `BUG_ON` in the polling thread | dropped when the channel is gone | QEMU |
| `mi_ao/ao_ioctl.c` | `MI_AO_IOCTL_GetVolume`, `MI_AO_IOCTL_GetMute` | on an error an unset stack value (part of a kernel address) went to the program | 0 | QEMU |
| `mi_ai/mi_ai_impl.c` | `_MI_AI_IMPL_DeinitTimer` | the timers set themselves again; one that was running on the other CPU survived the disable | a flag and a lock | read |
| `mi_ai/mi_ai_impl.c` | `MI_AI_IMPL_Disable` | the buffers were freed before the timers were stopped and the device was unregistered | freed last | read |
| `mi_ai/ai_api.c` | `MI_AI_GetFrame` | kernel API: a waiting time below -1 released a lock that was not taken | returns at once | read |
| `mi_ai/mi_ai_impl.c`, `mi_ao/mi_ao_impl.c` | the dump commands in `/proc` | a path of about 230 characters or more ran over the kernel stack | "Path is too long." | QEMU |
| `mi_ai/mi_ai_impl.c` | `dump` in `/proc` | oops or `BUG_ON` with a channel enabled after the dump had started, after a file that could not be opened, or when channels changed before "off"; files closed while they were written | files closed as they were opened, under a lock; a later channel is not dumped | QEMU: the late channel and the failed open; read: the rest |
| `mi_ai/mi_ai_impl.c` | `dump_mhal_chn` in `/proc` | its files were never closed; it went on into the next enable of the device | closed by "off" and by disable | QEMU |

**Several programs.** Both modules count who has the device open. The first one
sets the module up, the last one that closes switches everything off, as before.
A close in between switches off only what this program had switched on; a device
goes with all its channels, also those of others. The settings of a device
(volume, mute) stay until the last program has closed. The init ioctl
does nothing while others use the module; the deinit ioctl then releases the
caller's part. Devices switched on through the kernel API belong to the
kernel; no program's close touches them. The modules count themselves:
`.minor = MI_DEVICE_EVERY_CLIENT` asks mi_common to report every open and close.

### Kept

| Function | What happens | Why it stays |
|---|---|---|
| `MI_AO_IMPL_SendFrame` | a write error other than "full" is only logged, the caller gets success | it happens when the output runs empty at that moment; one frame is lost and the next one starts again. An error would be new for a program that does nothing wrong |
| `MI_AI_IMPL_SetVqeVolume` | in stereo the gain is stored at channel n, `MI_AI_IMPL_SetChnParam` stores it at 2n: the values read back do not match | the sound is right; programs may rely on what they read |
| `MI_AI_GetFrame` | kernel API: never waits, and every failure becomes "no buffer" | timing and error codes of a call no module uses |

### Harmless or unlikely, kept as they are

- `_MI_AI_Init` goes on after `MHAL_AUDIO_Init` failed; only the result of the
  last step is returned.
- `_MI_AI_IMPL_FreeDmaBuffer` leaves the freed addresses in place.
- `MI_AI_IMPL_Disable`: a later step overwrites the error of an earlier one.
  `MI_AI_IMPL_Enable` answers "busy" for every failure.
- `_MI_AI_EnqueueAsyncOutputTask` uses the task before its NULL check. Without a
  temporary buffer the task is dropped.
- `_MI_AI_DeinterleaveData`: a bit width other than 16 or 24 divides by zero;
  the path for not interleaved data would write 8 channels into a smaller
  buffer on devices 4 and 5. `MI_AI_SetPubAttr` keeps the first out, the
  second is never used.
- `_MI_AO_SendToChnInputPort` (kernel API) tries again only once, for the whole
  frame, and ignores the waiting time.
- `MI_AO_EnableChn` (kernel API) hides the real error behind "no memory".
- Both kernel APIs stop the kernel (`BUG_ON`) on a wrong device or channel.
- The dump commands in `/proc` open any path given to them (root only); the one
  of mi_ao ignores a frame count that is not a number.
- Messages: arguments missing for `Dev%d` in `MI_AI_IMPL_Enable`,
  `MI_AI_IMPL_Disable`, `_MI_AI_IMPL_FreeDmaBuffer` and `MI_AO_IMPL_Enable`;
  "AI dev num" in `_MI_AO_GetDevNumOfChip`; wrong function names in the AO
  hardware setup; "0~180" in `MI_AI_IMPL_SetBfDoa`, which takes -180 to 180;
  "Line in [0, 9]", where the limit is 7; broken formats in the gain control
  table.

## Later releases

Both modules exist in two later releases (2020-05 and 2020-12). Nothing of them
was taken over.

- 2020-05: mi_ai has the same functions and sizes. mi_ao counts its users and
  sets itself up only for the first; `MI_AO_SetVolume`, `MI_AO_GetVolume` and
  `MI_AO_SetChnParam` no longer ask for an enabled device.
- 2020-12: locks are created by functions of their own (`_MI_AI_InitLock`,
  `_MI_AO_InitLock`), about 50 functions of mi_ai and 33 of mi_ao have another
  size, `MI_AO_IMPL_SendFrame` among them.
