# Infinity2m: mi_ipu from source

`kernel/infinity2m/mi_ipu` is the source of `open_mi_ipu.ko`, the kernel part of
the neural unit driver of the i2m NVR SDK (2020-03). It replaces the relinked
object. It loads the firmware's addresses into the unit's RISC-V, keeps up to 64
channels and passes requests to that processor through a mailbox ("CCIF").
The firmware itself is not part of the module.

## The chip has no such unit

- The kernel's device tree has no `sstar,dla` node, which the module looks for,
  and lists no interrupt, clock or memory client for a neural unit.
- On a real SSR621Q every read of the unit's address area gives a bus error.
- In QEMU the module loads and says `request_irq failed`, SigmaStar's as well as
  this one. `MI_IPU_IOCTL_InitFirmware` then gives up after 30 seconds
  (`E_IPU_ERR_INIT_FIRMWARE`). On the real chip it must not be called: its first
  access to the unit is that bus error.

So the module is complete, but of no use here except as a base for other chips.

## How it was checked

SigmaStar's `mi_ipu.ko` is the reference.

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

The source is a faithful rebuild, so all of these are still there. "QEMU": seen
with SigmaStar's module and with this one. "read": found by reading.

### Worth fixing

| Function | Problem | Evidence |
|---|---|---|
| command table | commands 0, 1, 4 and 5 have no function, and mi_common calls the table entry without a check: any program that may open the device gets a kernel oops (jump to NULL) | QEMU |
| `hal_ccif_cpu_init` | without a `sstar,dla` node `of_find_compatible_node` gives NULL, which is not checked. `of_find_device_by_node(NULL)` then returns the first platform device that has no node, not NULL. Its node is NULL, so the interrupt number is 0 and `request_irq` fails. The function returns an error, but `drv_ccif_cpu_init` ignores it, and the module loads without its interrupt. Were there no platform device without a node, it would be a NULL pointer oops | QEMU for the failed interrupt, read |
| `MI_IPU_IMPL_SetMallocRegion`, `MI_IPU_IMPL_SetIpuParameter`, `pack_rpc_msg` | `count` comes from the caller and is not checked against the 8 words: writes outside the command's buffer and over the kernel stack | read |
| `MI_IPU_IMPL_PutChannelId` | the lock stays taken when the channel is not in use; the next get or put waits for ever | QEMU |
| `drv_ccif_tx_send`, `drv_ccif_sync_server` | endless loop when the unit has not taken the last message; `rpc_client_invoke` calls it with a spin lock held | read |
| `_MI_IPU_Shutdown_RISCV_IPU` | endless loop when the unit does not answer | read |
| module exit | the interrupt is not released, so an interrupt after the unload runs freed code; the two register mappings are not released and `MI_IPU_deinit` is never called | read |

### Others

| Function | Problem |
|---|---|
| `hal_ccif_cpu_init` | the interrupt's `dev_id` is the address of a local variable; the references to the node and the device are never given back |
| `mi_ipu_insmod` | the results of `ioremap` are not checked |
| `MI_IPU_IMPL_InitFirmware` | the channel locks are set up only here, and on every call, but the channel commands use them before that as well |
| `MI_IPU_IMPL_CreateChannel`, `MI_IPU_IMPL_DestroyChannel` | the semaphore is freed without being closed; destroying a channel frees it under callers that still wait in `MI_IPU_IMPL_Invoke` |
| `_hal_to_cpu_isr` | the channel number of the answer (0..255) indexes tables of 64 |
| `_MI_IPU_IMPL_OPS` | every error becomes "timeout" (0x400), and a real answer of 0x400 looks the same |
| `drv_ccif_pack_bool` to `drv_ccif_pack_s64` | the token is not written; `drv_ccif_pack_pointer` stores only the low byte of its value. Nobody calls them |
| `drv_ccif_pack_binary`, `drv_ccif_pack_response` | full pieces are marked as pointers, only the last short one as binary or response. Nobody calls them |
| `_sgs_TimeStatistics_Show` | no check for a total time of 0; the decimals are 32 bit values printed as 64 bit, so the upper half is whatever is on the stack |
| `mi_ipu_process_init` | the result of the registration is ignored |
