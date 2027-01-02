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
| `mi_ai/mi_ai_impl.c`, `mi_ao/mi_ao_impl.c` | `_MI_AI_IMPL_AllocDmaBuffer`, `_MI_AO_IMPL_AllocDmaBuffer`, `_MI_AO_IMPL_AllocTmpBuffer` | a buffer that could not be mapped counted as success when it came from a reserved area of the memory map: the device was enabled without a buffer | always an error; `Enable` gives back what it had | QEMU, with mappings made to fail |
| `mi_ai/ai_api.c` | `MI_AI_ReleaseFrame` | kernel API: a second release of one frame unmapped its memory and gave its buffer back again | "not permitted" | QEMU |
| `mi_ai/ai_api.c` | `MI_AI_SetExtAecChn` | kernel API: device and channel were used before they were checked: oops | "illegal parameter" | QEMU |
| `mi_ai/mi_ai_impl.c`, `mi_ao/mi_ao_impl.c` | the dump commands in `/proc` | a path of about 230 characters or more ran over the kernel stack | "Path is too long." | QEMU |
| `mi_ai/mi_ai_impl.c` | `dump` in `/proc` | oops or `BUG_ON` with a channel enabled after the dump had started, after a file that could not be opened, or when channels changed before "off"; files closed while they were written | files closed as they were opened, under a lock; a later channel is not dumped | QEMU: the late channel and the failed open; read: the rest |
| `mi_ai/mi_ai_impl.c` | `dump_mhal_chn` in `/proc` | its files were never closed; it went on into the next enable of the device | closed by "off" and by disable | QEMU |
| `mi_ao/mi_ao_impl.c` | `MI_AO_IMPL_SendFrame` | sound that could not be read from the program was played as it lay in the buffer | illegal parameter | read |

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
- `MI_AI_IMPL_Disable`: a later step overwrites the error of an earlier one.
  `MI_AI_IMPL_Enable` answers "busy" for every failure.
- `_MI_AI_EnqueueAsyncOutputTask` uses the task before its NULL check. Without a
  temporary buffer the task is dropped.
- `_MI_AI_DeinterleaveData`: a bit width other than 16 or 24 divides by zero;
  the path for not interleaved data would write 8 channels into a smaller
  buffer on devices 4 and 5. `MI_AI_SetPubAttr` keeps the first out, the
  second is never used.
- `MI_AO_EnableChn` (kernel API) hides the real error behind "no memory".
- Both kernel APIs stop the kernel (`BUG_ON`) on a wrong device or channel.
- The dump commands in `/proc` open any path given to them (root only).
- Messages: an argument missing for `Dev%d` in `MI_AO_IMPL_Enable`;
  "AI dev num" in `_MI_AO_GetDevNumOfChip`; wrong function names in the AO
  hardware setup; "0~180" in `MI_AI_IMPL_SetBfDoa`, which takes -180 to 180;
  "Line in [0, 9]", where the limit is 7; broken formats in the gain control
  table.

## Newer SigmaStar versions

Compared function by function with SigmaStar's modules of 2020-05, of the 2020-12 SDK and of 2022, and with `libmi_ai` and
`libmi_ao` of the 2020-12 SDK. The `ioctl` numbers, the structures and the public headers of sound are the same in 2020-03 and
2020-12, so old programs need no special path. Modules and libraries of 2022 are a side branch of an older state: four input
channels, one output channel, no kernel functions, older `/proc` commands. Little of it is newer than 2020-03.

Taken from 2020-12:

- **Locks.** A call that waits no longer keeps the others out. Each device has a lock, each channel three: for switching it
  on and off, for its settings and for its data. `MI_AO_PauseChn`, `MI_AO_SetVolume` or `MI_AI_SetMute` from another thread
  work while `MI_AO_SendFrame` or `MI_AI_GetFrame` waits; they stood still until the end of that wait. In the modules and in
  the libraries. `MI_AI_DisableChn` in the library does not wait for a frame either: the waiting call returns "not enabled".
- **`MI_AO_SendFrame`**: a waiting time of 0 does not wait (2020-03: up to 20 ms, against the header). An endless wait on a
  paused channel returns "no buffer"; it never came back, and `MI_AO_ResumeChn` could not get in either.
  The function of the kernel API waits as long as asked; it tried again only once.
- **`MI_AO_SetVolume`, `MI_AO_GetVolume`, `MI_AO_SetChnParam`** of the kernel API leave it to the module whether the device
  is enabled (from 2020-05).
- **mi_ai** holds its buffers and the hardware while a frame is fetched and copied, and looks whether they are still there
  before each frame. Freed addresses are cleared.
- **mi_ao** tests for an underrun before each write and after a failed one, and starts the hardware again.
- Dumps of the library: `MI_AI_DUMP_CHN_ENABLE` writes what `MI_AI_GetFrame` returns. SigmaStar's library never opens the file,
  this one does.
- `MI_AI_GetFrame` of the kernel API counts only the sound of the microphone in `u32Len`, with any processing switched on.

Taken from 2022:

- `/proc` command `checksize on|off` of mi_ao: prints the bytes of each second.

Different from SigmaStar's here:

- The locks exist before the first call. SigmaStar's are created by the first `SetPubAttr` or `GetPubAttr`, without
  protection against two threads. The libraries do not export `_MI_AI_InitLock` and `_MI_AO_InitLock`.
- **A writer gets its turn in the libraries.** The reader/writer locks of glibc and musl let new readers pass a writer that waits.
  Two threads that send to one channel, or read from one, kept `MI_AO_DisableChn`, `MI_AO_SetPubAttr` and the like out for ever;
  one of the two senders hardly got in either. Each lock has a mutex in front (`mi_aio_rwlock.h`), held only until the lock is
  taken. So these calls wait for the longest call that runs, and calls that come later wait behind them, as with the locks of
  the kernel.
- `MI_AI_SaveFile` takes the locks. It closed the files while `MI_AI_GetFrame` in another thread wrote to them: crash.
- `MI_AI_SetExtAecChn` checks device and channel before it takes their locks; a wrong one is an "illegal parameter".
- A frame is released once: the second `MI_AI_ReleaseFrame` returns "not permitted", it gave the buffer back again and returned
  success. The library remembers one frame per channel, as before: with a second `MI_AI_GetFrame` before the release the first
  buffer stays away until the device is disabled. `hBufHandle` and the frame number are written under the lock of the processing.
- Dump files of the library are closed once; changing the processing and then disabling it closed some twice.
- `checksize` has its own mutex, and starts no timer on a device that is being disabled.
- Two threads that send to one channel take turns. In 2020-12 both are let in and mix their buffers.
- With several channels in one frame `MI_AI_GetFrame` keeps the lock of the processing to the end. 2020-12 gives it up after
  the first channel.
- `MI_AI_SetMute` and `MI_AI_GetMute` still check the device and the channel; 2020-12 dropped this.
- A failed write is tried once more (2022: for ever).
- A channel disabled while paused starts again when it is enabled.
- All corrections of the list above stay. 2020-12 protects the buffers of mi_ai in another way (the locks above), which is
  taken too; an impossible waiting time in `MI_AI_GetFrame` still gives back locks that were not taken.

Not taken:

- Counting users to initialize only once (2020-05): the owners of the devices, see above, do this and more.
- Gain without a fade (2020-12): a change of volume jumps. 2020-03 and 2022 fade it over 64 samples a step; kept.
- The tests of channel counts, "I2S In not support AEC" and the message for a channel that already has its processing
  (2022): the tests exist here or in the library; the message alone changes nothing.
- One output channel, four input channels, lost `/proc` commands, buffer names, log levels and texts of 2022.

Checked in the emulated machine: the tests above give SigmaStar's results, with SigmaStar's libraries of 2020-03 and with
these; on a busy host some input frames are lost with both. A test of its own fills the output, pauses it while another thread waits,
sends from two threads, disables while paused, switches `checksize` off together with the device, and enables and
disables the input while two threads read and mute it. A second one sends from two threads, or reads from two, while the channel is
disabled and enabled, releases a frame twice, switches `MI_AI_SaveFile` and `checksize` on and off beside the running calls, and
compares the dump with the frames. Without the corrections above it waits for ever, crashes, or fails. The cases of the list above were repeated. Against 2020-12 by machine
code (GCC 8.2.1): 111 of 118 functions of `libmi_ai` have the same instructions but for jumps and line numbers, the others
differ as described. SigmaStar's newer modules were not run. No board has run this.
