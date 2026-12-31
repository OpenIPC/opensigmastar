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

- **Machine code**, SigmaStar's compiler (GCC 8.2.1) and options:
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
  the play position differ from run to run. The crashes marked "QEMU" below
  happen with both.
- **Not checked**: recorded samples. The emulator has no audio input, so the
  way from the DMA buffer to the output frames (`_MI_AI_EnqueueAsyncOutputTask`)
  rests on the machine code comparison. Nothing was run on a recorder.

## Bugs of SigmaStar's modules

The source keeps them. "QEMU" = seen with SigmaStar's own module.

### Worth fixing

| File | Function | What happens | Evidence |
|---|---|---|---|
| `mi_ai/ai_ioctl.c` | `mi_ai_process_init`, `MI_AI_IOCTL_Init` | every open of `/dev/mi_ai`, and the init ioctl, clears the state of all devices. When another program is recording, the running timers lose their function: jump to address 0, kernel panic | QEMU |
| `mi_ao/ao_ioctl.c` | `mi_ao_process_init`, `MI_AO_IOCTL_Init` | the same for `/dev/mi_ao`: the playing program then gets "not enabled", its buffers are lost. Later releases count the users | QEMU |
| `mi_ai/ai_ioctl.c`, `mi_ao/ao_ioctl.c` | `mi_ai_process_exit`, `mi_ao_process_exit` | any program that closes the device switches it off for all others | read |
| `mi_ao/mi_ao_impl.c` | `MI_AO_IMPL_SendFrame` | the length given by the program is not checked against the temporary buffer (64 KB or more): kernel memory is overwritten | QEMU |
| `mi_ao/mi_ao_impl.c` | `MI_AO_IMPL_SendFrame` | device and channel are used before they are checked | read |
| `mi_ao/mi_ao_impl.c` | `MI_AO_IMPL_SendFrame` | a write error other than "full" is only logged; the caller gets success and the sound is lost | read |
| `mi_ao/mi_ao_impl.c` | `MI_AO_IMPL_SendFrame` | starting the output is tried again without end and without a pause, with the lock held | read |
| `mi_ao/mi_ao_impl.c` | `MI_AO_IMPL_UpdateQueueStatus` | device and channel from the ioctl are not checked: write outside the array, kernel oops | QEMU |
| `mi_ai/mi_ai_impl.c` | `MI_AI_IMPL_SetExtAecChn`, `MI_AI_IMPL_MuteChn` | the same with device, channel and echo channel | QEMU |
| `mi_ao/ao_ioctl.c` | `MI_AO_IOCTL_GetVolume` | on an error an uninitialised stack value (a kernel address) goes to the program | QEMU |
| `mi_ai/mi_ai_impl.c` | `MI_AI_IMPL_Disable` | the DMA and temporary buffers are freed before the timers are stopped and the device is unregistered: a poll in between uses freed memory | read |
| `mi_ai/mi_ai_impl.c` | `MI_AI_IMPL_SetVqeVolume` | in stereo the gain is stored at channel n, `MI_AI_IMPL_SetChnParam` stores it at 2n: the values read back do not match | read |
| `mi_ai/ai_api.c` | `MI_AI_GetFrame` | kernel API: a waiting time below -1 releases a lock that was not taken | read |
| `mi_ai/ai_api.c` | `MI_AI_GetFrame` | kernel API: never waits, and every failure becomes "no buffer" | read |

### Harmless or unlikely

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

## The study build for newer kernels

`KCOMPAT=1` (`kernel/kcompat/`) works on SigmaStar's objects and lists mi_ai and
mi_ao among them. They are gone, so these two have to leave its list.
