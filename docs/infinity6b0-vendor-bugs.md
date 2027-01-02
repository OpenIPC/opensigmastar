# Infinity6b0: SigmaStar bugs found

Bugs found in SigmaStar's infinity6b0 modules while rebuilding them from
source. The sources in `kernel/infinity6b0` are a faithful rebuild. What a program
could do to the kernel or to another program, and some hangs, are
[fixed](#fixed); **the bugs in the tables after that are still there**
(status: open).

Paths are relative to `kernel/infinity6b0`; `mhal/.../` stands for
`mhal/chip_common/`.

Severity:

- high: a crash, a stuck kernel, memory overwritten from user input, or
  hardware set up wrongly
- medium: a failure path, a wrong index or a wrong result that needs an
  unusual call, a failed allocation or a rare setting
- low: wrong texts, missing log arguments, misleading results

Evidence:

- run (camera): the failure was seen on an SSC331 camera with SigmaStar's own
  modules and with these
- run (QEMU): the failure was seen with SigmaStar's own modules in QEMU
- run (emulator): the failure was seen when SigmaStar's compiled function was
  run in a CPU emulator with chosen inputs
- read: found by reading the code; the failure itself was not triggered

## Fixed

"QEMU": the test crashes or fails with the modules as they were and passes now.
"Reading": the path was not reached in a test.

| Where | What went wrong | Shown by |
|---|---|---|
| `mi_common` `MI_DEVICE_Open`, `MI_DEVICE_Release` | each open of `/dev/mi_*` set the module up again and each close took it down: a second program that only opened mi_ai, mi_ao, mi_venc or mi_rgn stopped the first. The open files are counted now; the last close takes the module down. Channels that a program leaves behind stay until then | QEMU |
| `MI_DEVICE_Ioctl` | a short argument let the module read and write behind its buffer, and commands that only read returned old kernel memory; failed copies were ignored. The buffer is cleared and never smaller than the largest argument, the program gets back only as much as it asked for | QEMU, all commands of 9 modules with sizes 0, 4, 8, -1 and 2 GB |
| `MI_DEVICE_Open` | a minor number without a module used the list head as a device | reading |
| `debug_file_write`, `debug_func_write`, `vpeproc_file_write`, `_MI_SYS_IMPL_FreeMmaHeap_write`, `MI_SYS_LOG_IMPL_ProcWrite` | text written to files in `/proc` ran over its buffer | QEMU (`debug_func`), the others by reading |
| `_MI_SYS_IMPL_ParseStringsStart` | more than 20 words in a command ran over the stack | reading |
| `_MI_SYS_IMPL_Proc_RemoveDev`, `_MI_SYS_IMPL_Common_RegProc` | closing a device hung for ever while a command was written to its file, or with two buffer dumps running; the file could be used before its device was set | reading |
| `MI_SYS_ChnOutputPortPutBuf`, `ChnInputPortPutBuf`, `ChnPortInjectBuf`, `ChnDupBufHandle` | a buffer handle is a kernel address and was used as the program gave it: a wrong one or one given back twice was an oops. The value is the same as before, but it must be one that was handed out | QEMU |
| `poll.c` | `/dev/mi_poll` used any value as a kernel pointer, and `poll()` the freed handle of a channel that was closed. A handle lives until its last file is closed | QEMU |
| `poll.c` | giving back the poll handle twice for one file took the reference of another file, which then got only errors | reading |
| `MI_VPE_IMPL_GetIspApiData` | a request that failed returned data of an earlier one, also of another program | reading |
| `MI_DEVICE_Open` | a module could be unloaded while a program had its device open, and the program went on in memory that was gone | QEMU |
| `mi_module.h`, `poll.c` | a module whose device could not be registered left its files in `/proc`, and `mi_sys` left `/dev/mi_poll` when it was unloaded: both pointed into a module that was gone | reading |
| unloading `mi_sys` | loading took a reference that unloading never gave back, so nothing was cleaned up: the log thread `mi_log` went on in memory that was gone, and the kernel stopped. The files in `/proc`, the heaps and the memory shrinker stayed too | QEMU: all modules but `mhal` unload and load again three times |
| `MI_COMMON_UnloadDebugFile` | for a name that was not found it released another lock than it had taken: the next user waited for ever | reading |
| `_mi_sys_try_unmap_usr_map`, `mi_sys_userdev_mmap`, `MI_SYS_IMPL_Mmap` | the record of a mapping was used after its lock had been released; two threads that mapped one buffer at once were a `BUG`; a failed mapping was reported as success | reading |
| `MI_IMPL_DIVP_DestroyChn` | a task that had not ended when its channel was destroyed stayed in the count of working tasks, and no channel got a picture any more | reading |
| `MI_VENC_IMPL_InsertUserData` | data that could not be read was taken as zeros and reported as success | QEMU on infinity6e |
| `_MI_VENC_OnDumpOutPortAttr` and the other reports of `mi_venc` | reading the files in `/proc` while a channel was destroyed was an oops | QEMU |
| `_MI_DIVP_OnDumpOutPortAttr` and the other reports of `mi_divp` | reading the files in `/proc` while a channel was destroyed used its memory after it was freed | QEMU on infinity2m |
| `_MI_VENC_MapMemToFile` | a debug dump whose file did not open left the address limit of the kernel set, and one that could not be written never ended | reading |
| `_MI_AI_DeInitHwTimer` | the timer of `TriggerInterval` went on without anybody to handle its interrupt | reading |
| `DrvAudOpenDma`, `DrvDispCtxInit`, `DrvPnlCtxInit`, `isp_fwrite` (`isp_isr`) | memory and interrupts of a failed start were lost, and the next call used the missing parts; the interrupt of the debug command was not given back | reading |
| `mload_fwrite`, `sensorif_fwrite`, `vif_fwrite`, `isp_fwrite` | the text of a debug command had no end and no limit, and an empty one was used unset | reading |
| `MI_SYS_ChnOutputPortGetBuf`, `GetBindbyDest`, `Va2Pa`, `Munmap`, `FlushInvCache`, `MMA_Alloc`, `MMA_Free`, `PrivateDevChnHeapAlloc` | `BUG` or oops for a missing port, a port that is not bound, an address that is not mapped, size 0, or a wrong module | QEMU, `FlushInvCache`, `MMA_Alloc` and `MMA_Free` by reading |
| `MI_SYS_LOG_IMPL_PrintLog`, `_MI_SHADOW_OnDumpDevAttr` | a finished text was used as the format string: a memory heap name with `%s` or `%n` from a program made the kernel read or write at stray addresses | QEMU |
| `MI_SYS_MemsetPa`, `MemcpyPa`, `BufFillPa`, `BufBlitPa` | `BUG` for an address, a stride or a length of 0 | QEMU (`MemsetPa`), the others by reading |
| `MI_SYS_BufBlitPa` | the height of the rectangles was not looked at: everything down to the end of the smaller picture was copied | reading |
| `MI_SYS_Mmap` | hung in a program that had called `mlockall(MCL_FUTURE)` | QEMU |
| `MI_SYS_ChnInputPortGetBuf` | the wait for a buffer held the lock of all mi_sys calls, so other programs stood still for up to the caller's timeout | QEMU |
| `MI_SYS_IMPL_UnRegisterDev` | a picture pointed to the port it came from: when another device gave it back after the port's device was closed, freed memory was used | reading |
| `_MI_SYS_CreateThread` | a program killed while its module made a device ran into a NULL pointer or a `BUG`: a kernel thread can not be made then. A worker of the kernel makes them now | QEMU |
| `MI_AO_IMPL_SendFrame`, `MI_AO_IMPL_UpdateQueueStatus`, `MI_AI_IMPL_SetExtAecChn`, `MI_AI_IMPL_MuteChn` | device and channel were not checked; the data was copied before its length was compared with the buffer; a program could name an address of the kernel | QEMU (`SendFrame`), the others by reading |
| `MI_VIF_IMPL_SetDev2SnrPadMux`, `_MI_VIF_DestroyDevice` | the length of the map was not checked; the timer of the start ran on after the device was gone | reading |
| `MI_VPE_IMPL_GetIspApiData`, `SetIspApiData`, `Alloc_IspDataBuf`, `DeInit` | sizes were not checked against the 80 KB buffer; two programs with a buffer at the same address were a `BUG`; the clean-up missed buffers | reading |
| `MI_VPE_CHECK_CHNID`, `MI_VPE_IMPL_LDCSetViewConfig` | channel 2 of 2 passed; a wrong kind of buffer was a `BUG` | reading |
| `MI_SNR_IMPL_CustFunction` | a size for which there is no memory was a `BUG`, data that could not be read went to the sensor driver | QEMU |
| `ispmid_ioctl`, `isp_ioctl`, `CameraCapture3AStatistic`, `MI_ISP_API_EXCUTE_CMD`, `MI_ISP_ALGO_API_CmdLoadBinFile` | an address that could not be read was a `BUG`; the 3A statistics were written to any address; more than 6 parameters ran over the stack; a wrong key was an endless loop | reading |

## Open

Not in the tables: `MI_AI_DeInitDev` and the other explicit DeInit calls take a module down for all programs, not only for the caller.

Totals: high 25, medium 122, low 57; 7 of 204 proven by a run.
One entry can cover several functions with the same fault.

## High

| File | Function | Problem | Evidence |
|---|---|---|---|
| `mhal/.../ispmid/src/common/mhal_vpe_isp.c` | `MHalVpeIspProcess` | with VPE in memory mode the instance is NULL after "Input Data Empty" and is dereferenced: kernel oops | run (QEMU) |
| `mhal/.../ispalgo/hal/infinity6b0/src/camalgo/iq_api.c` | `pIQ_Cali_LSC_Apply`, `pIQ_Cali_ALSC_Apply` | more than 3 colour temperatures in the calibration data are only logged; the 3-byte flag array on the stack is then overrun | run (emulator) |
| `mi_sys/mi_syscfg_config.c` | `MI_SYSCFG_ConfigGet` | reading `/proc/mi_modules/common/config_info` when no configuration was loaded copies from a bad address: kernel oops | run (QEMU) |
| `mi_vpe/mi_vpe_impl.c` | `_MI_VPE_WriteOutTaskFile` | an unknown pass id leaves the port debug pointer NULL and the dump counter is decremented through it | run (emulator) |
| `mhal/.../vpe/hal/infinity6b0/scl/src/hal_scl.c` | `HalSclHwClose` | after a memory-fed channel was closed with its frames still pending, the next sensor channel in the same boot stops the kernel: the scaler writes to address 0 and the memory protection interrupt is a `BUG`. The panic was seen on a camera, with YUV 4:2:0 and 4:2:2 input alike; why those frames never finish is not known, and it may be the test program's set-up. The cause of the write is from reading: the function clears only the DMA enable bit and leaves the frame write armed (bit 6 of 0x121302, 0x121308 or 0x121402, and 0x1211b6); the reset request for the last channel (`_HalSclGetSwResetCfg`) does nothing; `HalUtilityDeInit` restores the buffer addresses saved at the start; `HalSclHwChanOpen` then enables the DMA before the first buffer address is set. Proposed fix, not tested: clear the armed bits here too and pulse the scaler reset 0x121802, as the driver does itself after the first sensor frame | run (camera) |
| `mhal/.../divp/drv/src/linux/divp_proc.c` | `DivpDumpHvspProcWrite` | the full user count is copied into `pvHvspFilter` and the allocation is not checked | read |
| `mhal/.../venc/hal/i6b0/jpe/sstar_v2/src/hal_jpe_ops.c` | `_JpeSetInBuf` | `break` missing in the YUYV handshake/ring case: it falls into the IMI case, which zeroes the buffer addresses and the ring start and height just set | read |
| `mhal/.../csi/hal/infinity6b0/src/hal_csi.c` | `HalCsiAna_SetHsRxData` | channel 0 writes `reg_ds_pol_ch0` instead of `reg_sw_hsrx_en_ch0` | read |
| `mhal/.../vpe/hal/infinity6b0/scl/src/hal_scl.c` | `HalSclHwDeInit` | the register address is 1 instead of 0x1210be, so the write goes to a wrong register | read |
| `mi_rgn/mi_rgn_impl.c` | `mi_rgn_NotifyFrameDone` | when `fpDone` fails the function returns without `CamOsTsemUp`: the next caller blocks for ever | read |
| `mhal/.../ispmid/src/common/libcamera.c` | `CameraRawFetchTrigger` | an unknown node returns with the global mutex held | read |
| `mhal/.../sensorif/drv/src/common/drv_sensor_if.c` | `DrvSensorInit` | a failing sensor init returns with the mutex held | read |
| `mi_venc/mi_venc_impl.c` | `MI_VENC_IMPL_CreateChn` | the task pool allocation is not checked, and a failing `_MI_VENC_ConfigVeAttr` ups `semLock` without having taken it and leaves the instance | read |
| `mi_divp/mi_divp_impl.c` | `MI_IMPL_DIVP_StretchBuf` | without a scaler channel the common exit writes through the NULL `pstChnRes` | read |
| `mi_venc/mi_venc_impl.c` | `_MI_VENC_ValidateResolution` | logs "NULL device" and then dereferences it | read |
| `mi_vif/mi_vif_impl.c` | `_MI_VIF_SetDevInitAtom`, `_MI_VIF_ProcDumpFrame` | the channel and port indexes and the 32-byte path (`strcpy`) of the proc commands are not checked | read |
| `mhal/.../ispmid/src/linux/libcamera_module.c` | `ispmid_fwrite` | `vmalloc` result not checked, `sscanf` "%s" without limits into `cmd[32]` and `g_IspRoot`, text not NUL-terminated | read |
| `mhal/.../vif/drv/src/common/vif_ut.c` | `DrvVifUt` | `sscanf` "%s" without limits into the command and file name buffers; autotest does not check its allocation and divides by the user's fps | read |
| `mi_sys/mi_syscfg_config.c` | `MI_SYSCFG_ConfigSet` | `memcpy` into `_stConfig` with unchecked offset and length | read |
| `mi_sys/mi_sys_buf_mgr.c` | `mi_sys_check_page_range_mapable` | every page that is not RAM is accepted, so a caller with access to the device can map registers and other physical addresses that belong to no MI buffer. It stays: programs map registers this way, and give physical addresses to `MI_SYS_MemcpyPa` and the like. Only trusted programs should get at `/dev/mi_*` | read |
| `mhal/.../venc/drv/common/linux/drv_venc_sys.c` | `venc_sys_clock_get` | loops for ever when `CamClkRoundRate` returns 1 or less; the PLL parent and `venc_dev->clocks` are used before their NULL checks | read |
| `mhal/.../ispalgo/drv/src/camalgo/drv_cam_autoexposure.c` | `pAE_StrategyEX_GetCntPcntx10` | the 8-bit counter wraps when half the bright threshold is 0 or the dark one is 255 or more: endless loop | read |
| `mhal/.../ispmid/src/common/libcamera.c` | `CameraSetEarlyAeDone`, `CameraGetAeInitStatus` | `pChData` is indexed with the channel before the channel is checked; many other `Camera*` functions in this file do the same | read |
| `mhal/.../venc/hal/i6b0/jpe/sstar_v2/src/hal_jpe_ops.c` | `JpeOpsAcquire` | a failed allocation goes to the common error path, which dereferences the NULL result; its three logs lack the `%s` argument | read |
| `mhal/.../mload/drv/src/linux/mload_module.c` | `mload_fwrite` | a failed copy from user space returns 0, and `mload_auto_ut` goes on after "file open fail" | read |

## Medium

| File | Function | Problem | Evidence |
|---|---|---|---|
| `mi_common/device.c` | `MI_DEVICE_Register` | the minor number stays taken when the device node cannot be created | read |
| `mi_sys/drv_proc_ext_k.c` | `MI_SYS_IMPL_DumpChnCommonInfo` | the pass loop is bounded by the pass's input port number | read |
| `mi_sys/mi_sys_buf_mgr.c` | `_mi_calc_sys_frame_size` | 8-bit Bayer aligns the height with the horizontal alignment | read |
| `mi_sys/mi_sys_buf_mgr.c` | `_mi_clear_framebuf_pading_area` | with the GFX engine the surface height is only that of the padding rows, and the mapping covers `u16Height` rows while rows up to `u32YEnd` are cleared | read |
| `mi_sys/mi_sys_frc_impl.c` | `MI_SYS_IMPL_RcAcceptBufDispatch` | `pstInputPort->u32MagicNumber` is logged before the NULL check | read |
| `mi_sys/mi_sys_impl.c` | `MI_SYS_IMPL_GetChnPortFrameRate` | writes through the output pointers without a NULL check | read |
| `mi_sys/mi_sys_impl.c` | `_MI_SYS_IMPL_ConfigChnPortBufPrivateMMAHeap` | returns success when the heap cannot be created, and dereferences the allocator before its NULL check | read |
| `mi_sys/mi_sys_impl.c` | `MI_SYS_IMPL_BufFillPa` | YUV422 semi-planar only gives a warning, nothing is filled and success is returned | read |
| `mi_sys/mi_sys_impl.c` | `_MI_SYS_IMPL_BindChannelPort` | a failing `OnBind*` callback is called a second time and the result is ignored | read |
| `mi_sys/mi_sys_impl.c` | `MI_IMPL_KickOff_DevPassInputBufs` | `pstInputTask->pstChnPass` is used before the NULL check | read |
| `mi_sys/mi_sys_impl.c` | `_MI_SYS_IMPL_BuildChnInputTask` | the port count of `OnGetPassInputPortNum` is ignored | read |
| `mi_sys/mi_sys_impl.c` | `MI_SYS_IMPL_BindAllInnerPasses` | stops at the first pass whose `CheckPassSkipMode` asks for skipping, so later passes stay unbound | read |
| `mi_sys/mi_sys_impl.c` | `MI_SYS_IMPL_MmapBufToMultiUserVirAddr` | error paths free `phBufIdrData` with `CamOsMemRelease`, not the way it was allocated | read |
| `mi_sys/mi_sys_impl.c` | `MI_SYS_IMPL_MmaAlloc_Timeout` | sleeps in steps of about 10 ms only, so short timeouts are overrun | read |
| `mi_sys/mi_sys_impl.c` | `mi_sys_internal_main_worker_thread` | the channel pass of the new input task is used before the task is tested for NULL, so a failed allocation is a NULL dereference | read |
| `mi_sys/mi_sys_impl.c` | `MI_SYS_IMPL_DequeueInputOutputTasks` | a finished output task is appended to `output_finished_tasklist` after `output_task_semlock` was released, while the port code walks that list under the lock | read |
| `mi_sys/mi_sys_mma_heap_impl.c` | `mi_sys_mma_allocator_map_usr` | the `sg_table` leaks when the user mapping fails | read |
| `mi_sys/mi_sys_mma_miu_protect_impl.c` | `cpu_bus_addr_to_MiuOffset` | unknown addresses return index 0xff, which the callers use unchecked on `glob_miu_kranges` | read |
| `mi_sys/mi_syscfg_mmap.c` | `MI_SYSCFG_CmdqAllocateBuffer` | a kernel whose MMA heap is too small for the 256 KB command buffer stops in a `BUG` while `mi_sys` loads | run (QEMU) |
| `mi_sys/mi_syscfg_mmap.c` | `MI_SYSCFG_ShowMemory`, `MI_SYSCFG_ShowMmap` | `pq_info` and `mmap_info` print uninitialised kernel memory | run (QEMU) |
| `mi_sys/sys_ioctl.c` | `MI_SYS_IOCTL_Init`, `MI_SYS_IOCTL_Exit` | do nothing and return success | read |
| `mi_rgn/mi_rgn_drv.c` | `_mi_rgn_drv_adjust_buf_opt` | `pstUse` is dereferenced before its NULL check | read |
| `mi_rgn/mi_rgn_impl.c` | `MI_RGN_IMPL_Init` | a bad palette pointer returns after the device was registered, without unregistering it | read |
| `mi_rgn/mi_rgn_impl.c` | `_MI_RGN_IMPL_DumpRgnBufToFile`, `_MI_RGN_IMPL_DumpFrontBufToFile` | a failing map leaks the 256-byte name buffer; the front buffer dump uses its allocation unchecked | read |
| `mi_rgn/mi_rgn_impl.c` | `mi_rgn_Process` | the output port id indexes the one-entry mirror tables unchecked | read |
| `mi_ai/ai_api.c` | `MI_AI_GetFrame` | a failing map returns the physical buffer with `mi_sys_ChnOutputPortPutBuf` instead of `PutBufPa` | read |
| `mi_ai/ai_api.c` | `MI_AI_SetMute`, `MI_AI_DupChn` (for other modules) | device and channel index are not checked | read |
| `mi_ai/ai_api.c` | `MI_AI_GetFrame` | in queue mode mute clears only the data from channel 1 on, channel 0 stays audible | read |
| `mi_ai/mi_ai_impl.c` | `MI_AI_IMPL_SetVqeVolume` | the gain is stored at `astChanInfo[AiChn]`, but stereo parameters live at `AiChn * 2`; the text says 0 to 9 for line in, 0 to 7 is enforced | read |
| `mi_ai/mi_ai_impl.c` | `_MI_AI_EnqueueAsyncOutputTask`, `_MI_AI_DeinterleaveData` | the task and the device data are read before their NULL checks; planar stereo stores one sample before its bounds check | read |
| `mi_ai/mi_ai_impl.c` | `MI_AI_IMPL_Disable` | closes `astFile` without `IS_ERR` | read |
| `mi_ai/mi_ai_impl.c` | `_MI_AI_Init` | ignores failures of `MHAL_AUDIO_Init` and of the gain setting | read |
| `mi_ao/ao_api.c` | `MI_AO_SetChnParam` | no NULL check | read |
| `mi_ao/mi_ao_impl.c` | `_MI_AO_IMPL_AllocDmaBuffer`, `_MI_AO_IMPL_AllocTmpBuffer`, `_MI_AI_IMPL_AllocDmaBuffer` | when mapping a buffer from the mmap table fails, success is returned with a NULL mapping | read |
| `mi_ao/mi_ao_impl.c` | `MI_AO_IMPL_SendFrame` | `MHAL_AUDIO_StartPcmOut` is retried without a limit or a pause | read |
| `mi_ao/mi_ao_impl.c` | `_MI_AO_ProcDumpPcm`, `_MI_AI_ProcDumpPcm`, `_MI_AI_ProcDumpMhalChn` | the dump path is printed into 256 bytes unchecked, the `kstrtou32` result is ignored, and files opened before a later open failure are not closed | read |
| `mi_ao/mi_ao_impl.c` | `_MI_AO_IMPL_OnDumpDevAttr` | the device index is not checked | read |
| `mi_divp/mi_divp_impl.c` | `_MI_DIVP_DumpFrame` | a write failure leaves the file open and the buffer mapped | read |
| `mi_divp/mi_divp_impl.c` | `_MI_DIVP_DebugDumpFrame` | prints through `pstChnRes` even when it is NULL, `strcpy` into a 50-byte path and the channel index are unchecked | read |
| `mi_divp/mi_divp_impl.c` | `_MI_DIVP_StopOneChnl`, `_MI_DIVP_ProcessOneChnl` | go on with a NULL channel; the index is not checked | read |
| `mi_divp/mi_divp_impl.c` | `_MI_DIVP_EnqueueInputTask`, `_MI_DIVP_CheckOutputTaskStatus` | the task is read before its NULL check | read |
| `mi_divp/mi_divp_impl.c` | `_MI_DIVP_MultiStepProcessDramData` | the previous total is counted twice in `gu32TotalRequireTmpSize`, and a source wider than 2688 gives a ratio of 0 and a division by zero | read |
| `mi_divp/mi_divp_impl.c` | `MI_IMPL_DIVP_StopChn`, `MI_IMPL_DIVP_RefreshChn` | the channel index is not checked | read |
| `mi_divp/mi_divp_impl.c` | `_MI_DIVP_TransMiTnrLevelToHal` | noise reduction level HIGH is passed on as `E_MHAL_DIVP_TNR_LEVEL_NUM` | read |
| `mi_vif/mi_vif_impl.c` | `MI_VIF_IMPL_SetDevAttr`, `MI_VIF_IMPL_SetChnPortAttr` | the attributes are logged through the pointer before its NULL check, and the result of `_mi_vif_CheckDevAttr` is ignored | read |
| `mi_vif/mi_vif_impl.c` | `_MI_VIF_DestroyDevice` | a device that is already deinitialised hits a `BUG` | read |
| `mi_vif/mi_vif_impl.c` | `_MI_VIF_OnPollingAsyncOutputTaskConfigDev` | the configuration is written for the loop's channel while only the first channel's lock is held | read |
| `mi_vif/mi_vif_impl.c` | `_MI_VIF_OnDumpOutPortAttr` | `MHal_VIF_ChnQuery` and `MHal_VIF_SubChnQuery` get the channel index inside the device only | read |
| `mi_vpe/mi_vpe_impl.c` | `MI_VPE_IMPL_CallBackTask_Register` | an unsupported mode or interrupt type leaks the node, and the allocation is not checked; the callback is an address that the program gives, the kernel calls it | read |
| `mi_vpe/mi_vpe_impl.c` | `_MI_VPE_IspIsr` | the drop list loop increments its index twice, so only 4 of the 8 slots are used | read |
| `mi_vpe/mi_vpe_impl.c` | `_MI_VPE_Scl_Process` | after "get emi mem error" the NULL mmap entry is still dereferenced for the chroma address | read |
| `mi_vpe/mi_vpe_impl.c` | `_MI_VPE_CreateDevice` | goes on after `RegisterDev` fails; the sub SCL interrupt number is read but never requested | read |
| `mi_vpe/mi_vpe_impl.c` | `_MI_VPE_WriteInTaskFile` | input port 0 is dereferenced unchecked | read |
| `mi_vpe/mi_vpe_impl.c` | `_MI_SclReal_EnqueueInputTask` | the virtual port check uses `bEnable` of the last SCL port | read |
| `mi_vpe/mi_vpe_impl.c` | `_MI_VPE_DebugClearBuf` | always tests and changes channel 0, and reads `argv[5]` although 5 arguments are enough | read |
| `mi_vpe/mi_vpe_impl.c` | `_MI_VPE_DumpTaskFile`, `_MI_VPE_DebugSetProtectPort` | the length test `> 32` accepts 32 characters for a 32-byte path; the client id `strcpy` is unchecked | read |
| `mi_vpe/mi_vpe_impl.c` | `_MI_SclReal_DequeueOutputTask` | "atom==0" and "not created" leave the task counters raised | read |
| `mi_vpe/mi_vpe_impl.c` | `_MI_VPE_OnDumpOutPortAttr` | a NULL port debug pointer is used for an unknown pass id; "bindtype" prints the signal type | read |
| `mi_vpe/mi_vpe_impl.c` | `_MI_VPE_ProcSetFpsThreshold` | accepts port 4 of pass 0 and port 3 of pass 2, which do not exist | read |
| `mi_vpe/mi_vpe_impl.c` | `MI_VPE_IMPL_CreateChannel` | refuses LDC and a channel port mode at the start, so its LDC and frame SCL branches are dead; error exits after a partial creation leave SCL and ISP instances and counters set; the `pstIspAfInfo` allocation is unchecked | read |
| `mi_vpe/mi_vpe_impl.c` | `MI_VPE_IMPL_DestroyChannel` | `stIspIsr.u32ChnNum` is lowered only when the ISP port is enabled, although creation always raises it | read |
| `mi_vpe/mi_vpe_impl.c` | `MI_VPE_IMPL_SetChannelParam`, `MI_VPE_IMPL_SetPortMode`, `MI_VPE_IMPL_SetPortShowPosition` | the parameter is logged through its pointer before any check; `SetChannelParam` works on a channel that was not created | read |
| `mi_vpe/mi_vpe_impl.c` | `MI_VPE_IMPL_EnablePort`, `MI_VPE_IMPL_DisablePort` | a failing `mi_sys` call is a `BUG` | read |
| `mi_vpe/mi_vpe_impl.c` | `_MI_VpeLdc_EnqueueInputTask` | with `bClearInputBuffer` output port 0 is dereferenced unchecked, and the output is cleared instead of the input | read |
| `mi_vpe/mi_vpe_impl.c` | `MI_VPE_IMPL_LDCBegViewConfig`, `MI_VPE_IMPL_LDCSetViewConfig`, `MI_VPE_IMPL_LDCEndViewConfig` | no check of the channel index or that it exists | read |
| `mi_vpe/mi_vpe_impl.c` | `mi_vpe_earlyInitDevParam` | the command `inputalign` does not check the channel index | read |
| `mi_venc/mi_venc_impl.c` | `_MI_VENC_ChooseIP` | the device id stays uninitialised when the codec is not in the device table | read |
| `mi_venc/mi_venc_impl.c` | `_MI_VENC_OnPreProcessInputTask`, `_MI_VENC_EnqueueInputTask`, `_MI_VENC_BarrierInputTask`, `_MI_VENC_CheckInputTaskStatus`, `_MI_VENC_DequeueInputTask` | the channel is not checked for NULL or "created" | read |
| `mi_venc/mi_venc_impl.c` | `MI_VENC_IMPL_SetRoiCfg` | the alignment test joins the four values with `&&`: a region is refused only when all of them are unaligned; the texts for absolute and relative QP are swapped | read |
| `mi_venc/mi_venc_impl.c` | `_MI_VENC_DequeueInputTask` | on a stopped channel the drop path uses a NULL `pstTaskInfo` | read |
| `mi_venc/mi_venc_impl.c` | `_MI_VENC_GetChnResHandle` | an invalid channel id is a `BUG`; callers such as `MI_VENC_IMPL_AllocCustomMaps` do not check the id first | read |
| `mi_venc/mi_venc_impl.c` | `_MI_VENC_ReleaseRingPoolRecords`, `_MI_VENC_ProcShowOutInfo` | the ring pool handle is not checked | read |
| `mi_venc/mi_venc_impl.c` | `_MI_VENC_HandleIsr` | the dump record is allocated in the interrupt handler and used unchecked | read |
| `mi_venc/mi_venc_impl.c` | `_MI_VENC_ProcDumpDram` | "input yuv" maps physical address 0 with size 0 | read |
| `mi_venc/mi_venc_impl.c` | `MI_VENC_IMPL_StartRecvPicEx` | an invalid id returns "not started"; a missing input source, a ring height of 0 and a wrong ring mode return success | read |
| `mi_venc/mi_venc_impl.c` | `_MI_VENC_DebugSedInfo` | reads `argv[2]` and `argv[3]` without an `argc` check | read |
| `mhal/.../aio/drv/src/common/mhal_audio.c` | `MHAL_AUDIO_ConfigPcmIn`, `MHAL_AUDIO_ConfigPcmOut`, `MHAL_AUDIO_StartPcmIn`, `MHAL_AUDIO_StartPcmOut`, `MHAL_AUDIO_StopPcmIn`, `MHAL_AUDIO_StopPcmOut` | only the upper limit of the signed device id is checked | read |
| `mhal/.../csi/drv/src/linux/drv_csi_module.c` | `mstar_csi_init` | when the driver cannot be registered, a device number region is allocated and the driver is unregistered | read |
| `mhal/.../csi/hal/infinity6b0/src/hal_csi.c` | `HalCsiMac_HDRType` | the SONY case falls through into EMBEDDED_RAW8 | read |
| `mhal/.../disp/drv/disp/src/drv_disp_irq.c` | `DrvDispIrqEnable` | the result of `HalDispIrqIoCtl` is ignored | read |
| `mhal/.../disp/drv/disp/src/linux/disp_sysfs.c` | `DispPqStore` | the file name pointer is unset when `argc` is not 2 | read |
| `mhal/.../isp/drv/src/common/drv_isp.c` | `DrvIsp_3A_StatisticConfig` | the HAL handle is read through `handle` before its NULL check | read |
| `mhal/.../ispalgo/drv/src/camalgo/drv_cam_autoexposure.c` | `pAE_SetPlainExpTbl`, `pAE_SetPlainShortExpTbl` | a NULL table pointer is logged and then read | read |
| `mhal/.../ispalgo/drv/src/camalgo/drv_cam_autoexposure.c` | `AeRelease` | the handle is dereferenced before its NULL check | read |
| `mhal/.../ispalgo/drv/src/camalgo/drv_cam_autoexposure.c` | `pAE_GetToneBalanceTarget` | the number of LUT points is not checked against the copy on the stack | read |
| `mhal/.../ispalgo/drv/src/camalgo/drv_cam_autoexposure.c` | `pAE_CalApexAuto2` | the second branch tests the ratio of the lower entry instead of its own | read |
| `mhal/.../ispalgo/drv/src/camalgo/drv_cam_autowhitebalance.c` | `pAWB_GetStatisticsExt` | the HDR pass adds the long-exposure averages to the totals again | read |
| `mhal/.../ispalgo/hal/infinity6b0/src/camalgo/iq_regset.c` | `IQ_Patch_ALSC` | divides by the smallest gain without a zero check | read |
| `mhal/.../ispalgo/hal/infinity6b0/src/camalgo/iq_shadow.c` | `IspRegSetHDR` | divides by the exposure ratio / 1024 without a zero check | read |
| `mhal/.../ispmid/src/common/isp_api_iq.c` | `MI_ISP_ALGO_API_CmdLoadCaliData` | the `CamOsMemCalloc` results are unchecked | read |
| `mhal/.../ispmid/src/common/libcamera.c` | `FrameStartProc` | the common exit clears a flag through `pChData` even when it is NULL | read |
| `mhal/.../ispmid/src/common/libcamera.c` | `MhalCameraOpen` | early init passes `AwbRGain` as the B gain | read |
| `mhal/.../ispmid/src/common/libcamera.c` | `CameraSetAwbWinBlockRange`, `CameraSetAeWinBlockRange` | work only when the channel is not enabled: the test is inverted | read |
| `mhal/.../ispmid/src/common/mhal_vpe_isp.c` | `_MHalVpeIspProcessYUV420` | empty function that reports success: YUV 4:2:0 input from memory is accepted, but this function never starts the read. Refusing 4:2:0 would not prevent the crash under `HalSclHwClose`: 4:2:2 input stalled in the same way on a camera | read |
| `mhal/.../ispmid/src/linux/libcamera_module.c` | `ispmid_fwrite` | "wdma_config" passes a RawFetch structure as a RawStore one, with swapped fields; "ae_done_*" and "rdma_config" use `pChData[0]` unchecked | read |
| `mhal/.../init/hal/src/infinity6b0/module_camdriver.c` | `camdriver_init` | the results of the 14 drivers that it starts are ignored and 0 is returned: the module loads although a driver is missing, and the MI modules call into it | read |
| `mhal/.../mload/drv/src/common/drv_mload.c` | `_DrvIsp_MLoadNewCfg` | locks through `ptMloadHandle` before its NULL check | read |
| `mhal/.../mload/drv/src/linux/mload_module.c` | `mload_combie_call_show` | prints up to 60 entries of 15 numbers with `sprintf`, more than the 4096 bytes of the sysfs buffer when most entries are full | read |
| `mhal/.../panel/drv/pnl/src/linux/pnl_sysfs.c` | `_PnlClkStore` | `kstrtol` writes a long into a one-byte variable (rebuilt with a long) | read |
| `mhal/.../sensorif/drv/src/common/drv_sensor_if.c` | `DrvSensorShowInfo` | prints an unset fps when `DrvSensorGetFPS` fails | read |
| `mhal/.../sensorif/drv/src/common/drv_sensor_if.c` | `DrvRegisterSensorDriverEx`, `DrvRegisterPlaneDriverEx` | the error path frees static buffers (not reachable now) | read |
| `mhal/.../sensorif/drv/src/common/drv_sensor_if.c` | `DrvSensorGetPlaneInfo` | `eYuvOder` stays unset for sensors that are not MIPI | read |
| `mhal/.../sensorif/drv/src/linux/i2c_hacking.c` | `ReadRegisterBurst` | every format but A8D8 returns zeros and success | read |
| `mhal/.../sensorif/drv/src/linux/i2c_hacking.c` | `WriteRegisterPair`, `ReadRegisterPair`, `WriteRegisterBurst`, `ReadRegisterBurst` | the I2C adapter is never returned: one reference is lost per access | read |
| `mhal/.../sensorif/drv/src/linux/i2c_hacking.c` | `WriteRegisterBurst`, `ReadRegisterBurst` | only the upper limit of the signed length is checked: a sensor driver that gives a negative one overflows the stack | read |
| `mhal/.../venc/drv/jpe/sstar_v2/mhal_jpe.c` | `MHAL_JPE_EncodeOneFrame` | the IMI max-width error prints the raw format instead of the width; when all command queue retries fail the counter is -1, not 0, so the failure is not noticed | read |
| `mhal/.../venc/drv/jpe/sstar_v2/mhal_jpe.c` | `MHAL_JPE_SetParam` | the frame settings (0x8003000c) are sent once before the fields are filled in | read |
| `mhal/.../venc/drv/sstar_v2/drv_venc_wrapper.c` | `MHAL_VENC_LoadFirmware` | a firmware of another version gives only a warning | read |
| `mhal/.../venc/drv/sstar_v2/drv_venc_wrapper.c` | `MHAL_VENC_Wrapper_SetParam` | the "Crop Over Rectangle Crop" log has 6 conversions and 4 arguments; the version is checked after the fields are used; `u32SrcFrmRateDen` 0 divides by zero in CBR; the CROP and VUI "MD info NULL" checks can never be true | read |
| `mhal/.../venc/drv/sstar_v2/drv_venc_wrapper.c` | `calculateVuiTimingInfo` | the frame rate numerator is masked with 0xff | read |
| `mhal/.../venc/drv/sstar_v2/drv_venc_wrapper.c` | `MHAL_VENC_Wrapper_CreateInstance` | a failing `Vpu_GetCodecInstance` returns 0, success; two logs print the address of the function name with `%d` | read |
| `mhal/.../venc/drv/sstar_v2/drv_venc_wrapper.c` | `MHAL_VENC_Wrapper_EncodeOneFrame` | the debug log reads `pCtx->pHandle` before the NULL check | read |
| `mhal/.../venc/drv/sstar_v2/drv_venc_wrapper.c` | `MHAL_VENC_Wrapper_EncodeFrameDone` | "not ready" and encoder errors return 0 | read |
| `mhal/.../venc/drv/sstar_v2/drv_venc_wrapper.c` | `MHAL_VENC_Wrapper_GetEngStatus` | the instance pointer read with the index from the interrupt registers is used unchecked | read |
| `mhal/.../venc/drv/sstar_v2/drv_venc_wrapper.c` | `get_inst_idx` | when no instance bit is set, "channel index overflow" is logged and instance 0 is used | read |
| `mhal/.../venc/drv/sstar_v2/linux/ramlog_host.c` | `RamlogHandler`, `ramlog_show` | the handler uses its allocation even when it is NULL; "buf data err" leaks the buffer | read |
| `mhal/.../venc/drv/sstar_v2/vdi/vdi.c` | `codec3_allocate_common_memory` | a failing code memory allocation is only an info message | read |
| `mhal/.../venc/drv/sstar_v2/vdi/vdi.c` | `codec3_read_memory`, `codec3_write_memory`, `codec3_clear_memory` | an address outside every pool entry uses the last entry that was looked at | read |
| `mhal/.../venc/drv/sstar_v2/vpuapi/wave/wave5.c` | `Wave5VpuBuildUpDecParam`, `Wave5VpuBuildUpEncParam` | the instance data is filled in even when the firmware command failed | read |
| `mhal/.../vif/drv/src/drv_vif.c` | `DrvVif_GetDev2SNRPadID` | a device id above 3 leaves the outputs unset, and the callers do not check the result | read |
| `mhal/.../vif/drv/src/drv_vif.c` | `DrvVif_ChnSetConfig_MIPI` | the HDR channel gets the data format as the argument of `HalVif_SensorRgbIn` | read |
| `mhal/.../vif/hal/infinity6b0/src/hal_vif.c` | `HalVif_SensorHsyncPolarity`, `HalVif_SensorHsyncPolarityBt656` | the hsync delay and invert fields of channel 0 are written for channel 1 too | read |

## Low

| File | Function | Problem | Evidence |
|---|---|---|---|
| `mi_sys/mi_sys_impl.c` | `_MI_SYS_IMPL_BindChannelPort` | `OnGetInputPortBindCapability` gets the private data of the output port's device; no callback uses it | read |
| `mi_sys/mi_sys_buf_mgr.h` | `MI_SYS_TCOND_TIMED_WAIT` | macro: every wake-up restarts the full timeout, so a wait can take nearly twice as long as asked | read |
| `mi_sys/mi_sys_impl.c` | `mi_sys_outputtaskinfo_cachep` | the output task cache is created under the name of the input task cache | read |
| `mi_sys/mi_sys_impl.c` | `mi_sys_internal_main_worker_thread` | the warning at line 10286 has four conversions and three arguments | read |
| `mi_sys/mi_sys_impl.c` | `_MI_SYS_Try_DequeueInputTaskNoLock` | the messages at lines 10495 and 10503 lack the count of pending tasks | read |
| `mi_sys/mi_sys_impl.c` | `_MI_SYS_IMPL_MmapToUserVirAddr` | "failed to map va for pid %d" is logged without the pid | read |
| `mi_sys/mi_sys_impl.c` | `_MI_SYS_IMPL_TryProcessAsyncOutputTask` | the time of `OnPollingAsyncOutputTaskConfig` is always accounted to channel 0 | read |
| `mi_rgn/mi_rgn_impl.c` | `_MI_RGN_IMPL_DumpChannelPortInfo` | "End dump" prints "Divp" for Ldc | read |
| `mi_ai/ai_api.c` | `MI_AI_SetBfAngle` | a value out of range returns "not supported" | read |
| `mi_ai/mi_ai_impl.c` | `_MI_AI_InitHwTimer` | a bad register range is logged with the base of the previous timer | read |
| `mi_ai/mi_ai_impl.c` | `MI_AI_IMPL_SetVqeAttr` | the channel number error prints the device id twice | read |
| `mi_ai/mi_ai_impl.c` | `MI_AI_IMPL_SetPubAttr` | the text for digital microphones in stereo says "1 or 2", only 1 is accepted | read |
| `mi_ai/mi_ai_impl.c` | `_MI_AI_IMPL_OnDumpChannelAttr` | the SSL line has 9 arguments for 8 conversions | read |
| `mi_ai/mi_ai_impl.c` | `_MI_AI_ProcDumpMhalChn` | "OFF" never closes the files | read |
| `mi_ai/mi_ai_impl.c` | `_MI_AI_OnPollingAsyncOutputTaskConfig` | errors are returned as positive `ENOSPC` and `ENODEV` | read |
| `mi_ai/mi_ai_impl.c` | `MI_AI_IMPL_Enable` | the log at line 4298 lacks its argument | read |
| `mi_ao/ao_api.c` | `MI_AO_SetPubAttr`, `MI_AI_SetPubAttr` | the kernel entry points stop in a `BUG` on invalid arguments | read |
| `mi_ao/mi_ao_impl.c` | `_MI_AO_IMPL_OnDumpChannelAttr` | only channel 0 is printed | read |
| `mi_ao/mi_ao_impl.c` | `_MI_AO_ProcDumpPcm` | typo "STERO"; four error logs of the free functions lack the device argument | read |
| `mi_ao/mi_ao_impl.c` | `MI_AO_IMPL_Enable`, `_MI_AO_IMPL_FreeTmpBuffer` | the error texts at lines 1710, 1980, 1987 and 1994 print "Dev%d" without the device number | read |
| `mi_sensor/mi_sensor_impl.c` | `_MI_SNR_ProcSetMirrorFlip` | the error print lacks its arguments | read |
| `mi_sensor/mi_sensor_impl.c` | `MI_SNR_IMPL_GetPlaneMode` | the exit log lacks an argument | read |
| `mi_sensor/mi_sensor_impl.c` | `MI_SNR_IMPL_Enable` | the pad id test `> 3` accepts index 3 | read |
| `mi_shadow/mi_shadow_impl.c` | `MI_SHADOW_IMPL_WaitOnInputTaskAvailable` | logs a member of a NULL `pstDevInfo`, and always returns success | read |
| `mi_shadow/mi_shadow_impl.c` | `MI_SHADOW_IMPL_WaitCallBack` | ignores its timeout; the wait is always 1000 ms | read |
| `mi_shadow/mi_shadow_impl.c` | `_MI_SHADOW_StrReadLine` | counts the end mark as part of the line, so a caller that moves on by the result passes the end of the text | read |
| `mi_divp/mi_divp_impl.c` | `mi_divp_Init` | an init error is logged as "deinit channel fail" | read |
| `mi_vif/mi_vif_impl.c` | `vif_support_irq` | the help text of this module parameter is inverted | read |
| `mi_vpe/mi_vpe_impl.c` | `isp_support_realtime`, `scl_support_realJPEIMI` | module parameters: both help texts say "1 (not support ...), 1 (support ...)" | read |
| `mi_vpe/mi_vpe_impl.c` | `MI_VPE_IMPL_Alloc_IspDataBuf` | failed allocations return "already exists" | read |
| `mi_vpe/mi_vpe_impl.c` | `mi_vpe_earlyInitDevParam` | the client name is printed with `%d`; the name length check accepts 64 characters | read |
| `mi_vpe/mi_vpe_impl.c` | `_MI_SclReal_CheckOutputTaskStatus` | warns "drop task" but does not drop it | read |
| `mi_vpe/mi_vpe_impl.c` | `_MI_SclFrame_EnqueueInputTask` | the log at line 4274 has two conversions and one argument | read |
| `mi_vpe/mi_vpe_impl.c` | `_MI_VPE_DebugGetBufCnt` | only the low 32 bits of the frame interval are compared | read |
| `mi_venc/mi_venc_impl.c` | `_MI_VENC_ProcEnableRecover` | negative values are accepted | read |
| `mi_venc/mi_venc_impl.c` | `MI_VENC_IMPL_SetJpegParam` | the error text names `GetJpegParam` | read |
| `mi_venc/mi_venc_impl.c` | `MI_VENC_IMPL_SetSuperFrameCfg` | an unknown mode is only logged and success is returned | read |
| `mi_venc/mi_venc_impl.c` | `_MI_VENC_OnDumpChannelAttr`, `_MI_VENC_OnDumpOutPortAttr` | typos "Gardient" and "JPGE" | read |
| `mi_venc/mi_venc_impl.c` | `_MI_VENC_EnqueueInputTask` | the size and version header of the input and output buffers is left 0, unlike in every other call to `mhal`, which happens not to check it here | read |
| `mhal/.../cmdq_service/drv/src/linux/cmdq_proc.c` | `CmdqStatProcShow` | the command count accumulates over all engines | read |
| `mhal/.../cmdq_service/hal/infinity6b0/src/hal_cmdq.c` | `HAL_CMDQ_Print_All` | `CMDQ_dummy` is printed twice | read |
| `mhal/.../disp/drv/disp/src/drv_disp_if.c` | `_DrvDispIfTransDmaBufferAttrToHal` | the port number is missing in the debug text, so every value is printed one place too early | read |
| `mhal/.../disp/drv/disp/src/drv_disp_irq.c` | `DrvDispIrqEnable` | "DamId" typo | read |
| `mhal/.../isp/hal/infinity6b0/src/hal_isp.c` | `HalIsp_ShowInfo` | "Histo0 addr" combines the high register with itself | read |
| `mhal/.../isp/hal/infinity6b0/src/hal_isp.c` | `ISP_AF_SetROIMode`, `ISP_DNRReadIQNoiseEst` | "line:0x%d" puts a hexadecimal prefix in front of a decimal number | read |
| `mhal/.../ispalgo/drv/src/camalgo/drv_cam_autowhitebalance.c` | `pAWB_Process` | the debug format has "TBg = %hu,05" | read |
| `mhal/.../ispmid/src/common/libcamera.c` | `EarlyAeDoneProc` | two debug prints do not depend on the log level | read |
| `mhal/.../sensorif/drv/src/common/sensorif_ut.c` | `DrvSensorIfUt` | the text for the command `enable` prints two values and passes one | read |
| `mhal/.../venc/drv/sstar_v2/drv_venc_wrapper.c` | `MHAL_VENC_Wrapper_SetParam` | an error text for the H.265 transform settings names Cr twice | read |
| `mhal/.../venc/drv/sstar_v2/drv_venc_wrapper.c` | `SetEncPicParam` | a 32-bit address is printed with `%llx` | read |
| `mhal/.../venc/drv/sstar_v2/drv_venc_wrapper.c` | `MHAL_VENC_Wrapper_CreateInstance` | the message that low latency is off, so ring and block mode must be closed, is only logged; the settings stay | read |
| `mhal/.../venc/drv/sstar_v2/drv_venc_wrapper.c` | `MHAL_VENC_AllocMemory` | a failed "venc_rdo" allocation is logged as "venc_fbctc" | read |
| `mhal/.../venc/drv/sstar_v2/misc/mhal_venc_debug.c` | `wave5xx_bpu_status` | the text "stack[%d] Core0=0x%08x" gets only the value, not the index | read |
| `mhal/.../vif/drv/src/common/vif_ut.c` | `DrvVifUt` | "free_buf" prints the address after clearing it | read |
| `mhal/.../vif/hal/infinity6b0/src/hal_vif.c` | `HalVif_IspClkCtrl` | the clock enum is printed with `%s`, and the `%d` argument is missing | read |
| `mhal/.../vif/hal/infinity6b0/src/hal_vif.c` | `HalVif_GetInfo` | the source select is reported as the virtual channel | read |
| `mhal/.../vpe/drv/scl/src/drv_scl.c` | `DrvSclIfGetActiveBuf` | the debug call after it passes a NULL handler, so the print never appears | read |
