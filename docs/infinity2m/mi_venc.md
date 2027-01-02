# Infinity2m: mi_venc from source

`kernel/infinity2m/mi_venc` is the source of `open_mi_venc.ko`, the video
encoder driver of the i2m NVR SDK (2020-03).

## What the chip can encode

Only JPEG. The device table (`_stDevArray`) lists one encoder for this chip,
JPEG on device 1. In `mhal.ko` the entry points of the H.264 (`MHAL_MFE_*`) and
H.265 (`MHAL_MHE_*`) encoders are empty (0x20 to 0x24 bytes each, no register
access), while `MHAL_JPE_*` is a complete driver. The device tree has a JPEG
node only.

The module is common to several chips, and all its H.264 and H.265 paths are
kept as they are in SigmaStar's module.

## How it was checked

SigmaStar's `mi_venc.ko` is the reference. This is about the source as it was rebuilt, before the fixes below.

- Names: same functions, exports (none), imports, module parameters and table of
  80 commands. The licence tag is GPL instead of Proprietary.
- Machine code, SigmaStar's compiler (GCC 8.2.1): 251 of 303 functions are
  identical. Another 36 were shown to be equivalent by a symbolic comparison.
  The other 16 were read side by side and run as below.
- CPU emulator, both compiled modules side by side: random inputs for all
  functions with a body of their own, and more than 5000 scenarios of a whole
  encoder life (create, bind, start, encode, interrupt, dequeue, `/proc` commands,
  stop). The differences that are left come from inputs a caller cannot give
  (a device type outside the table) and from variables SigmaStar's code uses
  without setting them. Error messages at debug level 0 make up most of the code
  that was not reached.
- QEMU, release compiler, both modules: JPEG channels in three sizes, stream and
  parameter calls, 69 of the 80 ioctls called directly with six argument sets in
  three channel states (create, query, stream and most ring pool calls went
  through the user library), 26 `/proc` commands, dumps to files, five unloads and
  loads. 3071 lines of results, the dumped files and the kernel log are the same
  apart from times and interrupt counts, which also change from run to run with
  SigmaStar's module.
- QEMU, encoder registers during the JPEG test: all 53 registers that are written get
  the same values in the same order as with SigmaStar's module.

Not checked: real hardware. H.264 and H.265 encoding ran only in the CPU emulator
with an imitated encoder.

Since then the bugs below are fixed. With SigmaStar's compiler all functions a fix does not
touch are the same as before, apart from the offsets of static data; the QEMU tests give the
same streams and the same 53 registers.

## SigmaStar bugs

"QEMU": the bug was seen with SigmaStar's module and is gone with this one. "CPU emulator":
the same, with both modules' functions in the emulator. "read": found and fixed by reading.

### Fixed

| Function | Problem in SigmaStar's module | Now | Evidence |
|---|---|---|---|
| `MI_VENC_IMPL_Query` | with no packet waiting it also asks the second ring, which is never made: `BUG` in mi_sys, kernel panic. `MI_VENC_Query` on a started channel before the first picture is enough | asks it only when it exists | QEMU |
| `MI_VENC_IMPL_ReleaseStream`, `/proc` command `show_out` | on a channel that is not started the ring is NULL: kernel panic | the reference is taken back; `show_out` prints an error | QEMU |
| `MI_VENC_IMPL_SetMaxStreamCnt` | the command takes 0, and the next start is a kernel panic (the library refuses 0 and 1) | illegal parameter | QEMU |
| ring commands `GetRingPoolInfo`, `GetHeadRecord`, `ReleaseHeadRecord` | the ring handle is a kernel pointer that comes from the program, and nobody checks it: kernel panic, or access to kernel memory | only rings of created channels are taken | QEMU |
| `mi_venc_process_exit` | every close of the device shuts the encoder down for all programs, without the module's lock: the others' channels are gone, their next calls end in a kernel panic | a close takes back the channels made through that file; the last one shuts down | QEMU |
| `_MI_VENC_CreateDevice` | the interrupt is requested before the timer and the device are made; an interrupt left over from a killed program then ends in `BUG` in `mod_timer` | requested last | QEMU, default JPEG model only (see mhal_venc.md) |
| `VENC_IP_ISR` | an interrupt without a picture is worked on: `BUG` for an unknown channel or size, and a status that was never set is used when it cannot be read | without a picture it is cleared and not used; an impossible size drops the picture. Written for every encoder, tested with JPEG, the only one of this chip | QEMU, default JPEG model only (see mhal_venc.md) |
| `_MI_VENC_ProcessTaskDone` | an impossible (negative) size of a picture is a `BUG` | the picture is dropped | QEMU, default JPEG model only (see mhal_venc.md) |
| `_MI_VENC_DestroyDevice` | a picture that still runs is not stopped | stopped before the interrupt is freed | read |
| `_MI_VENC_FreeChnResHandle`, `MI_VENC_IMPL_PutPollData` | another program is inside `_MI_VENC_IMPL_PollFdState` while the last close frees the channel: use after free, kernel panic | `MI_COMMON_PollDetach` waits for it first | QEMU |
| `mi_venc_process_exit`, `MI_VENC_IMPL_StopRecvPic` | a close waits up to a second for each channel whose streams were not given back, and without a limit for a picture that does not end, with the module's lock held: all other programs wait too | the streams are given back first; the wait is one second at most for each close of the file, without the lock | QEMU |
| `mi_venc_process_exit` | a channel that cannot be destroyed loses its owner, or is freed while the encoder still writes to it, and the module can be unloaded | the channel and the module stay; the next close or create of that channel tries again, a create returns "busy" until then | QEMU, recovery of a stuck picture switched off |
| `MI_VENC_IMPL_GetPollData` | the pointer is returned only when newly made; later callers get success and a word of the kernel stack, which `MI_VENC_GetFd` passes on as a pointer | always returned | QEMU |
| `MI_VENC_IMPL_ApplyCustomMap`, `MI_VENC_IMPL_SetAdvCustRcAttr`, `MI_VENC_IMPL_FreeCustMap`, `MI_VENC_IMPL_GetRuntimeRes`, `MI_VENC_IMPL_GetLastHistoStaticInfo` | a channel that was not created is a kernel oops | "does not exist" | QEMU |
| `MI_VENC_IMPL_GetChnDevid` | the channel number is not checked: kernel oops with -1 | invalid channel | QEMU |
| `MI_VENC_IMPL_SetRcParam` | with a fixed quality mode it returns success, and from then on every picture is dropped | not supported, as in `MI_VENC_IMPL_GetRcParam` | QEMU |
| `MI_VENC_IMPL_CreateChn` | H.264 or H.265 on this chip: the device number is used without being set | the existing error "Unsupported dev id" | read |
| `MI_VENC_IMPL_CreateChn` | when the instance cannot be created the channel lock is released twice; when its attributes are refused it stays taken and the channel is left half made | released once, everything taken back | CPU emulator |
| `MI_VENC_IMPL_CreateChn` | no memory for the channel: `BUG` | `MI_ERR_VENC_NOMEM` | read |
| `MI_VENC_IMPL_FreeCustMap`, `MI_VENC_IMPL_DestroyChn` | the first always returns an error, frees only one of two maps and leaves the pointers, so a second call frees it again; the second frees none, and a larger channel made later uses maps that are too small | both maps are freed once, in both places | CPU emulator |
| `MI_VENC_IMPL_ApplyCustomMap` | the address 0 matches a map that was not made | illegal parameter | QEMU |
| `MI_VENC_IMPL_SetJpegParam`, `MI_VENC_IMPL_InsertUserData`, `MI_VENC_IMPL_SetCrop`, `MI_VENC_IMPL_SetRcParam` | the channel lock stays taken in an unsupported rate control mode, without memory, and for an unknown codec | released | CPU emulator for the first, read |
| `VENC_IP_ISR` | the dump path allocates memory that may sleep in the interrupt and does not check it | atomic allocation, checked | read |
| `_MI_VENC_CreateDevice` | clears 0x28 bytes for a structure of 0x18 | the size of the structure | CPU emulator |
| `_MI_VENC_ProcDropIn`, `_MI_VENC_ProcDropOut` | with `get` as the channel, the channel number is used without being set | the error for a wrong number | CPU emulator |
| `/proc` commands `run_sh`, `en_recover` | without a parameter: kernel panic. `run_sh 1` without a script takes "(null)" as the script | the usage; `run_sh 1` without a script is refused | QEMU |
| parameter `frm_lost_win`, `MI_VENC_IMPL_SetFrameLostStrategy` | the table has 32 entries, the parameter takes any number: 33 and more write behind the table, a large one ends in a kernel panic; 0 divides by zero | below 1 counts as 1, above 32 as 32 | QEMU |
| `_MI_VENC_OnDumpChannelAttr`, `_MI_VENC_OnDumpInputPortAttr`, `_MI_VENC_OnDumpOutPortAttr` | reading the files in `/proc` uses a channel that another program destroys at that moment | the lock of the channel is held | QEMU, see mi_divp.md |
| `MI_VENC_IMPL_InsertUserData` | data that cannot be read is taken as it is and reported as success | illegal parameter | read |
| `_MI_VENC_MapMemToFile`, `OpenFile` | a dump whose file does not open leaves the address limit of the kernel set, and one that cannot be written never ends | the limit is restored, an error ends the dump | read |

### Kept

| Function | Problem | Kept, because |
|---|---|---|
| `_MI_VENC_ValidateResolution` | a NULL device is logged and then used | its only caller always has a device |
| `VENC_IP_ISR` | a NULL channel is logged and then used | the interrupt comes only for a channel that encodes |
| `_MI_VENC_CreateDevice` | the low-level device is not destroyed when the alignment or size query fails | the error path of `MI_VENC_IMPL_Init` does it |
| `MI_VENC_IMPL_StartRecvPicEx` | three failures of the ring mode set-up return success without starting | not reachable on this chip |
| `_MI_VENC_SetRoiCfg` | the alignment test refuses only when all four values are wrong | a program may rely on it; no memory is at risk |
| `_MI_VENC_EnqueueInputTask` | an unsupported pixel format is refused for JPEG only; the drop path runs after the output space was reserved | H.264 and H.265 do not run here; the reservation records nothing |
| `_MI_VENC_ConfigVeAttr`, `_MI_VENC_ConfigInstance` | an unsupported pixel format logs "use NV12"; the field just stays 0 | the result is the same |
| `MI_VENC_IMPL_DestroyChn` | the pointers of freed user data stay | the next create clears them, nothing uses them before |
| `MI_VENC_IMPL_SetAdvCustRcAttr` | two different error codes for the same refusal | harmless |
| `_MI_VENC_SetRcParam`, `MI_VENC_IMPL_Init`, `MI_VENC_IMPL_DeInit` | log texts name the wrong action | texts only |
| `/proc` commands with a channel | for a channel that is no number the error text shows an unset number | debug output |
| parameters `reencode_max_cnt`, `discard_max_cnt` | with a number above 255 or below 0 a picture that is too large is encoded again without a limit | only root can set it, no memory is at risk |
| `_MI_VENC_OnDumpDevAttr` | without `show_all` no device line is printed | debug output |
| `_MI_VENC_IMPL_MiSysAlloc` | the pool name is ignored | harmless |
| `MI_VENC_VAT_CheckSum` | empty, so the anti-tamper codes are always zero | changing it changes the stream |

All `/proc` commands were also run with missing, too many, too long and wrong words, without and
with pictures being encoded, and the module's parameters with numbers from -2048 to 2147481600.

Channels are still shared between programs: any program that can open the device can use or
destroy the channels of another one.

## Newer SigmaStar versions

The source above follows SigmaStar's SDK of March 2020. It was compared, function by function, with
the SDK of December 2020 (`mi_venc.ko`, `libmi_venc`) and with SigmaStar's modules of 2022/2023
(`mi_venc.ko`, June 2022; its library was not available). Programs built for the 2020-03 SDK see no
change but one: ioctl numbers, structures, exports and error codes are the same, only
`MI_VENC_ResetChn` now works instead of returning "not supported".

The module of 2022 is not simply a later one. It is built from an older branch, the one
`kernel/infinity6` has, with a few later changes. Most of its differences are things that the
2020-03 module already does better.

### Taken

| What | From | Here |
|---|---|---|
| `MI_VENC_SetSmartDetInfo`, ioctl 80 | 2020-12 | the same number and structure. The JPEG encoder accepts it without effect. For a channel that was not created SigmaStar's oopses, ours says "does not exist" |
| `MI_VENC_ApplyCustomMap`, `MI_VENC_SetRoiCfg` on an encoder with nothing to do | 2020-12 | no wait of up to 100 ms for a picture that is not there. H.264 and H.265 only, so not reachable on this chip |
| `MI_VENC_ResetChn` | 2022 | only returned "not supported". Now it drops the encoded pictures nobody has read. A started channel gives 0xa002201f, as there. Ours also refuses while a program still holds a picture ("busy"), and covers the second ring |
| `MI_VENC_InitDev`, `MI_VENC_DeInitDev`, ioctls 83 and 84 | 2022 | optional, old programs need neither. The first works once and the largest picture size is ignored, as there; creating a channel counts as well. The second ends every channel of the program. SigmaStar's, there and in the later SDKs, also ends those of all other programs; ours refuses with "not permitted" while another program (another process, not just another file handle) made the device or has a channel. Ours ends the state with the program that made it, leaves the device registered and reports errors |
| parameters `VENC_support_HWRING`, `VENC_support_JPEIMI` | 2022 | second names of `support_hw_ring` and `support_jpe_imi`, same defaults |
| clean padding for JPEG | 2022 | a picture whose size is no multiple of 16 was encoded with old memory behind its edge, which coloured the last visible rows. `mi_sys` had to learn to keep the request. Nothing is cleared for sizes without padding or for other consumers |

The module of 2022 has `InitDev` and `DeInitDev` at 74 and 75. These numbers mean
`MI_VENC_SetInputSourceConfig` and `MI_VENC_GetRuntimeRes` in the 2020-03 SDK, and size and direction
do not always tell them apart. 83 and 84 are the numbers of SigmaStar's later SDKs for other chips. A
program with the library of 2022 linked in therefore does not get these two calls.

### Not taken

| What | Why |
|---|---|
| `mi_sys_SetInputPortBufClearConf` for JPEG (2022) | clears the whole buffer for every picture, also without any padding, and goes on after the encoder is unbound |
| JPEG quality set with the next picture (2022) | ours sets it at once and reports errors |
| `/proc` commands `dbg_level`, `dmsg`, `en_cmdq`, `en_irq` (2022) | they store a number that nothing reads |
| `/proc` command `drop_stream` (2022) | is `drop_out` here |
| `_MI_VENC_IMPL_MiSysIsMmuMma` (2022) | for another chip; ours asks `mi_sys` itself |
| dump commands (2022) | copy the path without checking its length |
| ioctls 74 and 75 with the new meaning (2022) | see above |
| two more rate control values between `mi_venc` and `mhal` (2020-12) | H.264 and H.265 only, and both modules would have to change together |
| the library's locks moved out of the structures that are cleared (2020-12) | the same bug is fixed here: only the data is copied, the ioctl takes both sizes |
| shorter functions, missing parameters (2022) | the older branch: no check for channels that do not exist, older interrupt and queue handling |

Checked: the taken functions against SigmaStar's machine code; all others are the same machine code
as before with GCC 8.2.1, apart from addresses; in QEMU every new call with good and bad arguments,
with running channels, a held picture, a killed program, calls from several
threads, and `MI_VENC_DeInitDev` with two programs; the padding by
every byte, four sizes, bound, unbound and bound to another consumer. Not checked: real hardware.
