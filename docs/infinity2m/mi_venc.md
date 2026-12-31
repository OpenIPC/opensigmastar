# Infinity2m: mi_venc from source

`kernel/infinity2m/mi_venc` is the source of `open_mi_venc.ko`, the video
encoder driver of the i2m NVR SDK (2020-03). It replaces the relinked object.

## What the chip can encode

Only JPEG. The device table (`_stDevArray`) lists one encoder for this chip,
JPEG on device 1. In `mhal.ko` the entry points of the H.264 (`MHAL_MFE_*`) and
H.265 (`MHAL_MHE_*`) encoders are empty (0x20 to 0x24 bytes each, no register
access), while `MHAL_JPE_*` is a complete driver. The device tree has a JPEG
node only.

The module is common to several chips, and all its H.264 and H.265 paths are
kept as they are in SigmaStar's module.

## How it was checked

SigmaStar's `mi_venc.ko` is the reference.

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

## SigmaStar bugs

The source is a faithful rebuild, so all of these are still there. "QEMU": seen
with SigmaStar's module and with this one. "read": found by reading.

### Worth fixing

| Function | Problem | Evidence |
|---|---|---|
| `MI_VENC_IMPL_Query` | with no packet waiting it also asks the second ring pool, whose handle is normally NULL: `BUG` in mi_sys, kernel panic. `MI_VENC_Query` on a created channel before the first picture is enough | QEMU |
| `MI_VENC_IMPL_ApplyCustomMap`, `MI_VENC_IMPL_SetAdvCustRcAttr`, `MI_VENC_IMPL_FreeCustMap`, `MI_VENC_IMPL_GetRuntimeRes`, `MI_VENC_IMPL_GetLastHistoStaticInfo` | the channel pointer is used without a check: a channel that was not created is a kernel oops | QEMU for the first, read |
| `MI_VENC_IMPL_GetChnDevid` | the channel number is not checked against 0..15 before it indexes the table: kernel oops with -1 | QEMU |
| `MI_VENC_IMPL_CreateChn` | H.264 or H.265 on this chip: the result of `_MI_VENC_GetDevIdByCodecType` is ignored and the device number is used without being set | CPU emulator |
| `MI_VENC_IMPL_FreeCustMap` | always returns an error, frees only the first of two maps and leaves the pointers: the second call frees again, the second map is lost | read |
| `_MI_VENC_SetRcParam`, `MI_VENC_IMPL_InsertUserData`, `MI_VENC_IMPL_SetJpegParam`, `MI_VENC_IMPL_SetCrop` | the channel lock stays taken on an unsupported type, a failed allocation, an unsupported rate control mode and a wrong device type | read |
| `MI_VENC_IMPL_CreateChn` | when the instance cannot be created the channel lock is released twice; when its attributes are refused it stays taken and the channel is left half made | read |

### Others

| Function | Problem |
|---|---|
| `MI_VENC_IMPL_CreateChn` | the channel is locked before its pointer is checked |
| `_MI_VENC_ValidateResolution` | a NULL device is logged and then used |
| `_MI_VENC_ConfigVeAttr`, `_MI_VENC_ConfigInstance` | an unsupported pixel format logs "use NV12"; the field just stays 0 |
| `_MI_VENC_SetRcParam` | a failed set is logged as a failed get |
| `MI_VENC_IMPL_StartRecvPicEx` | three failures of the ring mode set-up return success without starting (not reachable on this chip) |
| `_MI_VENC_SetRoiCfg` | the alignment test refuses only when all four values are wrong |
| `MI_VENC_IMPL_SetAdvCustRcAttr` | two different error codes for the same refusal |
| `_MI_VENC_CreateDevice` | clears 0x28 bytes for a structure of 0x18; the low-level device is not destroyed when the alignment or size query fails |
| `MI_VENC_IMPL_Init`, `MI_VENC_IMPL_DeInit` | a failed destroy is logged as a failed create |
| `MI_VENC_IMPL_DestroyChn` | the pointers of freed user data stay; custom maps are not freed |
| `VENC_IP_ISR` | the dump path allocates in the interrupt and does not check the result; a NULL channel is logged and then used |
| `_MI_VENC_EnqueueInputTask` | an unsupported pixel format is refused for JPEG only; the drop path runs after the output space was reserved |
| `_MI_VENC_OnDumpDevAttr` | without `show_all` no device line is printed |
| `_MI_VENC_ProcDropIn`, `_MI_VENC_ProcDropOut` | with `get` as the channel, the channel number is used without being set |
| `_MI_VENC_IMPL_MiSysAlloc` | the pool name is ignored |
| `MI_VENC_IMPL_GetPollData` | the private pointer is returned only when newly made |
| `MI_VENC_VAT_CheckSum` | empty, so the anti-tamper codes are always zero |
