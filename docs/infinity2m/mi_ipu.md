# Infinity2m: mi_ipu from source

`kernel/infinity2m/mi_ipu` is the source of `open_mi_ipu.ko`, the kernel part of
the neural unit driver of the i2m NVR SDK (2020-03). It loads the firmware's addresses into the unit's RISC-V, keeps up to 64
channels and passes requests to that processor through a mailbox ("CCIF").
The firmware itself is not part of the module.

## The chip has no such unit

- The kernel's device tree has no `sstar,dla` node, which the module looks for,
  and lists no interrupt, clock or memory client for a neural unit.
- On a real SSR621Q every read of the unit's address area gives a bus error.
- SigmaStar's module loads anyway and says `request_irq failed`. The commands to
  start and stop the firmware then go to the unit's registers: a kernel crash on the
  real chip, for any program that can open the device.
- This module says `no neural unit in the device tree`, drops its register mappings and
  returns an error for these commands at once. Loading and opening touch no register of
  the unit, in neither module.

So the module is complete, but of no use here except as a base for other chips.

## How it was checked

SigmaStar's `mi_ipu.ko` is the reference. This is about the source as it was rebuilt, before the fixes below.

- Names: same functions, imports, module parameters and table of 20 commands (16
  in use); no exports. The licence tag is GPL, as in SigmaStar's.
- Machine code, SigmaStar's compiler (GCC 8.2.1): 97 of 106 functions are
  identical. Another 8 were shown to be equivalent by a symbolic comparison.
  The one left is `MI_IPU_GetTimeStatistic`.
- `MI_IPU_GetTimeStatistic` ran in a CPU emulator next to SigmaStar's with 600
  random statistics tables and failing calls: every call and every printed
  number was the same.
- All other files and functions also ran there with random inputs: no difference.
- QEMU, release compiler, both modules: load, `/proc` files, 13 of the 16
  commands with good and bad arguments, unload and load again. The results and
  the kernel log are the same.

Not checked: anything that needs an answer from the unit (create and destroy a
channel, invoke, the two parameter calls) ran only in the CPU emulator.

## SigmaStar bugs

Only crashes and locks are fixed, since nothing else can be tried. "QEMU": the bug was seen
with SigmaStar's module and is gone with this one. "read": found and fixed by reading; these
paths need a unit that answers.

### Fixed

| Function | Problem in SigmaStar's module | Now | Evidence |
|---|---|---|---|
| `mi_ipu_process_init`, `mi_ipu_process_exit` | every close destroys the registration that all open files share: opening the device twice and closing both is a kernel oops | first open registers, last close unregisters | QEMU |
| `hal_ccif_cpu_init`, `mi_ipu_insmod` | without a `sstar,dla` node it takes the first platform device that has none, gets no interrupt, and nobody looks at the error or at the result of `ioremap`; the interrupt's `dev_id` is the address of a local variable; references are never given back | the module knows whether there is a unit | QEMU |
| `MI_IPU_IMPL_InitFirmware`, `MI_IPU_IMPL_DestroyFirmware` | use the unit's registers in any case | an error without a unit, or for the second when no firmware was started | QEMU |
| create, destroy, invoke, `MI_IPU_IMPL_SetMallocRegion`, `MI_IPU_IMPL_SetIpuParameter` | without a running firmware they wait, up to 10 minutes for each answer, or for ever | "no device" at once | QEMU |
| `MI_IPU_IMPL_PutChannelId` | the lock stays taken when the channel is not in use; the next get or put waits for ever | released | QEMU |
| `MI_IPU_IMPL_InitFirmware` | sets up the channel locks on every call, though the channel commands use them before and during it | set up once at load | read |
| `MI_IPU_IMPL_DeviceLock` | a program that dies with the lock blocks all others for ever; anybody can unlock | released when the holder's file is closed; only the holder unlocks | QEMU |
| `MI_IPU_IMPL_SetMallocRegion`, `MI_IPU_IMPL_SetIpuParameter`, `pack_rpc_msg` | `count` comes from the program and is not checked against the 8 words: writes over the kernel stack, kernel panic | checked | QEMU for the crash, read |
| `_hal_to_cpu_isr`, `drv_ccif_unpack_response`, `_sgs_TimeStatistics_Show` | channel number, length and number of entries from the unit are not checked against the tables; division by a total time of 0 | checked | read |
| `drv_ccif_tx_send`, `drv_ccif_sync_server` | endless loop when the unit has not taken the last message, with a spin lock held; an error would be ignored | 30 seconds with a mutex, then an error | read |
| `_MI_IPU_Shutdown_RISCV_IPU` | endless loop when the unit does not answer | one second, then the reset that follows anyway | read |
| module exit | the interrupt, the register mappings and the locks are not released | released | QEMU without a unit, read |
| `MI_IPU_IMPL_DestroyChannel` | frees the channel under callers that still wait in `MI_IPU_IMPL_Invoke` | a channel takes calls from the end of its creation, and is freed when the last call has ended | read: it needs a running firmware |

### Kept

| Function | Problem | Kept, because |
|---|---|---|
| command table | commands 0, 1, 4 and 5 have no function | the check for that belongs to mi_common, which calls the table |
| `_MI_IPU_IMPL_OPS` | every error becomes "timeout" (0x400), and a real answer of 0x400 looks the same | no crash |
| `drv_ccif_pack_bool` to `drv_ccif_pack_s64`, `drv_ccif_pack_pointer`, `drv_ccif_pack_binary`, `drv_ccif_pack_response` | token not written, only the low byte of the pointer stored, pieces marked with the wrong type | nobody calls them |
| `_sgs_TimeStatistics_Show` | the decimals are 32 bit values printed as 64 bit | debug output |
| `mi_ipu_process_init` | the result of the registration is ignored | without it only the `/proc` file is missing |

## Newer SigmaStar versions

SigmaStar's SDK of December 2020 has the same `mi_ipu` and `libmi_ipu`: all 106 functions of the
module and all 62 of the library are unchanged. SigmaStar's modules of 2022/2023 have no `mi_ipu`.
There was nothing to take.
