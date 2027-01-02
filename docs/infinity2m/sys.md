# mi_common and mi_sys (infinity2m)

`open_mi_common.ko` (devices, ioctl dispatch, debug levels, version file) and
`open_mi_sys.ko` (memory, buffers, binding, the worker threads of every other
module, command queues, `/proc/mi_modules`) are built from
`kernel/infinity2m/mi_common` and `kernel/infinity2m/mi_sys`. They do what the
modules of the 2020-03 NVR SDK do: the same 8 and 104 exports, ioctls,
parameters, structures, proc files and commands. What was added from SigmaStar's later
versions is in "Newer SigmaStar versions".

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
  state of every module to `/tmp/debug.log`.

## How it was checked

- Compiled with SigmaStar's compiler (GCC 8.2.1) and options, before the fixes
  below, 580 of the 597 functions of mi_sys and all of mi_common gave the same
  machine code. One of the 597 is only a second copy of a list helper that the
  compiler did not make here. With the fixes, the functions that were not
  touched are still the same.
- Ten more were shown to do the same by a symbolic comparison of both codes
  (every store, call, argument and condition), among them
  `_MI_SYS_IMPL_PrepareOutputTaskBuf`.
- `mi_sys_internal_main_worker_thread`,
  `mi_sys_internal_async_output_worker_thread` and
  `_MI_SYS_IMPL_CalcInputPortFrameRate` differ in padding, in the place of one
  store to the stack and in the order of the operands of one comparison: the
  same locks, waits and wake-ups in the same order.
- The last three, and `PrepareOutputTaskBuf` once more, ran next to SigmaStar's
  code in an emulator of single functions, with inputs that were changed until
  no new block was reached, comparing every call, argument and stored value:

  | Function | Runs | Blocks reached | Differences |
  |---|---|---|---|
  | `_MI_SYS_DEBUG_Dump_ChnPassPerfStatic` | 9000 | all | none |
  | `_MI_SYS_KickOff_InputTask` | 26000 | 199 of 206 | none |
  | `MI_SYS_IMPL_DequeueInputOutputTasks` | 61000 | 312 of 321 | none |
  | `_MI_SYS_IMPL_PrepareOutputTaskBuf` | 81000 | 218 of 228 | one, fixed |

  Not reached: debug messages and their checks of file and function name, the
  `BUG` behind them, and in `KickOff_InputTask` the place that takes a pass off
  the list of later barriers; these were compared by reading. Of 60 changes
  planted in `KickOff_InputTask` the kept inputs noticed 42, in
  `DequeueInputOutputTasks` 56 of 60, in `PrepareOutputTaskBuf` 47 of 50.
  The difference found: alignment and clear flag of a bound input were also used
  when that input skips the frame because of its frame rate.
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
  - With 4 and 16 channels bytes of a buffer outside the picture differ now
    and then, also between two runs of SigmaStar's modules.
    Stepping a paused window gives the old picture now and then, with
    SigmaStar's modules as often (2 of 33 runs, 1 of 32 here).
  - Scaling (`mi_divp`): the crop registers 0x123a 0x60 to 0x64, and with them
    some pictures, follow what the stack held, because the driver never clears
    its "crop" switch ([mi_divp.md](mi_divp.md)). So they change with the
    compiler of mi_sys. Built with GCC 8.2.1 the result is the same as with
    SigmaStar's modules.

## Newer SigmaStar versions

The source follows the NVR SDK of 2020-03. It was compared with the SDKs of 2020-07
and 2020-12 and with SigmaStar's modules of 2022/2023 (mi_sys of 2023-03). Programs
built for 2020-03 see no change in ioctls, structures or prototypes; whatever grew
got a new name. libmi_common, cam_os_wrapper and cam_fs_wrapper of 2020-12 have the
same machine code as those of 2020-03, libmi_sys differs in line numbers only.

### Taken

From 2020-12:

- `mi_sys_FreeMMAPReservedArea`: a module can give a memory area that was reserved
  at boot back to the kernel.
- The visible window (`stContentCropWindow`) of a picture that a program injects
  reaches the receiver. A window that is empty or not inside the picture is ignored,
  older programs may leave anything there.
- Private pools are made in a normal heap also when there is an MMU heap.
- Work buffers of the decoder come from the end of the heap.
- The first slice of a buffer in the MMU heap is not longer than the buffer.
- A metadata buffer keeps its kernel address after a program's mapping is undone.
- An input port without a peer in a bind list is reported, it was a `BUG`.
- Times in buffer dumps and the log are monotonic; the dump of all modules goes to
  `/tmp`.

From 2022/2023:

- Frame rate control per port: `mi_sys_frc_impl.c`. A bind with two frame rates skips
  pictures as before. With a source rate of -1 the clock decides, and only the
  destination rate counts. The measured rates are kept for asked and for delivered
  pictures. `echo debug_frc ... > /proc/mi_modules/mi_sys/mi_sys0` prints them.
  `mi_sys_SetOutputPortBufForceAlloc` lets one picture through although the ratio
  would skip it. SigmaStar tells a driver about new rates by a new member in the
  middle of `mi_sys_DevPassOpsInfo_t`; here the driver registers a function with
  `mi_sys_SetCusFrcChangedCallback`, the structure stays as it was.
- `mi_sys_BlockingDisableInputPort`, `mi_sys_BlockingDisableOutputPort`: close a port
  and wait until the driver has given back its buffers.
  `au16OutputPortBufHoldByDrv` of `mi_sys_GetChnBufInfo`, always 0 before, counts them.
- Parameter `flushtask` (0): with 1 a closed or unbound port waits for the tasks that
  are under way.
- Memory of `MI_SYS_MMA_Alloc` is freed when the program that asked for it ends,
  killed or not. **This is a change for programs**: a block can not be left behind for
  another program any more. `MI_SYS_Exit` alone frees nothing. SigmaStar goes by the
  process number; here the block belongs to the open device, so that a second
  connection of the same process does not free it.
- Pictures that a program took with `MI_SYS_ChnOutputPortGetBuf` or
  `MI_SYS_ChnInputPortGetBuf` and did not give back return when it ends. Before, they
  were lost until the port closed: a program killed with two pictures in its hands left
  an output port of user depth 2 without pictures for every program after it, and an
  input port was full after three. They belong to the open device, as the memory does.
- `MI_SYS_BufBlitPa` keeps to the height of the windows and copies NV12, NV16 and
  uncompressed Bayer pictures.

### Not taken

From 2020-12:

- A writer that waits for the lock of the bind graph stops new readers. Tried
  before, with a limit of 50 ms: the decoders got slower after a restart. What it was
  for is solved in another way, see "Dark windows after a restart".
- Other thresholds for a few debug messages.

From 2022/2023:

- With a frame rate ratio the output buffer is always allocated and the picture is
  dropped when it is handed on: the hardware then works for nothing.
- Ioctl 39 `FreeUserAllocBuf`: frees the blocks of every program that runs, and the
  number belongs to `PrivateDevChnHeapAlloc`. Blocks go with their program now.
- Private pools that go with the process number of the program that made them: a pool may be in use by the channels of another program. A pool
  stays until it is taken away, as in 2020-03.
- Used and highest memory for each module and channel in the heap listing: only
  counts, and every allocation has to carry a coded name for it.
- A forced cache flush of the whole picture each time a program gets or returns one.
  The flags of the call decide, as in 2020-03; the picture was flushed when it was
  given back last.
- The next channel for an asynchronous output is chosen by mi_sys instead of by the
  driver: needs another prototype of `OnPollingAsyncOutputTaskConfig`.
- `mi_sys_ringpool_ReleaseHeadRecord` frees all records of a picture: changes the
  meaning of an export that no module uses.
- Two checks of the bind graph that stop the kernel, and a bind within one channel
  that is no longer refused.
- Calls without the pass number, four output ports for each pass instead of five,
  other layouts of `mi_sys_ChnBufInfo_t` and `mi_sys_DevPassOpsInfo_t`, no metadata
  buffers, no UYVY, YVYU and VYUY: these would break modules and programs of 2020-03.
  **The numbers of the pixel formats after `YUV_MST_420` are three lower there.**
- Command buffers in fixed areas of the memory map: depends on the kernel and the
  memory map of those devices.

Already here before: the wait for the configuration tool at load, the client number
of the copy engine with the MMU in `MI_SYS_MemcpyPa`, the lock between closing a port
and a picture that arrives, `fput` in `MI_SYS_CloseFd`.

## Which program sees a module start and stop

`MI_DEVICE_Open` and `MI_DEVICE_Release` call a module's `connected` and
`disconnected` in one of two ways. A module chooses with `.minor` in its device
before `MI_DEVICE_Register()`:

- `MI_DEVICE_EVERY_CLIENT`: every open and every close, each with its own client.
  The module counts itself: mi_sys, mi_ai, mi_ao, mi_venc, mi_ipu.
- anything else: the first open and the last close, under a lock of the device:
  mi_disp, mi_vdec, mi_divp, mi_gfx, mi_panel.

## Bugs of the original

"QEMU": the test crashes or fails with SigmaStar's modules and passes now.
"Reading": the path was not reached in a test.

### Fixed

| Where | What went wrong | Shown by |
|---|---|---|
| `MI_DEVICE_Ioctl` | empty entries of the command table were called (mi_ipu 0, 1, 4, 5, mi_disp 12): now `EIO` | QEMU (mi_disp) |
| `MI_DEVICE_Ioctl` | failed copies from and to the program were ignored, a missing or short argument let the handler read a NULL pointer or behind the buffer: now `EFAULT`, `EINVAL` for a command that carries an argument and comes without one, and the handler always gets a cleared buffer of at least 4096 bytes and of the size in the command (the largest structure has 2060). Only `MI_GFX_Open`, `MI_GFX_Close` and `MI_PANEL_DeInit` send no argument, their commands are defined without one | QEMU, all calls in SigmaStar's libraries read |
| `MI_DEVICE_Open`, `MI_DEVICE_Release` | the first program that closed mi_disp took it from all others; an open could run against a close | QEMU |
| `MI_DEVICE_Open` | a minor number that nobody registered used the list head as a device: now `ENODEV` | QEMU |
| `debug_file_write`, `debug_func_write` | wrote as many bytes as the caller said into 256 | QEMU |
| mi_common | loaded "successfully" without `/proc/mi_modules` | reading |
| `MI_SYS_Exit` | without an `Init` before it, it took the heaps from the other modules, `BUG`: now `MI_ERR_SYS_NOT_INIT` | QEMU |
| `poll.c` | `/dev/mi_poll` used any value from a program as a kernel pointer, `poll()` without the ioctl a NULL pointer, `MI_SYS_CloseFd()` the private pointer of any file. The value is now looked up among the handles given out; a handle lives until its last file is closed | QEMU |
| `poll.c` | giving back the poll handle twice for one file took the reference of another file, which then got only errors | reading |
| `MI_SYS_IOCTL_MmaAlloc` | the address of the buffer name went into the argument that is copied back: a program learned a kernel address | reading |
| `mi_module.h` | the proc files of a module that could not be registered stayed and pointed into memory that was gone | reading |
| `GetBindbyDest`, `ChnOutputPortGetBuf`, `MmaAlloc`, `MmaFree`, `MemsetPa`, `MemcpyPa`, `BufFill`, `BufBlit`, private heaps | `BUG` or oops with an unbound port, a missing channel, size or address 0, an unknown heap or module: now the errors of the interface | QEMU |
| `MI_SYS_IMPL_GetChnBufInfo` | `BUG` with a missing channel, which a program could reach through `MI_VENC_Query` | reading |
| `ChnOutputPortPutBuf`, `ChnInputPortPutBuf`, `InjectBuf` | took any number for a buffer handle; `bDropBuf` left the freed handle in the list; closing a port walked the list without its lock | QEMU |
| `mi_sys_meta_impl.c` | freed its pages by the address of `struct page` | reading |
| `mi_sys_userdev_mmap`, `mi_sys_buf_mgr_user_map` | after a failed mapping the lock stayed held and the next map waited for ever | reading |
| `_mi_sys_clear_padding` | padding on the right and the corner below it was cleared only in part; packed formats were filled in the picture and behind the buffer; without mi_gfx it wrote outside the mapping | QEMU, every byte, 7 formats, 5 sizes, with and without mi_gfx |
| `_mi_sys_clear_padding`, `MI_SYS_IMPL_Gfx_Ops_Callback` | after mi_gfx was unloaded the next buffer with padding stopped the kernel, after a reload mi_gfx was not opened again: now the processor clears the padding while mi_gfx is away, and the unload waits for a fill in progress | QEMU, unloaded and loaded twice |
| `_mi_sys_QuickClearBuf` | the results of the fill and of the wait were ignored, the buffer was handed on while its padding was still being drawn: now it waits again for one second at most, then the processor clears the padding | QEMU, with a replacement for mi_gfx that is late, never ready or refuses |
| `parse_miuprotect_file` | only an empty file was refused; after a read error the first default client was replaced by 0 | reading |
| `MI_COMMON_PollDetach` | took the lock of a handle that a closing program could free at that moment; exported, so that other modules can wait for a poll before they free a channel | reading |
| `_MI_SYS_IMPL_SWDMAPinonBind_ProcFunc` | frames for a new bind were dropped until a worker had given the bind its type, and the worker waited up to two seconds for the graph's write lock: a window stayed dark when only a few pictures followed a restart. Frames for a bind that always becomes asynchronous (mi_disp) are now queued at once | QEMU, see below |
| `_MI_SYS_Deliate_InferenceTree_Select_One_SelfBarrierPass` | the inner loop counted the wrong variable | reading |
| `mi_sys_SetMiuProtect`, `parse_miuprotect_file`, `miu_protect_write` | a range that is not in the list, a wrong block number, a moved pointer freed, a text without its end | reading |
| `_MI_SYS_IMPL_Drv_Proc_Exit` | two proc files stayed after unload | reading |
| `MI_SYS_IMPL_UnRegisterDev`, `_MI_SYS_IMPL_DeInitOutputPort`, `_MI_SYS_IMPL_OnAllocationFreeCB` | a device was freed while another one was giving its picture back: NULL pointer at 0x583 in `CamOsTcondSignalAll` at the end of a program with 16 cameras; a picture given back later was counted for the device that had got the memory | QEMU, see "Pictures that outlive their device" |
| `ChnOutputPortGetBuf`, `ChnOutputPortPutBuf`, `ChnInputPortPutBuf`, `InjectBuf`, `_MI_SYS_IMPL_DeInitInputPort`, `_MI_SYS_IMPL_DeInitOutputPort` | a program gave a picture back while the device was unregistered: `BUG`, or the port was freed under the call. Unregistering now waits for these calls | QEMU (`ChnOutputPortPutBuf`), the others by reading |
| `_MI_SYS_CreateThread`, `MI_SYS_IMPL_RegisterDev`, `_MI_SYS_LOG_IMPL_LogUdiskInit` | a program was killed while a module made its device: `kthread_run` failed, `CamOsThreadCreate` of the kernel used the error as a pointer, NULL pointer at 0x30 in `_sched_setscheduler` or `set_user_nice`. Threads are now made in a worker of the kernel, which gets no signals; without memory `RegisterDev` gives everything back and returns NULL | QEMU |
| `ChnInputPortGetBuf`, `_MI_SYS_IMPL_DeInitInputPort` | a program waited for room in an input port while the device was unregistered: `BUG` 1171 and 4711. Closing ends the wait, the call returns `MI_ERR_SYS_NOBUF` | QEMU, see "Calls that meet a closing device" |
| `ChnInputPortGetBuf` | the wait held the lock of all mi_sys ioctls, other calls stood still for up to the caller's timeout; a killed program stayed until the timeout ended | QEMU: 3752 ms before, 2 ms now |
| `BindChnPort`, `BindChnPort2`, `UnBindChnPort`, `GetBindbyDest`, `MI_SYS_IMPL_UnRegisterDev` | a port was freed while a program bound or unbound it, or while the device at the other end went too | QEMU, `GetBindbyDest` by reading |
| `SetChnOutputPortDepth`, `GetChnOutputPortDepth`, `GetPollData` | the same for the depth and the poll handle of an output port | QEMU (`GetPollData`), the others by reading |
| `mi_sys_mma_allocator_free_allocation`, `mi_sys_buf_mgr_user_map` | a program's mapping of a buffer that somebody else gave back stayed in the table and was taken for the mapping of the next buffer: `BUG` 1451, or the wrong memory | QEMU |
| `MI_SYS_BufBlitPa` | the height of the windows was not looked at: everything below the window was overwritten down to the end of the smaller picture | QEMU, every byte |
| `mi_sys_inferenceGraph.c` | reading the graph took the two graph locks in the other order than the worker | reading |
| text written to a file in `/proc/mi_modules` | lengths, numbers and addresses in it were taken as they came | QEMU, see "Text written to a proc file" |
| `_MI_SYS_IMPL_Proc_RemoveDev` | with two buffer dumps running on a device only one was told to stop when the device was closed: the close waited for ever | QEMU |
| `_MI_SYS_IMPL_Proc_RemoveDev` | it removed the device's file under the lock that a command written to the file needs, and under that of the device list: both hung for ever, with every later open and close of a device | QEMU |
| `_MI_SYS_IMPL_Common_RegProc` | a device's file could be used before its device was set: a command or a read in that moment used the freed device that had the place before | QEMU: kernel oops |
| unloading `mi_sys` | nothing gave back what loading had set up: the log thread `mi_log`, the files in `/proc`, the heaps, the callback of the MMU interrupt and `/dev/mi_poll` stayed, and the kernel stopped when the thread woke up. `_MI_SYS_IMPL_Drv_Proc_Exit` was never called and would have removed a folder of mi_common. Now everything goes, the command queue buffer in open_mhal.ko too | QEMU: crashed, also with SigmaStar's modules; now all modules unload and load again three times, also after use and after a program was killed |
| `MI_DEVICE_Open` | a module could be unloaded while a program had its device open | QEMU: kernel oops, now `rmmod` is refused |
| `_mi_sys_try_unmap_usr_map`, `mi_sys_userdev_mmap`, `mi_sys_buf_mgr_user_map` | the record of a mapping was used after its lock had been released; two threads that mapped one buffer at the same time were a `BUG` | reading |
| `MI_SYS_IMPL_Mmap` | a mapping that failed was reported as success, with address 0 | reading |

The emulator used for the tests treats 8 bit surfaces of mi_gfx as 16 bit ones;
the padding test ran with that corrected.

### Pictures that outlive their device

A picture of an output port pointed to the port itself, and nobody counted the
pictures that other devices still had when the device was unregistered. mi_disp
keeps the picture on the screen and gives it back from its own thread, so
mi_vdec could be freed in the middle of that. SigmaStar's module has the same
fault; its message "maybe you meet race condition between dev unregister & buf
release" is about it, but the test before the message reads freed memory.

Now every picture has a small record that names the port. Unregistering clears
the port in the records of the pictures that are out, and waits only for a
give-back that is already running. A picture that comes later is freed and
touches nothing of the old device; its memory pool is kept by its own count. No
picture has to come back first, so mi_disp may hold the last one as long as it
likes. This covers every module that hands on pictures, because all of them
give back through mi_sys.

The input side has no such case: a picture in an input port is held by the
port's own device only, whose threads are stopped first, and the queues are
emptied before the port is freed.

Two tests make the give-back last longer: a device of a test module, and
mi_vdec with 16 cameras where mi_disp's give-back takes 100 ms more once the
channel is closed. Both stop SigmaStar's module and every earlier state of this
one with the same address, and pass now.

### Calls that meet a closing device

The calls of a program look a port up and use it. Three rules keep the port
until they have finished:

- The picture, depth and poll calls hold `mi_sys_user_buf_rwsem` for reading.
  Unregistering takes the device out of the list first and then waits for them.
- `ChnInputPortGetBuf` lets go of all locks while it waits for room and enters
  itself in a list. Closing the port marks the entries, wakes the calls and
  waits until they have left. Afterwards a call looks the port up again. It
  wakes up every 100 ms at the latest, because the condition variable of the
  kernel can lose a wake-up when several programs wait, and to notice that its
  program was killed.
- Binding, unbinding and the end of a device exclude each other with
  `mi_sys_bind_mutex`, also while the modules' bind functions run. It is taken
  after the lock of the ioctls and before `mi_sys_user_buf_rwsem`.

Each case was forced with a device of a test module whose functions are slow.
SigmaStar's module and the state before stop, or free the port under the call;
only the bind case did not stop SigmaStar's module in three tries. The threads
were tried with a SIGKILL that is pending when the device is made, with both
kinds of priority, and with a build in which the first or the second thread can
not be made, 40 times: the next device starts, no proc entry stays.

A mapping that a program still has when its buffer is freed by somebody else
stays readable until the program unmaps it or ends; it no longer stands for
another buffer.

### Text written to a proc file

Every write handler of mi_sys and mi_common was gone through. "Stops" means that
SigmaStar's module, and this one before the change, stopped the kernel with it.
Only `mi_log_info` can be written by every user (mode 0666), the rest needs root.

| File below `/proc/mi_modules` | Text | Before | Now |
|---|---|---|---|
| `mi_log_info` | 128 bytes or more without a line end | stops: written behind the buffer on the stack | the first 128 bytes count, as before |
| | empty | one byte before the buffer was read | "string is unkown" |
| | level above 8 | written to the module, no name in the list (index behind the table) | "invalid value" |
| | reading it | the level file was opened for writing only, the list showed `208((null))` | shows the level |
| | reading and setting with modules loaded as `open_mi_<name>` | looked for `/sys/module/mi_<name>` only: always 2, nothing was set | tries `mi_<name>`, then `open_mi_<name>` |
| `common/memory_info` | no line end | stops: went on behind the text | the end of the text ends it |
| | a right line, with the shell | returned 7, so the shell wrote the rest once more and `total` became the end of its own digits | returns the length |
| | more than 24 map entries, a word that is no number | taken; anything, or an index behind the table, later | `EINVAL` |
| `common/mmap_info` | name of 32 bytes or more | stops | the first 31 count |
| | fewer than 8 numbers | the rest was whatever lay on the stack | 0 |
| | a read shorter than the line, or with a longer buffer | written behind the buffer; old kernel memory handed out | cut; zeros |
| `common/config_info` | an offset or length behind the 441896 bytes | read and written there | a read ends there, a write gets `EINVAL` |
| `common/pq_info`, `common/*_table` | bigger `rows x cols` than the table that is there | read behind the table | `EINVAL` until the new table is written |
| `mi_sys_mma/<heap>`, `mi_sys_mma/meta` | no line end | went on behind the text | ends there |
| | a long folder | the file name went over offset and length and the end of the block | "dir is too long" |
| | offset + length above 4 GB | passed the test | refused |
| `mi_sys_mma/<heap>` | length 0 | stops | refused |
| `mi_sys_mma/miu_protect` | fewer than 6 parameters | the missing ones were not set | "Too few arguments" |
| `mi_dump_buffer_delay_worker` | `force_stop_dump <number>` | stops: the number was used as an address | looked up in the list |
| `mi_<module>/mi_<module><n>` | more than 20 words | stops | refused, no command has so many |
| | an empty line | stops | nothing happens |
| | `dump_buffer` with `bufnum=4294967295` or `time=4294967295` | stops | refused |
| | `dump_buffer` with a folder of about 200 characters | stops with the first picture | the dump ends with an error |
| | `reset_counter cmdq <no number>` | an unset number was used | refused |

The parameter `default_config_path` was copied into 50 bytes; a longer path
stopped the kernel while mi_sys was loaded. It may have about 110 characters now,
a longer one is cut.

`debug_level`, `debug_file`, `debug_func`, `module_version_file` and
`mi_bufqueue_status` were right already. The commands that other modules add to
their files check their own words; mi_sys now sets the ones that are missing to
NULL.

### Dark windows after a restart

When all cameras are stopped and started at once, a new bind has no type
(`INFER_NONE`) until `_MI_SYS_Determine_InferenceRootPassWorker` has run. The
worker needs the graph's write lock, and the threads of the modules, mi_disp
first of all, keep it for reading. SigmaStar's module drops every frame for the
bind until then without a message. A window that gets no later frame stays dark;
with a stream that goes on the picture comes.

A pass with several inputs or without a command queue is always a root, and the
frame binds of a root always become `INFER_ASYNC`. For these the frame is now
queued like for any asynchronous bind, but until the bind has its type only the
newest one is kept: with more of them waiting the decoders run out of output
buffers. All other binds wait for the worker as before.

Each camera gets only a few pictures after the start; windows that are still dark
two seconds later, 12 starts for each row, H.264 / H.265:

| Dark windows with SigmaStar's module | 1 picture | 2 | 3 | 6 |
|---|---|---|---|---|
| 4 cameras, of 48 | 13 / 16 | 16 / 16 | 16 / 16 | 1 / 10 |
| 9 cameras, of 108 | 36 / 36 | 36 / 36 | 36 / 36 | 13 / 22 |
| 16 cameras, of 192 | 64 / 64 | 64 / 64 | 64 / 64 | 61 / 47 |

With this change no window was dark in any of these. With 12 pictures none is with
either module.

Pictures decoded when the 12th is sent, after the first, second and third start:

| | SigmaStar | With this change |
|---|---|---|
| 4 cameras, H.264 and H.265 | 44, 42, 44 | 44, 42, 44 |
| 9 cameras H.264 | 98, 83, 96 | 99, 88, 98 |
| 9 cameras H.265 | 87, 73, 88 | 87, 72, 85 |
| 16 cameras H.264 | 175, 158, 168 | 175, 162, 167 |
| 16 cameras H.265 | 159, 133, 140 | 158, 126, 135 |

With H.265 that is up to 5 % fewer after a restart; the rest comes 50 to 60 ms
later. The messages of the commits that made this change give larger numbers for
both. They come from an emulator whose decoder gave back one picture for all that
were in the buffer.

Tried and taken out, with that older emulator: letting new readers wait for the
worker. With 50 ms for each reader the decoders were much slower in the first second
after a restart; with one limit for all readers together (50, 20 or 10 ms) as many
windows stayed dark as before.

What is left: mi_disp drops a frame in `_MI_DISP_EnqueueInputTask` while the
window's old picture has not been given back. Not tried on a recorder.

### Kept

- `_MI_SYS_IMPL_BindChannelPort` hands the output device's private data to the
  input module's `OnGetInputPortBindCapability`: no module reads it.
- `MI_SYS_IMPL_UnRegisterDev` frees the device at once, and an interrupt that
  comes later uses it. The order in mi_disp and mi_vdec is what has to be right:
  first `free_irq()`, then unregister.
- The text of the input ports in `/proc/mi_modules` divides by numbers that can
  be zero: this processor gives 0, no crash.
- `MI_SYS_IMPL_GetChnPortFrameRate` looks a port up and uses it without holding
  it: nothing calls it.
- `mi_poll` has no owner for a handle: a program can use one that was given to
  another. The device is for root only.
- `MI_SYS_IMPL_Mmap` maps any physical address and `MI_SYS_SetReg` writes any
  register: that is the interface.
- `MI_SYSCFG_CmdqAllocateBuffer` multiplies the parameter `cmdQBufSize` itself by
  1024. It is read once, while mi_sys is loaded.
- The raw files in `common` do not move the file position: `cat` on them never
  ends. The tool that fills them gives the offset of each write itself.
- `mi_sys_buf_mgr.c`, `mi_sys_map_sg_table`, and `mi_sys_impl.c`,
  `MI_SYS_IMPL_Mmap`: look up and fill the area after the lock of the address
  space was released. It needs a program that unmaps in another thread at the
  same moment; no small change was found.
- `mi_sys_mma_heap_impl.c`: a request for exactly the free number of slices is
  refused; 8 bit Bayer frames get twice the memory; Bayer heights are rounded to
  the horizontal alignment. Changing it moves buffers of working programs.
- `_MI_SYS_IMPL_ConfigChnPortBufPrivateMMAHeap` returns success when the
  allocator could not be made; a new private heap does not reach an output port
  that already exists. `_MI_SYS_IMPL_MmaHeapExit` removes the first heap only.
  No crash follows.
- The results of some vmap calls are not checked. Not reached.
- `MI_SYS_IMPL_FlushRingOutputBuf` can wait for ever; ring binding delivers no
  buffers on this chip.
- `mi_sys_internal_ring_pool_utility.c`: freeing the oldest record does not move
  the end of the used part; lists are checked with `BUG_ON`.
- `MI_SYS_IMPL_ExitSYSForce` is not used. `mi_sys_buf_mgr_user_unmap` always
  returns 0.
- `init_glob_miu_kranges` clears 4 bytes of an array; its memory is zero anyway.
- `_MI_SYS_DEBUG_GetChnPassFillColor` uses the blue part for green, too. A label
  reads `SW_LOW_LATENCAY`.
- `process_init` waits up to 2 seconds for a program that did not disconnect.
