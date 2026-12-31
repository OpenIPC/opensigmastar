# mi_common and mi_sys (infinity2m)

`open_mi_common.ko` (devices, ioctl dispatch, debug levels, version file) and
`open_mi_sys.ko` (memory, buffers, binding, the worker threads of every other
module, command queues, `/proc/mi_modules`) are built from
`kernel/infinity2m/mi_common` and `kernel/infinity2m/mi_sys`. They do what the
modules of the 2020-03 NVR SDK do: the same 8 and 104 exports, ioctls,
parameters, structures, proc files and commands.

While it loads, mi_sys runs `<default_config_path>/config_tool` and waits for
it: the tool hands over the memory map, the panel timings and the picture
settings. `default_config_path` defaults to `/config`.

One thing is not SigmaStar's: `_MI_SYS_DumpModuleDebugInfo` ran the SDK's
`/config/riu_r` to dump registers after an MMU error. That tool is not in
OpenIPC firmware, so the command is `: riu_r ...` and does nothing.

The code goes with the kernel it is built for. Structures of the kernel that
depend on its configuration (`struct module`, `struct inode`) have the layout of
this kernel, no longer that of the SDK's.

## Where it differs from the other chips' mi_sys

- `mi_sys_Read_Uuid` reads the chip's efuse.
- There is no private pool for ring binding: a `HW_RING` bind gets a name for
  its allocator but no allocator, so it delivers no buffers.
- Maps into a process have no reference count.
- The MMU can stand behind one heap (`MMU_MMA`); its error interrupt dumps the
  state of every module to `/mnt/debug.log`.

## How it was checked

- Compiled with SigmaStar's compiler (GCC 8.2.1) and options, 580 of the 597
  functions of mi_sys and all of mi_common give the same machine code. One of the
  597 is only a second copy of a list helper that the compiler did not make here.
- Nine more were shown to do the same by a symbolic comparison of both codes
  (every store, call, argument and condition).
- The other seven differ in registers or in the place of one instruction and
  were compared by reading: `_MI_SYS_KickOff_InputTask`,
  `_MI_SYS_IMPL_PrepareOutputTaskBuf`, `MI_SYS_IMPL_DequeueInputOutputTasks`,
  `mi_sys_internal_main_worker_thread`,
  `mi_sys_internal_async_output_worker_thread`,
  `_MI_SYS_IMPL_CalcInputPortFrameRate`, `_MI_SYS_DEBUG_Dump_ChnPassPerfStatic`.
- Every structure, union and enumeration that mi_sys shares with another module
  of the SDK has the same size, members and values (debug information of all 13
  modules).
- In QEMU, built with the release compiler, next to the SDK's modules: the tests
  of mi_sys itself (heap, mappings, copies, pools, bindings, buffers by hand,
  wrong ioctls, programs that die) and of all the modules that go through it
  (decoder, display, frame buffer, graphics, scaling, encoder, sound), and 4, 9
  and 16 cameras decoded to the screen with three rounds of start and stop.
  Texts, frames, pictures and register writes are the same as with SigmaStar's
  modules, with these exceptions:
  - Decoding from a stream depends on timing: the number of frames differs now
    and then, also between two runs of SigmaStar's modules. With 4 and 16
    channels bytes of a buffer outside the picture differ in the same way.
    Stepping a paused window gave another picture in one run of several.
  - Scaling (`mi_divp`): the crop registers 0x123a 0x60 to 0x64, and with them
    some pictures, follow what the stack held, because the driver never clears
    its "crop" switch ([mi_divp.md](mi_divp.md)). So they change with the
    compiler of mi_sys. Built with GCC 8.2.1 the result is the same as with
    SigmaStar's modules.

## Bugs of the original, kept

### Worth fixing

- `mi_sys_inferenceGraph.c` and mi_disp: frames are lost after a bind. When 16
  cameras are stopped and started at once, mi_disp gives back the 16 old pictures
  one by one in `_MI_DISP_CheckInputTaskStatus`, waits up to two vsyncs for each,
  and mi_sys's main thread holds the graph's read lock meanwhile. New frames are
  lost in two places:
  - in mi_sys, the usual case: a new bind has no type (`INFER_NONE`) until
    `_MI_SYS_Determine_InferenceRootPassWorker` has run, and
    `_MI_SYS_IMPL_SWDMAPinonBind_ProcFunc` drops every frame for such a bind
    without a message. The worker needs the write lock, and nothing stops new
    readers. In QEMU it came after 0.4 to 1.9 seconds.
  - in mi_disp: `_MI_DISP_EnqueueInputTask` drops a frame while the window's old
    picture has not been given back. Seen once in QEMU after a pause of a second,
    on a busy computer: 28 frames came to mi_disp and all 16 windows stayed dark.
  A window that gets no later frame stays dark; with a stream that goes on the
  picture comes. Seen with SigmaStar's modules too, not tried on a recorder. The
  fix belongs in both: wait once for all windows in mi_disp, and in mi_sys give
  the type at bind time or let a waiting writer go before new readers.
- `mi_sys_meta_impl.c`: the meta allocator frees its pages with `free_page()` on
  the address of the `struct page`, not of the page.
- `mi_sys_buf_mgr.c`, `mi_sys_userdev_mmap`: when `remap_pfn_range()` fails it
  returns with the lock of the map table held; the next map waits for ever.
- `mi_sys_impl.c`, `MI_SYS_IMPL_ChnInputPortPutBuf` with `bDropBuf`: frees the
  handle but leaves it in the list of handles given to users: use after free.
  `DeInitInputPort` and `DeInitOutputPort` walk that list without its lock.
- `mi_sys_impl.c`, `_MI_SYS_IMPL_BindChannelPort`: hands the output device's
  private data to the input module's `OnGetInputPortBindCapability`.
- `mi_sys_inferenceGraph.c`,
  `_MI_SYS_Deliate_InferenceTree_Select_One_SelfBarrierPass`: the inner loop
  `for (j = 0; j < i; i++)` counts the wrong variable.
- `mi_common/device.c`, `debug_file_write` and `debug_func_write`: a write
  copies as many bytes as the caller says into 256 bytes; a write of 0 bytes
  changes the byte before them. Root only.
- `mi_sys_impl.c`, `MI_SYS_IMPL_UnRegisterDev`: frees the device at once, and
  `MI_SYS_IMPL_NotifyWakeupISREvent` has only a magic number in the freed memory
  to go by. mi_disp and mi_vdec unregister the device before they free their
  interrupt, so closing `/dev/mi_disp` can crash or stop the machine:
  1. `MI_DEVICE_Release` calls mi_disp's `disconnected`, that is
     `MI_DISP_IMPL_DeInit`, and this `mi_sys_UnRegisterDev()`: the threads are
     stopped and the device is freed. `hDevSysHandle` still points to it.
  2. A display interrupt comes on the other processor. `_MI_DISP_DevISR` clears
     its flag and calls `mi_sys_NotifyWakeupISREvent()` with the freed device.
  3. The handler reads a wild pointer (oops in an interrupt, panic), or takes the
     spinlock of a wait queue in memory that is used for something else.
  4. `DeInit` reaches `free_irq()`, which waits without a limit for the handler
     to end.
  The panic was seen in QEMU with SigmaStar's modules, and with 60 ms added after
  the device is freed it comes at the first close. A silent stop in the same
  place, seen once, fits it: the last display access is the handler's clearing
  of the flag, and the mask that is written after `free_irq()` never comes. The
  spinlock itself was not seen. mi_divp and mi_venc free the interrupt first,
  which is right.
- `mi_common/device.c`, `MI_DEVICE_Open` and `MI_DEVICE_Release`: call the
  module's `connected` and `disconnected` for every open file, without a lock and
  without a count. mi_disp and others take the device down in `disconnected`, so
  the first program that closes it takes it from all the others, and an open at
  the same time as a close runs `Init` against `DeInit`. `device_mtx` is only held
  for the list, and no path was found that leaves it or the mutex of a failed
  ioctl locked.
- `mi_common/device.c`, `MI_DEVICE_Ioctl`: calls the entry of the module's
  command table without checking that there is one. Commands 0, 1, 4 and 5 of
  mi_ipu and command 12 of mi_disp are empty (the tables of the other modules
  are full), so any program that can open `/dev/mi_ipu` or `/dev/mi_disp`
  can crash the kernel (seen in QEMU with mi_ipu, also with SigmaStar's modules;
  mi_disp from its table). One check here covers every module.
- `mi_common/device.c`, `MI_DEVICE_Ioctl`: the results of `copy_from_user()` and
  `memdup_user()` are not checked, so a bad pointer from a program crashes the
  kernel or runs the call on random data.
- `mi_sys_inferenceGraph.c`: reading the graph takes the binding lock and then
  the graph lock, `_MI_SYS_Determine_InferenceRootPassWorker` the other way
  round: both can wait for each other.
- `mi_sys_impl.c`, `/proc/mi_modules` input port text: divides by the number of
  measured delays and by the frame rate's denominator, either can be zero.

### Rare or only for root

- `mi_sys_mma_miu_protect_impl.c`, `mi_sys_SetMiuProtect`: switching off a range
  that is not in the list uses the list head as a range; the block number is not
  checked. `parse_miuprotect_file` frees the pointer after `strsep()` moved it.
- `mi_syscfg_config.c`, `mi_syscfg_mmap.c`: no limit on names (`%s` into 32
  bytes), on the 24 map entries or on the numbers of `MI_SYSCFG_ConfigGet/Set`.
  `MI_SYSCFG_CmdqAllocateBuffer` multiplies the parameter `cmdQBufSize` itself
  by 1024.
- `mi_sys_buf_mgr.c`, `mi_sys_map_sg_table`, and `mi_sys_impl.c`,
  `MI_SYS_IMPL_Mmap`: look up and fill the area after the lock of the address
  space was released, results ignored.
- `mi_sys_mma_heap_impl.c`: a request for exactly the free number of slices is
  refused; 8 bit Bayer frames get twice the memory; Bayer heights are rounded to
  the horizontal alignment.
- `mi_sys_impl.c`, `_MI_SYS_IMPL_ConfigChnPortBufPrivateMMAHeap`: returns
  success when the allocator could not be made; a new private heap does not
  reach an output port that already exists. `_MI_SYS_IMPL_MmaHeapExit` removes
  the first heap only.
- `mi_sys_impl.c`, `_MI_SYS_IMPL_AllocBufDefaultPolicy`: compares the heap name
  without testing it for NULL. Vmap results are not checked.
- `mi_sys_impl.c`, `MI_SYS_IMPL_FlushRingOutputBuf` can wait for ever.
- `mi_sys_internal_ring_pool_utility.c`: freeing the oldest record does not move
  the end of the used part; lists are checked with `BUG_ON`.
- `drv_proc_ext.c`, `_MI_SYS_IMPL_Drv_Proc_Exit`: removes files under wrong
  names (`mi_protect`, `mi_BufQueueStatus`), so they stay after the module is
  unloaded.
- `mi_common/device.c`: when `/proc/mi_modules` cannot be made, the module takes
  everything down but loads "successfully"; opening a minor number that nobody
  registered uses the list head as a device.

### Harmless

- `MI_SYS_IMPL_ExitSYSForce` is not used. `mi_sys_buf_mgr_user_unmap` always
  returns 0.
- `init_glob_miu_kranges` clears 4 bytes of an array; its memory is zero anyway.
- `_MI_SYS_DEBUG_GetChnPassFillColor` uses the blue part for green, too. A label
  reads `SW_LOW_LATENCAY`.
- `process_init` waits up to 2 seconds for a program that did not disconnect.
