# Infinity6E: SigmaStar bugs found in the MI modules

Noted while rebuilding the modules from source, by reading the code; rows that
say "seen" were reproduced in QEMU or in emulation with SigmaStar's own module,
the others were not reproduced. Status is that of our source; SigmaStar's modules have all of them. When severities were assigned, many of the rows
were compared with the source again, but not every one. The rebuild keeps
SigmaStar's behaviour for a correct program; what an unusual program or the wrong
moment could break is fixed in part. One more fixed bug is not in the tables: 128 bytes or more without
a line end, written to `/proc/mi_modules/mi_log_info` (any user can write it),
ran over the kernel stack (`MI_SYS_LOG_IMPL_ProcWrite`). The severity scale is that of `mercury6-vendor-bugs.md`:

- 1-3: crash, hang, memory corruption, wrong data in normal use, crashes and
  leaks on error paths (1: reproduced)
- 4-6: rare error paths, debug output, cosmetic, dead code

Totals: severity 1: 8, severity 2: 92, severity 3: 74, severity 4: 48, severity 5: 29, severity 6: 10. Fixed: 79, open: 182.

## mi_common

| Sev | Status | Location | Problem | Effect | Reached by |
|---|---|---|---|---|---|
| 3 | fixed | `include/mi_module.h` | When the device of a module cannot be registered, its interrupt (`mi_ipu`) or poll device (`mi_sys`) stays; effect: a call into a module that is gone | crash | error path |
| 2 | fixed | `mi_common/device.c` | `MI_DEVICE_Open`, `MI_DEVICE_Release`, `core_module_suspend` and `core_module_resume` use the list cursor after `list_for_each_entry` without checking that a device was found; effect: a pointer made from the list head is dereferenced | crash | bad input or bad configuration |
| 2 | fixed | `mi_common/device.c` | `MI_DEVICE_Ioctl` tests the `memdup_user` result for NULL instead of an error pointer; effect: a bad user address gives the handler an error pointer | crash | bad input or bad configuration |
| 3 | fixed | `mi_common/device.c` | `MI_DEVICE_Ioctl` ignores the results of `copy_from_user`/`copy_to_user` and copies back even when the handler failed; effect: success with uninitialised or missing data | wrong data | bad input or bad configuration |
| 4 | fixed | `mi_common/device.c` | `debug_file_write` and `debug_func_write` copy the user's whole size into a 256-byte buffer (only the terminator's index is limited); effect: overflow | crash | debug proc only |
| 5 | fixed | `mi_common/device.c` | `MI_DEVICE_Wake_Unlock` runs `/bin/echo` with the arguments of `/bin/sh -c`; effect: the wake lock is never released | wrong data | normal use |
| 2 | fixed | `mi_common/device.c` | `MI_DEVICE_Ioctl` finds the handler by the command number alone and checks the data size only against the size inside the command the caller sent; effect: a handler reads and writes past a short buffer, or gets NULL for an empty one | crash | bad input or bad configuration |
| 3 | fixed | `mi_common/device.c` | `MI_DEVICE_Open` keeps a pointer to the module's device and takes no reference on that module; effect: unloading an MI module while its device is open leaves a stale pointer | crash | bad input or bad configuration |
| 3 | fixed | `include/mi_module.h` | The common `module_init` creates the proc files, then returns the result of `MI_DEVICE_Register` without removing them on a failure; effect: proc files that point into the module after it was freed | crash | error path |
| 5 | fixed | `mi_common/device.c` | `MI_DEVICE_Register` keeps the minor number taken when the device node cannot be created; effect: one of the minor numbers is lost | leak | error path |

## mi_sys

| Sev | Status | Location | Problem | Effect | Reached by |
|---|---|---|---|---|---|
| 3 | fixed | `mi_sys/mi_sys_impl.c` | `MI_SYS_IMPL_Mmap` returns success with a NULL address when a buffer behind the MMU cannot be mapped | wrong data | error path |
| 3 | fixed | `mi_sys/mi_sys_buf_mgr.c` | `_mi_sys_try_unmap_usr_map` uses the record of a mapping after it has released the lock; effect: use after free when another thread unmaps the memory | crash | odd call order |
| 2 | fixed | `mi_sys/mi_sys_buf_mgr.c` | When two threads map the same buffer at once, the second one hits BUG | crash | normal use |
| 3 | fixed | `mi_sys/poll.c` | Giving back the poll handle twice for one file takes the reference of another file; effect: that file gets only errors | wrong data | odd call order |
| 4 | fixed | `mi_sys/sys_ioctl.c` | `MI_SYS_IOCTL_MmaAlloc` puts the address of the buffer name into the argument that is copied back; effect: a program learns a kernel address | leak | normal use |
| 2 | fixed | `mi_sys/mi_sys_log_impl.c` | `MI_SYS_LOG_IMPL_PrintLog` passes the finished message as the format string; effect: a memory heap name with `%s` or `%n` from a program makes the kernel read or write at stray addresses (seen on infinity6b0) | crash | bad input or bad configuration |
| 4 | open | `mi_sys/linux.c` | `_MI_SYS_IMPL_CommonInfo_WriteProc` does not end the copied text with a zero; effect: the parser reads on behind it | wrong data | debug proc only |
| 3 | fixed | `mi_sys/mi_sys_mma_heap_impl.c` | an allocation with several planes that fails halfway leaves the MMU entries of the earlier planes, and in one of the two branches also their memory; effect: less memory until the next start | leak | allocation failure |
| 3 | fixed | `mi_sys/mi_sys_ringbuf_heap_impl.c` | the ring heap allocation ignores the result of `mi_sys_PrivateDevChnHeapAlloc` and looks for an address nobody wrote; effect: the wrong allocation can be found | wrong data | allocation failure |
| 1 | fixed | `mi_sys/sys_ioctl.c`, `mi_sys/mi_sys_impl.c` | Loading takes a reference with `MI_SYS_IMPL_Init` that unloading never drops, so `MI_SYS_IMPL_Exit` does not run; effect: after `rmmod mi_sys` the log thread goes on and the kernel crashes in freed code (seen with SigmaStar's module) | crash | normal use |
| 2 | fixed | `mi_sys/sys_ioctl.c` | `MI_SYS_IOCTL_MmaAlloc` and `MI_SYS_IOCTL_PrivateDevChnHeapAlloc` add the user's name offset to the buffer address without a limit; effect: the kernel reads a string at an arbitrary address | crash | bad input or bad configuration |
| 2 | fixed | `mi_sys/sys_ioctl.c` | Module ids of 32 and above from user space are not checked before they index the module tables; effect: out-of-bounds read, then a wild pointer | crash | bad input or bad configuration |
| 2 | open | `mi_sys/mi_sys_mma_miu_protect_impl.c` | `cpu_bus_addr_to_MiuOffset` returns MIU 0xff for an address below MIU 0, and its callers index the range table with it; effect: out-of-bounds access | crash | error path |
| 2 | open | `mi_sys/mi_sys_mma_miu_protect_impl.c` | `mi_sys_SetMiuProtect` with flag 0 uses the list cursor when no range matched; effect: the list head is unlinked and freed as an entry | crash | error path |
| 2 | open | `mi_sys/mi_sys_mma_heap_impl.c` | `map_usr` and `vmap_kern` use a wrong mask for the last slice and mishandle a first slice that crosses a page (MMU heaps only); effect: the wrong pages are mapped | crash | normal use |
| 2 | open | `mi_sys/mi_sys_mma_heap_impl.c` | The allocator lists are walked outside their lock; effect: use of a freed entry when a heap is destroyed at the same time | crash | error path |
| 2 | open | `mi_sys/mi_sys_chunk_impl.c` | `mi_sys_free_chunk` goes on with NULL when the offset lies behind the last chunk; effect: NULL dereference | crash | error path |
| 2 | fixed | `mi_sys/mi_sys_impl.c` | `MI_SYS_IMPL_ChnDupBufHandle` frees the duplicated handle and then reads its `pstBufRef` when the user mapping fails; effect: use after free | crash | error path |
| 2 | open | `mi_sys/mi_sys_impl.c` | `MI_SYS_IMPL_FinishAndReleaseOutputTask` releases a rewound buffer again after `_MI_SYS_IMPL_OutputPortRewindBuf` has released it; effect: the reference count is one too low | crash | normal use |
| 4 | open | `mi_sys/mi_sys_frc_impl.c` | The rate control and the frame-rate columns of the proc files divide by a rate that may be zero; effect: a "division by zero" trace and a wrong rate | wrong data | bad input or bad configuration |
| 2 | open | `mi_sys/mi_sys_impl.c` | Firmware build only: `u8SubPlaneNum` from the caller is not checked against the four plane slots; effect: out-of-bounds access | crash | bad input or bad configuration |
| 2 | open | `mi_sys/mi_sys_inferenceGraph.c` | A node is written before its NULL check; effect: NULL dereference when memory is short | crash | error path |
| 2 | open | `mi_sys/mi_sys_mma_heap_impl.c` | `user_map` frees the sg_table of its caller on an error; effect: double free | crash | error path |
| 3 | open | `mi_sys/mi_sys_mma_heap_impl.c` | Sg_tables of failed maps are leaked, and chunks taken before a shortage are not returned | leak | error path |
| 3 | open | `mi_sys/mi_sys_impl.c` | USER_MMA buffer handles are not released; effect: leak per buffer | leak | normal use |
| 3 | open | `mi_sys/mi_sys_impl.c` | Firmware build only: `Mmap_BufToUser` and `Munmap_BufToUser` handle only part of the planes of a multi-plane buffer; effect: planes without an address | wrong data | normal use |
| 3 | open | `mi_sys/mi_sys_impl.c` | Firmware build only: `SetChnOutputPortUserFrc` creates the port without the channel's lock; effect: a race with a concurrent bind | crash | normal use |
| 4 | open | `mi_sys/mi_sys_internal.c` | `write_yuv_file` returns with `KERNEL_DS` still set after a YUYV picture; effect: the task's later user-pointer checks are off | wrong data | normal use |
| 4 | open | `mi_sys/mi_syscfg_config.c` | The PQ raw handlers copy a length given by the writer without a limit and do not check `kmemdup`; effect: overflow or NULL dereference, from the configuration tools only | crash | bad input or bad configuration |
| 4 | open | `mi_sys/mi_syscfg_config.c` | `ConfigSet` keeps a pointer into user memory; effect: a wild pointer when the configuration is read later | crash | bad input or bad configuration |
| 4 | fixed | `mi_sys/poll.c` | The poll ioctl stores a raw user pointer and `PollRelease` leaves the file's data set; effect: stale pointer | crash | error path |
| 4 | open | `mi_sys/drv_proc_ext_k.c` | `delay_worker_id`, written through proc, is taken as a kernel pointer; effect: one byte is written at any address root gives | crash | debug proc only |
| 4 | open | `mi_sys/drv_proc_ext_k.c` | The proc write handler hits BUG for an empty command; effect: kernel BUG | crash | debug proc only |
| 4 | open | `mi_sys/mi_sys_impl.c` | `DebugBufInfo` and the dump commands index `astDevPass` by port id; effect: out-of-bounds read | crash | debug proc only |
| 4 | open | `mi_sys/mi_sys_impl.c` | `DumpInputTaskFence` can hit BUG for a task in flight; effect: kernel BUG | crash | debug proc only |
| 4 | open | `mi_sys/mi_sys_impl.c` | Reading `/proc/mi_modules/common/config_info` oopses (seen with the vendor's module too) | crash | debug proc only |
| 4 | open | `mi_sys/mi_sys_mma_miu_protect_impl.c` | `miu_protect_write` never terminates its buffer and passes a NULL token to `strcmp`; the mask path copies into 50 bytes on the stack; effect: overflow or NULL dereference | crash | debug proc only |
| 4 | open | `mi_sys/mi_sys_impl.c` | `_MI_SYS_IMPL_FreeMmaHeap_write` copies the user's whole size into a 256-byte buffer and writes at index -1 for size 0; effect: overflow | crash | debug proc only |
| 2 | fixed | `mi_sys/linux.c` | `MI_COMMON_UnloadDebugFile` releases `s_commonraw_proc_mutex_lock` instead of the lock it took when the name is not found; effect: the next debug file call hangs | hang | error path |
| 4 | open | `mi_sys/mi_sys_frc_impl.c` | The `RcAcceptBuf*` functions and firmware's `IsInputPortEnabled` read through the pointer before their NULL check; effect: NULL dereference if a caller ever passes NULL | crash | error path |
| 4 | open | `mi_sys/mi_sys_mma_heap_impl.c` | `mma_allocator_create` calls strlen on the name before its NULL check; effect: NULL dereference; no caller passes NULL | crash | error path |
| 4 | open | `mi_sys/drv_proc_ext.c` | `_MI_SYS_IMPL_Proc_AddDev` hits BUG when a name other than mi_fb is added without a directory; effect: kernel BUG; no module does it | crash | error path |
| 5 | fixed | `mi_sys/mi_sys_buf_mgr.c` | The result of `userdev_mmap` is ignored; effect: a failed map is reported as a good one | wrong data | error path |
| 5 | open | `mi_sys/mi_sys_mma_heap_impl.c` | The MMU fault callback starts shell helpers that append to `/mnt/debug.log`; effect: slow, and nothing is written without /mnt | wrong data | error path |
| 5 | open | `mi_sys/drv_proc_ext_k.c` | A failed proc command does not free its argv strings | leak | debug proc only |
| 5 | open | `mi_sys/drv_proc_ext.c` | Results of `single_open` are ignored; effect: a failed open is reported as a good one | wrong data | error path |
| 5 | open | `mi_sys/mi_sys_impl.c` | `_MI_SYS_IMPL_BindChannelPort` calls the input device's `OnGetInputPortBindCapability` with the output device's user data; effect: a driver that uses it reads another module's data | wrong data | normal use |
| 5 | open | `mi_sys/mi_sys_impl.c` | Firmware build only: the bind parameter is copied for a frame-base bind too, where it has no meaning | wrong data | bad input or bad configuration |
| 4 | open | `mi_sys/mi_sys_inferenceGraph.c` | The multi-pass search runs `for (j = 0; j < i; i++)`; effect: it reads past the channels when no channel shares the root of channel 0 | crash | bad input or bad configuration |
| 2 | open | `mi_sys/mi_sys_impl.c` | `MI_IMPL_KickOff_DevPassInputBufs` uses the new input task's `pstChnPass` before it checks the task for NULL; effect: NULL dereference when no task could be built | crash | error path |
| 3 | open | `mi_sys/mi_sys_impl.c` | `MI_SYS_IMPL_DequeueInputOutputTasks` adds to `output_finished_tasklist` without a lock of its own; effect: a race with the functions that walk the list | crash | normal use |
| 2 | open | `mi_sys/mi_sys_buf_mgr.c` | `mi_sys_check_page_range_mapable` accepts every page that is not RAM; effect: a caller with access to the device can map registers and other physical addresses that belong to no MI buffer | wrong data | bad input or bad configuration |
| 2 | open | `mi_sys/mi_sys_impl.c` | `MemcpyPa`, `MemsetPa`, `BufBlitPa` and `BufFillPa` take any physical address from the program; effect: a caller with access to the device can have the DMA read and write all of the memory | crash | bad input or bad configuration |
| 2 | fixed | `mi_sys/mi_sys_impl.c` | `MI_SYS_IMPL_Munmap` uses the result of `find_vma` without a NULL check; effect: NULL dereference for an address behind the last mapping | crash | bad input or bad configuration |
| 3 | fixed | `mi_sys/poll.c` | Unloading never calls `MI_COMMON_DestoryPollDev`, and the file operations of `mi_poll` name no owner; effect: after `rmmod mi_sys` the device still points into freed module memory | crash | normal use |
| 3 | fixed | `mi_sys/mi_sys_sysmem_heap_impl.c` | The shrinker of the system memory heap is never unregistered; effect: when memory is short after `rmmod mi_sys`, the kernel calls freed module memory | crash | error path |
| 3 | fixed | `mi_sys/mi_sys_impl.c`, `mi_sys/mi_sys_mma_heap_impl.c` | The MMU fault callback given to `mhal.ko` is never taken back; effect: an MMU fault after `rmmod mi_sys` calls freed module memory | crash | error path |
| 1 | fixed | `mi_sys/mi_sys_impl.c` | `MI_SYS_IMPL_ChnOutputPortGetBuf` of a port that does not exist, `MI_SYS_IMPL_GetBindbyDest` of a port that is not bound and some memory calls with address, length or stride 0 hit BUG with the ioctl mutex held; effect: every later MI call hangs (seen in QEMU) | crash | bad input or bad configuration |
| 2 | fixed | `mi_sys/sys_ioctl.c` | The wait for a free input buffer holds the mutex of all mi_sys ioctls; effect: the program that could give one back is blocked | hang | normal use |
| 2 | fixed | `mi_sys/drv_proc_ext.c` | The proc files are removed under the lock that a command being written needs, and can be used before their device is set; effect: hang, or a call through a stale pointer (the second seen in QEMU) | crash | bad timing |
| 2 | fixed | `mi_sys/drv_proc_ext_k.c` | A proc command of more than 20 words runs over an array on the stack | crash | debug proc only |
| 2 | fixed | `mi_sys/mi_sys_impl.c` | `mi_sys_UnRegisterDev` frees ports while another device still holds a picture of them; effect: use after free when the picture is given back | crash | bad timing |
| 1 | fixed | `mi_sys/mi_sys_impl.c` | `kthread_run` returns -EINTR when the program is killed while a device registers, which ran into BUG (seen in QEMU) | crash | bad timing |
| 5 | open | `mi_sys/mi_sys_impl.c` | The functions of `mi_shadow` take the kernel address of a device from the program and hit BUG for a wrong one; only a program of SigmaStar's own that drives a device from user space uses them | crash | bad input or bad configuration |

## mi_sensor

| Sev | Status | Location | Problem | Effect | Reached by |
|---|---|---|---|---|---|
| 2 | fixed | `mi_sensor/mi_sensor_impl.c` | Pad id 3 and the default pad mapping are not range-checked, `PadInfo` accepts pad 3; effect: out-of-bounds access | crash | bad input or bad configuration |
| 2 | fixed | `mi_sensor/mi_sensor_impl.c` | `MI_SNR_IMPL_CustFunction` allocates a size given by the user and hits BUG when that fails; effect: kernel BUG | crash | bad input or bad configuration |
| 4 | open | `mi_sensor/mi_sensor_impl.c` | `MI_SNR_IMPL_SetFps` passes the MI pad id where the HAL expects its own; effect: the wrong sensor when the pad mapping is not the default one | wrong data | bad input or bad configuration |

## mi_vif

| Sev | Status | Location | Problem | Effect | Reached by |
|---|---|---|---|---|---|
| 2 | open | `mi_vif/mi_vif_impl.c` | `MI_VIF_IMPL_CallBackTask_Register` does not check its allocation; effect: NULL dereference when memory is short | crash | error path |
| 2 | fixed | `mi_vif/mi_vif_impl.c` | `MI_VIF_IMPL_SetDev2SnrPadMux` does not limit the number of entries; effect: write past the device array | crash | bad input or bad configuration |
| 2 | open | `mi_vif/mi_vif_impl.c` | The enqueue function reads the task before its NULL check; effect: NULL dereference | crash | error path |
| 2 | open | `mi_vif/mi_vif_impl.c` | `_MI_VIF_PerformCallBackList` calls the callbacks with a spinlock held; effect: hang when a callback sleeps | hang | bad input or bad configuration |
| 2 | open | `mi_vif/mi_vif_impl.c` | `_MI_VIF_PerformCallBackList` walks the list outside its lock, while unregistering frees entries; effect: use after free | crash | error path |
| 3 | open | `mi_vif/mi_vif_impl.c` | `EnableChnPort` registers its interrupt callbacks wrongly with several sub-devices; effect: missing frames on sub-devices | wrong data | normal use |
| 5 | open | `mi_vif/mi_vif_impl.c` | The retry counter `s32AtomCnt` is shared by all sub-devices when a port is disabled; effect: later sub-devices are not waited for | wrong data | normal use |
| 3 | open | `mi_vif/mi_vif_impl.c` | The multi-plane erase uses the size of another plane; effect: part of a plane is left uncleared | wrong data | normal use |
| 3 | open | `mi_vif/mi_vif_impl.c` | The "VPE has enqueued" test only looks at device 0; effect: wrong timing for other devices | wrong data | normal use |
| 3 | open | `mi_vif/mi_vif_impl.c` | `SetChnPortAttr` halves the caller's own rectangle for interlaced input and never sets `bHaveChnCfg`; effect: a second call with the same structure sets half the height | wrong data | normal use |
| 4 | open | `mi_vif/mi_vif_impl.c` | `ProcDumpFrame` copies the path into 32 bytes; effect: overflow | crash | debug proc only |
| 4 | open | `mi_vif/mi_vif_impl.c` | `OnDumpDevAttr` can hit BUG when its buffer is full; effect: kernel BUG | crash | debug proc only |
| 6 | open | `mi_vif/mi_vif_impl.c` | `MI_VIF_IMPL_GetDevStatus` reads the pad map from a local that only the HAL fills | cosmetic | normal use |
| 1 | fixed | `mi_vif/mi_vif_impl.c` | The timer of the first 50 ms is not stopped when the device is freed; effect: a program that ends at once crashes the kernel (seen in QEMU) | crash | normal use |
| 2 | fixed | `mi_vif/vif_ioctl.c` | The request that registers a callback, in `mi_vpe` too, takes the function's address from a program; effect: the kernel calls it | crash | bad input or bad configuration |

## mi_vpe

| Sev | Status | Location | Problem | Effect | Reached by |
|---|---|---|---|---|---|
| 4 | fixed | `mi_vpe/mi_vpe_impl.c` | `GetIspApiData` clears only the first word of its buffer; effect: a request that fails returns data of an earlier one, also of another program | leak | error path |
| 2 | open | `mi_vpe/mi_vpe_impl.c` | `MI_VPE_IMPL_SetPortCrop` returns `MI_SUCCESS` with the write lock held for ports 3 and 4; effect: the next call on the channel hangs | hang | bad input or bad configuration |
| 3 | open | `mi_vpe/mi_vpe_impl.c` | `MI_VPE_IMPL_GetChannelRegionLuma` does nothing and returns success; effect: the caller reads values nobody wrote | wrong data | normal use |
| 2 | fixed | `mi_vpe/mi_vpe_impl.c` | `SetIspApiData` and `GetIspApiData` copy the caller's length into and out of an 80 KB buffer without a limit; effect: heap overflow or over-read | crash | bad input or bad configuration |
| 2 | open | `mi_vpe/mi_vpe_impl.c` | `MI_VPE_IMPL_LoadPortZoomTable` multiplies the entry count without an overflow check, and after a failed map or copy keeps the freed table, which the next call frees again; effect: overflow, double free | crash | bad input or bad configuration |
| 2 | fixed | `mi_vpe/vpe_ioctl.c` | `MI_VPE_IOCTL_LDCSetBatchViewConfig` multiplies the number of views without an overflow check; effect: a buffer that is too small | crash | bad input or bad configuration |
| 2 | open | `mi_vpe/mi_vpe_impl.c` | `_MI_VPE_WriteInTaskFile` fills 4-entry stack arrays for `u8SubPlaneNum` planes; effect: overwrites the saved registers for more than four planes (seen in emulation) | crash | bad input or bad configuration |
| 2 | open | `mi_vpe/mi_vpe_impl.c` | `Scl_Process` and `CheckOutput` go on with the NULL pointer they just reported; effect: NULL dereference | crash | error path |
| 2 | open | `mi_vpe/mi_vpe_impl.c` | `Alloc_IspDataBuf` hits BUG with the semaphore held when memory is short; effect: kernel BUG | crash | error path |
| 2 | open | `mi_vpe/mi_vpe_impl.c` | `CreateDevice` goes on after a failed `RegisterDev`; effect: use of a NULL device handle | crash | error path |
| 2 | open | `mi_vpe/mi_vpe_impl.c` | Firmware build only: Enqueue writes through `pstOutputTask` before its NULL check; effect: NULL dereference | crash | error path |
| 3 | open | `mi_vpe/mi_vpe_impl.c` | Objects of the memory caches are not returned on several paths; effect: leak | leak | normal use |
| 3 | open | `mi_vpe/mi_vpe_impl.c` | The fence loop of the ISP interrupt advances its index twice per turn; effect: some dropped fences are not noticed | wrong data | normal use |
| 3 | open | `mi_vpe/mi_vpe_impl.c` | `CalcAfInfo` starts one row off; effect: AF statistics of the wrong row | wrong data | normal use |
| 3 | open | `mi_vpe/mi_vpe_impl.c` | `CreateChannel` ignores `bRotation`; effect: rotation must be set again by its own call | wrong data | normal use |
| 3 | open | `mi_vpe/mi_vpe_impl.c` | Firmware build only: `GetMhalChnId` returns id 0 when its table is full; effect: two channels share one HAL channel | wrong data | error path |
| 3 | open | `mi_vpe/mi_vpe_impl.c` | Firmware build only: `DestroyChannel` also clears the table's default entries; effect: wrong defaults after the first destroy | wrong data | normal use |
| 3 | open | `mi_vpe/mi_vpe_impl.c` | Firmware build only: LDC parameters are merged after the attributes were copied; effect: the HAL sees the old ones | wrong data | normal use |
| 4 | open | `mi_vpe/vpe_ioctl.c` | `vpeproc_file_write` uses a buffer that is neither limited nor terminated; effect: overflow | crash | debug proc only |
| 4 | open | `mi_vpe/mi_vpe_impl.c` | Proc commands do not check argument count, index or length; effect: out-of-bounds access | crash | debug proc only |
| 5 | open | `mi_vpe/mi_vpe_impl.c` | `CreateChannel` leaks what it allocated when a later step fails | leak | error path |
| 5 | open | `mi_vpe/mi_vpe_impl.c` | `ProtectOutBuffer` uses the wrong index; effect: another port's buffer is protected | wrong data | error path |
| 6 | open | `mi_vpe/mi_vpe_impl.c` | Firmware build only: `%llx` is given a 32-bit pointer; effect: wrong values in one log line | cosmetic | normal use |
| 5 | open | `mi_vpe/mi_vpe_impl.c` | `_MI_VPE_DebugClearBuf` takes the channel pointer before it reads the channel number; effect: the command checks and changes channel 0 whatever channel is given | wrong data | debug proc only |

## mi_divp

| Sev | Status | Location | Problem | Effect | Reached by |
|---|---|---|---|---|---|
| 2 | fixed | `mi_divp/mi_divp_impl.c` | A task that has not ended when its channel is destroyed stays in the count of working tasks; effect: no channel gets a picture any more | hang | error path |
| 2 | fixed | `mi_divp/mi_divp_impl.c` | Reading the files of mi_divp in /proc while a channel is destroyed uses the memory of the channel after it was freed | crash | normal use |
| 2 | open | `mi_divp/mi_divp_impl.c` | `u32ChnId` is read through the pointer before its NULL check; effect: NULL dereference | crash | bad input or bad configuration |
| 2 | open | `mi_divp/mi_divp_impl.c` | `StretchBuf` writes through a NULL result; effect: NULL dereference | crash | bad input or bad configuration |
| 3 | open | `mi_divp/mi_divp_impl.c` | An error code is returned as a task status; effect: mi_sys treats a failed task as a valid state | wrong data | normal use |
| 3 | open | `mi_divp/mi_divp_impl.c` | Realtime tasks are dropped without a message; effect: missing frames | wrong data | normal use |
| 3 | open | `mi_divp/mi_divp_impl.c` | `StretchBuf` reports success when it got no resources; effect: the caller uses an unwritten buffer | wrong data | error path |
| 4 | open | `mi_divp/mi_divp_impl.c` | The vertical ratio of the multi-step scaler is 0 for sources wider than 5376 and is then used as a divisor; effect: a wrong scaling step | wrong data | bad input or bad configuration |
| 4 | open | `mi_divp/mi_divp_impl.c` | Locks are taken before the "created" check; effect: use of a lock that is not initialised yet | hang | error path |
| 4 | open | `mi_divp/mi_divp_impl.c` | Init goes on after failed steps; effect: use of missing resources when memory is short | crash | error path |

## mi_rgn

| Sev | Status | Location | Problem | Effect | Reached by |
|---|---|---|---|---|---|
| 2 | open | `mi_rgn/mi_rgn_drv.c` | Failed allocations hit BUG; effect: kernel BUG when memory is short | crash | error path |
| 2 | open | `mi_rgn/mi_rgn_impl.c` | An index equal to the maximum is accepted; effect: access one entry past the array | crash | bad input or bad configuration |
| 2 | open | `mi_rgn/mi_rgn_drv.c` | Semaphores are destroyed before the list heads that use them are cleared; effect: use of a destroyed semaphore during unload | crash | error path |
| 5 | open | `mi_rgn/mi_rgn_drv.c` | The search for a channel port does not compare the channel, and the final clean-up visits channels 0 to 63 only; effect: none for those channels, whose hash values all differ | wrong data | bad input or bad configuration |
| 3 | open | `mi_rgn/mi_rgn_impl.c` | `SetBitMap` reports success for an unsupported pixel format; effect: nothing is drawn | wrong data | bad input or bad configuration |
| 3 | open | `mi_rgn/mi_rgn_impl.c` | Entry 0 of the caller's palette is overwritten; effect: colour 0 is always transparent | wrong data | normal use |
| 4 | open | `mi_rgn/mi_rgn_impl.c` | `DumpFrontBuf` and `DumpRgn` use sprintf without a limit and argv without a count check; effect: overflow | crash | debug proc only |

## mi_venc

| Sev | Status | Location | Problem | Effect | Reached by |
|---|---|---|---|---|---|
| 3 | fixed | `mi_venc/file_access.c` | The debug dumps leave the address limit of the kernel set when the file does not open, and never end when it cannot be written; effect: the program can then pass kernel addresses to any system call | crash | debug proc only |
| 2 | fixed | `mi_venc/mi_venc_impl.c` | Reading the files of mi_venc in /proc while a channel is destroyed uses an encoder instance that is gone: `_MI_VENC_OnDumpOutPortAttr` asks the encoder for its settings without the lock of the channel | crash | normal use |
| 3 | fixed | `mi_venc/mi_venc_impl.c` | `MI_VENC_IMPL_InsertUserData` does not check that the data could be read; effect: success, and zeros in the stream | wrong data | bad input or bad configuration |
| 2 | open | `mi_venc/mi_venc_impl.c` | Allocations are not checked, one of them in the interrupt handler; effect: NULL dereference when memory is short | crash | error path |
| 2 | open | `mi_venc/mi_venc_impl.c` | A failed hardware reset is tried again without a limit; effect: the task hangs when the encoder does not answer | hang | error path |
| 2 | open | `mi_venc/mi_venc_impl.c` | Some error paths of `CreateChn` return with a lock held; effect: the next call hangs | hang | error path |
| 3 | open | `mi_venc/mi_venc_impl.c` | `StartRecvPicEx` returns success after a failed ring allocation; effect: a started channel without output | wrong data | error path |
| 3 | open | `mi_venc/mi_venc_impl.c` | `MI_VENC_IMPL_ApplyCustomMap` returns success for an address that is not one of the maps; effect: only a log line says so | wrong data | bad input or bad configuration |
| 3 | open | `mi_venc/mi_venc_impl.c` | The ROI alignment check joins its tests with `&&`; effect: a rectangle with one unaligned side is accepted | wrong data | bad input or bad configuration |
| 4 | open | `mi_venc/mi_venc_impl.c` | `ProcDbgfs` reads argv beyond argc; effect: wild pointer | crash | debug proc only |
| 4 | open | `mi_venc/mi_venc_impl.c` | Debug commands such as `drop_in` use the channel number even when it could not be read, and the variable has no start value; effect: the command answers with an error or works on a random channel | wrong data | debug proc only |
| 6 | open | `mi_venc/mi_venc_impl.c` | The `GetParam` wrapper tests the driver's SetParam pointer; harmless, all drivers have both | cosmetic | normal use |
| 5 | open | `mi_venc/mi_venc_impl.c` | `MI_VENC_IMPL_SetSuperFrameCfg` stores the values before the HAL can refuse them; effect: Get returns values that are not in use | wrong data | error path |
| 5 | open | `mi_venc/mi_venc_impl.c` | `CreateChn` leaks what it allocated when a later step fails | leak | error path |
| 5 | open | `mi_venc/mi_venc_impl.c` | `ProcDumpDram` maps 0 bytes; effect: an empty dump | wrong data | debug proc only |
| 6 | open | `mi_venc/video_anti_tamper.c` | The anti-tamper checksum and the ring pool ioctls are empty functions | cosmetic | dead code |
| 6 | open | `mi_venc/mi_venc_impl.c` | The two ROI alignment messages are swapped | cosmetic | error path |
| 1 | fixed | `mi_venc/mi_venc_impl.c` | `MI_VENC_IMPL_GetChnDevid` hits BUG for a channel outside 0 to 15 (seen in QEMU) | crash | bad input or bad configuration |
| 2 | fixed | `mi_venc/venc_ioctl.c` | Each close of the device takes the module down, also under another program; the same in `mi_rgn`, `mi_shadow` and `mi_gyro` | wrong data | normal use |
| 3 | open | `mi_venc/mi_venc_impl.c` | `StopRecvPic` waits without a limit for a picture the encoder is working on; effect: a program can not end when the encoder does not answer. A limit would free memory the encoder still writes to | hang | error path |

## mi_ai

| Sev | Status | Location | Problem | Effect | Reached by |
|---|---|---|---|---|---|
| 2 | fixed | `mi_ai/mi_ai_impl.c` | With `TriggerInterval`, the timer goes on when the last program has closed the device; effect: an interrupt that nobody handles | hang | rare setting |
| 2 | fixed | `mi_ai/mi_ai_impl.c` | `MI_AI_IMPL_SetExtAecChn` checks neither the device nor the two channel numbers; effect: out-of-bounds write | crash | bad input or bad configuration |
| 2 | open | `mi_ai/mi_ai_impl.c` | With external AEC on a device without far-end data a memcpy reads from NULL; effect: NULL dereference | crash | bad input or bad configuration |
| 4 | open | `mi_ai/mi_ai_impl.c` | An illegal bit width gives a sample size of 0 that is used as a divisor; effect: a compiler trap in the kernel | crash | bad input or bad configuration |
| 3 | open | `mi_ai/ai_api.c` | `GetFrame` sleeps the whole timeout once instead of waiting for data; effect: a call without waiting data always takes the full timeout | wrong data | normal use |
| 4 | open | `mi_ai/mi_ai_impl.c` | A pointer is used before its NULL check; effect: NULL dereference | crash | error path |
| 5 | open | `mi_ai/mi_ai_impl.c` | Disable returns success after a failed step | wrong data | error path |
| 2 | fixed | `mi_ai/ai_ioctl.c` | Each open and close runs Init and DeInit, in `mi_ao` too; effect: a second program resets the devices in use, and the third open hangs all sound (see `mhal_audio.c`) | hang | normal use |

## mi_ao

| Sev | Status | Location | Problem | Effect | Reached by |
|---|---|---|---|---|---|
| 2 | fixed | `mi_ao/mi_ao_impl.c` | `MI_AO_IMPL_SendFrame` copies `u32Len` bytes into the temporary buffer before it compares the length with anything; effect: overflow | crash | bad input or bad configuration |
| 2 | open | `mi_ao/mi_ao_impl.c` | `StartPcmOut` and `WriteDataOut` retry without a limit; effect: hang when the DMA does not move | hang | error path |
| 3 | open | `mi_ao/mi_ao_impl.c` | `MI_AO_IMPL_SendFrame` ignores the result of the user copy; effect: old samples are played | wrong data | bad input or bad configuration |
| 4 | open | `mi_ao/mi_ao_impl.c` | `ProcDumpPcm` uses sprintf without a limit; effect: overflow | crash | debug proc only |
| 5 | open | `mi_ao/mi_ao_impl.c` | Enabling a channel that is already enabled returns success | wrong data | bad input or bad configuration |
| 6 | open | `mi_ao/mi_ao_impl.c` | `MI_AO_IMPL_SendFrame` reads the device's fields before it checks the device number; effect: a read past the array for a bad number, then the call is refused | cosmetic | bad input or bad configuration |

## mi_ldc

| Sev | Status | Location | Problem | Effect | Reached by |
|---|---|---|---|---|---|
| 3 | fixed | `mi_ldc/mi_ldc_impl.c` | `mi_ldc_Memcpy` returns success when the configuration could not be read | wrong data | bad input or bad configuration |
| 2 | fixed | `mi_ldc/mi_ldc_impl.c` | A view configuration with a wrong view number hits BUG; more than 12 views or a configuration shorter than its header are read past their end | crash | bad input or bad configuration |
| 1 | fixed | `mi_ldc/mi_eptz_impl.c` | `mi_ldc_eptz_Init` reads address 0 when the channel has no configuration, as after `MI_LDC_CreateChannel` of a program (seen in QEMU) | crash | normal use |
| 2 | open | `mi_ldc/mi_ldc_impl.c` | Allocations are cleared with memset without a NULL check; effect: NULL dereference when memory is short | crash | error path |
| 2 | fixed | `mi_ldc/mi_ldc_impl.c` | The channel check is `> 16`; effect: channel 16 is accepted, and destroying the device leaves it behind | leak | bad input or bad configuration |
| 2 | open | `mi_ldc/mi_ldc_impl.c` | The process functions wait for a busy device without a limit; effect: hang when the hardware stops | hang | error path |
| 2 | open | `mi_ldc/mi_ldc_impl.c` | The process functions hit BUG for a zero address; effect: kernel BUG when an allocation failed | crash | error path |
| 2 | fixed | `mi_ldc/eptz/mi_eptz.c` | `mi_eptz_config_parse` reads the whole file into a 0x200-byte buffer and does not terminate it; effect: heap overflow | crash | bad input or bad configuration |
| 4 | open | `mi_ldc/mi_ldc_impl.c` | `DestroyChannel` frees the MVE outside a NEON section; effect: another task's NEON registers change if the library uses them there | crash | normal use |
| 3 | open | `mi_ldc/mi_ldc_impl.c` | `CreateDevice` returns 0 after a failure; effect: later calls work on a missing device | wrong data | error path |
| 3 | open | `mi_ldc/mi_ldc_impl.c` | Blending and resizing leave buffers mapped and report success after a failure | leak | error path |
| 3 | open | `mi_ldc/mi_ldc_impl.c` | `SetChnAttr` returns success when map files are missing; effect: uncorrected pictures | wrong data | bad input or bad configuration |
| 4 | open | `mi_ldc/mi_ldc_impl.c` | `u16UserSliceNum` 0 is used as a divisor; effect: a wrong slice height | wrong data | bad input or bad configuration |
| 5 | open | `mi_ldc/mi_ldc_impl.c` | `eptz_Init` returns file sizes or library codes instead of MI errors | wrong data | error path |
| 6 | open | `mi_ldc/mi_ldc_impl.c` | `ProcEisSwitch` only prints | cosmetic | debug proc only |
| 3 | fixed | `mi_ldc/mi_ldc_impl.c` | `MI_LDC_IMPL_SetChnParam` returns success when the new configuration could not be set; effect: the caller does not see that the old one is still used | wrong data | error path |

## mi_mipitx

| Sev | Status | Location | Problem | Effect | Reached by |
|---|---|---|---|---|---|
| 2 | fixed | `mi_mipitx/mi_mipitx_impl.c` | `GetChannelAttr` writes through the caller's pointer directly; effect: oops for a bad user pointer | crash | bad input or bad configuration |
| 2 | fixed | `mi_mipitx/mi_mipitx_impl.c` | `CreateChannel` checks neither its allocation nor the user copy and keeps the instance after a failure; effect: NULL dereference, then a half-made channel | crash | error path |
| 2 | open | `mi_mipitx/mi_mipitx_impl.c` | `DeInit` never frees the interrupt and Init ignores a failed request; effect: an interrupt after unload runs freed code | crash | error path |
| 3 | open | `mi_mipitx/mi_mipitx_impl.c` | `GetTimingConfig` returns zeros, which are written to the hardware's timing registers | wrong data | normal use |
| 3 | open | `mi_mipitx/mi_mipitx_impl.c` | An unsupported pixel format is taken as YUV422; effect: wrong picture instead of an error | wrong data | bad input or bad configuration |
| 3 | open | `mi_mipitx/mi_mipitx_impl.c` | The MI pixel format is passed where the HAL expects its data type; effect: right only where the two numbers agree | wrong data | normal use |
| 3 | open | `mi_mipitx/mi_mipitx_impl.c` | Tasks are dropped after 3 s without output; effect: lost frames, no error | wrong data | error path |
| 6 | open | `mi_mipitx/mi_mipitx_impl.c` | `DebugClearBuf` ignores its channel argument | cosmetic | debug proc only |

## mi_ipu

| Sev | Status | Location | Problem | Effect | Reached by |
|---|---|---|---|---|---|
| 2 | fixed | `mi_ipu/mi_ipu_impl.c` | `MI_IPU_IMPL_DestroyChannel` frees the channel while another thread is in `Invoke`, and a channel takes calls before it is complete; effect: use after free | crash | odd call order |
| 4 | fixed | `mi_ipu/mi_ipu_impl.c` | `MI_IPU_IMPL_GetChannelId` ignores a failed `_MI_IPU_Track_Get_CHN`; effect: the channel is not released when its program ends | leak | allocation failure |
| 3 | fixed | `mi_ipu/mi_ipu_impl.c` | `MI_IPU_IMPL_GetChannelId` and `MI_IPU_TrackTaskExit` take `chnId_mutex` and `task_mutex` in opposite order; effect: one program that opens a channel while another one ends can block both for good | hang | bad timing |
| 4 | fixed | `mi_ipu/mi_ipu_impl.c` | `MI_IPU_IMPL_CreateChannel` enables the mi_sys channel after a failed create; effect: a channel that only mi_sys knows | wrong data | error path |
| 2 | fixed | `mi_ipu/mi_ipu_impl.c` | Counts given by the user are mostly not checked; effect: overflow | crash | bad input or bad configuration |
| 2 | open | `mi_ipu/hal_ccif_client.c` | A failed `hal_ccif_cpu_init` is ignored; effect: messages through an unmapped mailbox | crash | error path |
| 1 | fixed | `mi_ipu/hal_ccif_client.c` | `request_irq` gets the address of a stack variable as dev_id; effect: `free_irq` cannot find it, so the interrupt and its name stay after unload, and reading `/proc/interrupts` crashes the kernel (seen with SigmaStar's module) | crash | normal use |

## mi_shadow

| Sev | Status | Location | Problem | Effect | Reached by |
|---|---|---|---|---|---|
| 4 | fixed | `mi_shadow/mi_shadow_impl.c` | `_MI_SHADOW_OnDumpDevAttr` uses text from a program as the format string | crash | debug proc only |

## mi_disp

| Sev | Status | Location | Problem | Effect | Reached by |
|---|---|---|---|---|---|
| 2 | open | `mi_disp/mi_disp_impl.c` | `MI_DISP_IMPL_ClearInputPortBuffer` returns with the port lock held for an invalid layer or a layer without a device; effect: the next call on the port hangs | hang | bad input or bad configuration |
| 2 | open | `mi_disp/mi_disp_impl.c` | `DeviceAttach` of a device to itself takes the same semaphore twice; effect: hang (seen with the vendor's module) | hang | bad input or bad configuration |
| 2 | open | `mi_disp/mi_disp_impl.c` | The gamma parameter keeps the user's pointers and ignores copy results; effect: wild pointer | crash | bad input or bad configuration |
| 2 | open | `mi_disp/mi_disp_impl.c` | Init leaves the device registered after a failure; effect: callbacks into a freed module | crash | error path |
| 3 | open | `mi_disp/mi_disp_impl.c` | 480i60 and 576i50 are mapped to PAL and NTSC the wrong way round; effect: wrong CVBS standard | wrong data | normal use |
| 3 | open | `mi_disp/mi_disp_impl.c` | 1080i60 falls back to 1080p60 with an error message | wrong data | normal use |
| 3 | open | `mi_disp/mi_disp_impl.c` | The LCD interface has no panel type; effect: it cannot be used | wrong data | normal use |
| 3 | open | `mi_disp/mi_disp_impl.c` | Setting the same crop twice switches the crop off | wrong data | normal use |
| 3 | open | `mi_disp/mi_disp_impl.c` | `SetZoomInWindow` returns 0 for an invalid layer or port and changes the caller's rectangle | wrong data | bad input or bad configuration |
| 3 | open | `mi_disp/mi_disp_impl.c` | `SetVideoLayerAttrBegin` and `SetVideoLayerAttrEnd` return success after a HAL failure | wrong data | error path |
| 4 | open | `mi_disp/mi_disp_impl.c` | `DebugDumpFrame` copies the path into 50 bytes; effect: overflow | crash | debug proc only |
| 4 | open | `mi_disp/mi_disp_impl.c` | A failed interrupt request is ignored; effect: a display without frame ends | wrong data | error path |
| 4 | open | `mi_disp/mi_disp_impl.c` | `CheckInputTaskStatus` counts without the lock; effect: a wrong count under load | crash | normal use |
| 5 | open | `mi_disp/mi_disp_impl.c` | `getcapframe` writes a buffer that was never filled and leaks it | leak | debug proc only |
| 5 | open | `mi_disp/mi_disp_impl.c` | `GetScreenFrame` does nothing and `MI_DISP_IMPL_ReleaseScreenFrame` always fails | wrong data | normal use |
| 5 | open | `mi_disp/mi_disp_impl.c` | `WaitDoubleBufFired` waits in a busy loop; effect: lost CPU time | wrong data | normal use |

## mi_panel

| Sev | Status | Location | Problem | Effect | Reached by |
|---|---|---|---|---|---|
| 2 | open | `mi_panel/mi_panel_impl.c` | Init uses a NULL context when all slots are taken; effect: NULL dereference | crash | error path |
| 2 | open | `mi_panel/mi_panel_impl.c` | `SetMipiDsi` frees the command buffer that the HAL still points to; effect: use after free | crash | normal use |
| 3 | open | `mi_panel/mi_panel_impl.c` | `RegisterDev` runs once per interface and overwrites the handle; effect: earlier interfaces cannot be unregistered | wrong data | normal use |
| 3 | open | `mi_panel/mi_panel_impl.c` | `MI_PANEL_IMPL_GetTimingConfig` swaps width and height | wrong data | normal use |
| 3 | open | `mi_panel/mi_panel_impl.c` | An unsupported interface is taken as TTL | wrong data | bad input or bad configuration |
| 4 | open | `mi_panel/mi_panel_impl.c` | `dumpcmd` reads past the command buffer | crash | debug proc only |
| 4 | open | `mi_panel/mi_panel_impl.c` | The frame rate is divided by totals that may be zero | wrong data | bad input or bad configuration |
| 5 | open | `mi_panel/mi_panel_impl.c` | Init returns success after a failed allocation, and every Set and Get returns success without a device | wrong data | error path |
| 5 | open | `mi_panel/mi_panel_impl.c` | `GetTotalNum` always fails | wrong data | normal use |

## mi_vdisp

| Sev | Status | Location | Problem | Effect | Reached by |
|---|---|---|---|---|---|
| 2 | open | `mi_vdisp/vdisp_custom_allocator.c` | `allocation_hashtbl_mtx` and `usrmaprcd_hashtbl_mtx` are zero-filled and never initialised; effect: NULL dereference when two tasks meet at the lock | crash | normal use |
| 2 | open | `mi_vdisp/sub_buf_allocator.c` | An allocation is cleared before its NULL check; effect: NULL dereference when memory is short | crash | error path |
| 2 | fixed | `mi_vdisp/mi_vdisp_impl.c` | `MI_VDISP_IMPL_CloseDevice` can wait for its buffers for ever with `module_sem` held; effect: hang | hang | normal use |
| 2 | fixed | `mi_vdisp/mi_vdisp_impl.c` | A failed `MI_VDISP_IMPL_OpenDevice` leaves the wake-up timer running; effect: the timer uses a closed device, and the next open initialises it again | crash | error path |
| 3 | open | `mi_vdisp/sub_buf_allocator.c` | `sba_completeChn` compares the dirty channels with `!enabledChnMap` instead of the map; effect: a picture is sent before all channels have drawn | wrong data | normal use |
| 3 | open | `mi_vdisp/mi_vdisp_impl.c` | `StartDev` does not start the wake-up timer again after a stop; effect: no output until a new frame arrives | wrong data | normal use |
| 3 | open | `mi_vdisp/mi_vdisp_impl.c` | Frames are mapped and never unmapped; effect: leak of address space | leak | normal use |
| 4 | open | `mi_vdisp/mi_vdisp_impl.c` | The dump commands build paths without a limit; effect: overflow | crash | debug proc only |
| 5 | open | `mi_vdisp/mi_vdisp_impl.c` | The dump commands always use device 0 and write the width twice into the name | wrong data | debug proc only |
| 6 | open | `mi_vdisp/vdisp_custom_allocator.c` | `vdisp_allcator_init` sets up the hash table only when creating the cache failed; harmless, the table is zero-filled | cosmetic | normal use |
| 6 | open | `mi_vdisp/vdisp_customer_allocator_usermap.c` | `vdisp_unmap_usr` always returns -1; no caller looks | cosmetic | normal use |
| 2 | fixed | `mi_vdisp/vdisp_ioctl.c` | Each close takes the module down under the other programs, and after a killed program nothing is closed | crash | normal use |
| 5 | open | `mi_vdisp/vdisp_customer_allocator_usermap.c` | `vdisp_map_usr` maps the address of its own record instead of the one in it | wrong data | normal use |

## mi_gyro

| Sev | Status | Location | Problem | Effect | Reached by |
|---|---|---|---|---|---|
| 3 | open | `mi_gyro/mi_gyro_impl.c` | `GyroSensor_IMPL_SetAccelRange` never clears the old range bits; effect: the wrong range after a change | wrong data | normal use |
| 3 | open | `mi_gyro/mi_gyro_impl.c` | `GyroSensor_IMPL_GetAccelRange` compares the whole register with the range bits and does not know 16G; effect: it reports 2G for other values | wrong data | normal use |
| 3 | fixed | `mi_gyro/mi_gyro_impl.c` | Each process that opens the device initialises the one handle again; effect: the first user's settings are lost | wrong data | normal use |
| 5 | open | `mi_gyro/mi_gyro_impl.c` | Failures of the interrupt request and the thread are ignored; effect: no samples, no error | wrong data | error path |

## mi_cipher

| Sev | Status | Location | Problem | Effect | Reached by |
|---|---|---|---|---|---|
| 1 | fixed | `mi_cipher/mi_cipher_impl.c` | A failed `_MI_CIPHER_IMPL_HashInit` frees its handle but keeps the pointer, and `_MI_CIPHER_IMPL_HashUpdate`/`_MI_CIPHER_IMPL_HashFinal` do not test `bIsUsed`, so they write to and free it again; effect: heap corruption, later an oops in an unrelated allocation (seen in 3 of 4 QEMU runs of the vendor's module) | crash | bad input or bad configuration |
| 2 | fixed | `mi_cipher/mi_cipher_impl.c` | Cipher handles and the handle of `MI_CIPHER_IMPL_HashUnInit` are only checked for `< 0`; effect: out-of-bounds access, kfree of a wild pointer | crash | bad input or bad configuration |
| 2 | fixed | `mi_cipher/mi_cipher_impl.c` | The RSA functions copy the user's key and data sizes into fixed structures on the stack; effect: stack overflow | crash | bad input or bad configuration |
| 2 | fixed | `mi_cipher/mi_cipher_impl.c` | `_MI_CIPHER_IMPL_HashInit` does not check its allocation; effect: NULL dereference when memory is short | crash | bad input or bad configuration |
| 3 | open | `mi_cipher/mi_cipher_impl.c` | `MI_CIPHER_IMPL_HashUnInit` returns BUSY when it worked | wrong data | normal use |
| 3 | open | `mi_cipher/mi_cipher_impl.c` | Only 128-bit AES keys work; effect: an error for 192 and 256 bits | wrong data | bad input or bad configuration |
| 3 | open | `mi_cipher/mi_cipher_impl.c` | `_MI_CIPHER_IMPL_RsaPublicDecrypt` returns the input's length as the output's | wrong data | normal use |
| 3 | open | `mi_cipher/mi_cipher_impl.c` | `_MI_CIPHER_IMPL_RsaVerify` copies `len`, a count of words, as bytes; effect: a quarter of the decrypted signature is checked, so good signatures fail | wrong data | normal use |
| 3 | open | `mi_cipher/mi_cipher_impl.c` | `_MI_CIPHER_IMPL_RsaPrivateDecrypt` copies its output after a padding error; effect: old stack bytes reach the caller | wrong data | error path |
| 4 | fixed | `mi_cipher/mi_cipher_impl.c` | `_MI_CIPHER_IMPL_Encrypt` and `_MI_CIPHER_IMPL_Decrypt` leak the input buffer when the second allocation fails | leak | error path |
| 4 | open | `mi_cipher/mi_cipher_impl.c` | `CIPHER_RSA_PKCS1_MGF1` leaks its hash handle on errors | leak | error path |
| 5 | open | `mi_cipher/mi_cipher_impl.c` | `CIPHER_RSA_GetRandomNumber` writes in 4-byte steps past `u32Len`, and after it replaces a zero byte does not look at byte 0 again; effect: up to 3 bytes behind the padding are overwritten | wrong data | normal use |
| 3 | fixed | `mi_cipher/mi_cipher_impl.c` | The last UnInit frees the buffer that open hash handles go on using | crash | bad input or bad configuration |

## mi_alsa

| Sev | Status | Location | Problem | Effect | Reached by |
|---|---|---|---|---|---|
| 2 | open | `mi_alsa/mi_alsa.c` | The exit function is never registered; effect: the sound card stays after unload and calls freed code | crash | normal use |
| 2 | open | `mi_alsa/mi_alsa.c` | Probe returns success after the card was freed; effect: use after free | crash | error path |
| 2 | open | `mi_alsa/mi_alsa.c` | The timer is deleted without waiting for its handler before the memory is freed; effect: use after free | crash | normal use |
| 2 | open | `mi_alsa/mi_alsa_impl.c` | Capture can wait and playback can loop for ever; effect: hang | hang | normal use |
| 2 | open | `mi_alsa/mi_alsa_impl.c` | The vmalloc result and the device index are not checked; effect: NULL dereference, out-of-bounds access | crash | bad input or bad configuration |
| 3 | open | `mi_alsa/mi_alsa_impl.c` | Capture uses the output's buffer and overwrites unread data in the ring; effect: broken sound when both directions run | wrong data | normal use |
| 4 | open | `mi_alsa/mi_alsa_impl.c` | User and kernel pointers are told apart by their address; effect: a user can have kernel memory played | wrong data | bad input or bad configuration |
