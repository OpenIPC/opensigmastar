# Infinity6c: SigmaStar bugs found

Bugs found in SigmaStar's Infinity6c kernel module `mi.ko` while rebuilding it
from source. The fixes were tested in QEMU and by reading the code, and the
fixed module runs on an SSC377D camera; error paths that need failing hardware
were not reproduced there. The interface to SigmaStar's libraries is unchanged:
commands, structures, exports and module parameters are the same.

Class:

- A: can happen in normal use, or an application can cause it through an ioctl,
  proc, sysfs or debug file
- B: happens only on an error path, for example when memory runs out or the
  hardware does not answer
- C: no harm today: wrong log text, dead code, or a case that the callers rule out
- +: found while fixing the others or by the API test, not classed

Status:

- fixed: fixed in this repository
- kept: real, but left as it is on purpose; the note says why
- not a bug: checked again and found intended or without effect

Totals for A, B and +: fixed 248, kept 1, not a bug 9. Class C: fixed 50, not a
bug 2.

Many of the debug files can be written only by root. Bugs behind them are in
class A because they are easy to hit, not because every user can reach them.

Locations are relative to `kernel/infinity6c/`, and `mhal/` is short for
`mhal/chip_common/`.

## Interface (ioctl layer)

| Class | Status | Location | Problem | Note |
|---|---|---|---|---|
| A | fixed | `interface/src/common/device.c` `MI_DEVICE_Ioctl` | An error pointer or a NULL argument reaches the ioctl handlers. |  |
| A | fixed | `interface/src/common/device.c` `MI_DEVICE_Ioctl` | The argument length is not checked against the structure the handler uses. | every handler gets a cleared buffer of at least 1024 bytes, the size of the biggest structure; short lengths are still accepted because the shipped libraries send other sizes for some commands |
| A | fixed | `interface/src/common/device.c` `MI_DEVICE_Ioctl` | Old kernel heap data is copied back to the application. |  |
| A | fixed | `interface/src/common/device.c` MI_DEVICE_Open, MI_DEVICE_Release | An unknown minor number gives a pointer to the list head. |  |
| A | fixed | `interface/src/common/common_process.c` `MI_COMMON_ProcessExit` | Two closes at the same time free the process record twice. |  |
| A | fixed | `interface/src/sys/sys_ioctl.c` `MI_SYS_IOCTL_PrivateDevChnHeapAlloc` | A user pointer is used as a kernel pointer, and the buffer name is not terminated. | heap names in three other sys ioctls are now terminated too |
| A | fixed | `interface/src/sys/sys_ioctl.c` MI_SYS_IOCTL_ChnInputPortGetBuf, MI_SYS_IOCTL_ChnOutputPortGetBuf | Unfilled kernel stack data goes to the application on a failure. | also in Mmap, GetFdFromChnPort and GetPollPrivatePoll |
| A | fixed | `interface/src/venc/venc_ioctl.c` `MI_VENC_IOCTL_RingPoolGetRingPoolInfo` | The ring-pool handle from the application is used as a kernel pointer. | the three ring-pool calls accept only a handle of a live channel; the handle value given to the application is unchanged |
| B | fixed | `interface/src/common/common_process.c` `MI_COMMON_AddResource` | A failed allocation keeps the resource semaphore. |  |
| B | not a bug | `interface/src/shadow/shadow_ioctl.c` `MI_SHADOW_IOCTL_ProcessInit` | A failed module start is ignored. | the start has no failing step, and the implementation refuses calls while it is not initialised |
| B | fixed | `interface/src/rgn/rgn_ioctl.c` `MI_RGN_IOCTL_DetachFromChn` | After a failed detach the resource is recorded without its region handle. |  |
| + | fixed | `interface/src/common/device.c` `MI_DEVICE_Ioctl` | A command number without a handler jumps to address 0. |  |
| + | fixed | `interface/src/common/device.c`, `impl/sys/mi_sys_poll.c`, the device files of `mhal/` | The device files do not name their module, so `rmmod` succeeds while a killed process is still closing them. The cleanup then works on freed memory and the kernel stops. | reproduced in QEMU with `kill -9` of a streaming process and `rmmod` right after it; `rmmod` says "busy" now until the cleanup is done |
| + | fixed | `interface/src/vif/vif_ioctl.c` CallBackTaskRegister, CallBackTaskUnRegister | The address of the callback record comes from the application and is read without a check; a wrong one stops the kernel. | refused from applications; the functions behind them are empty |

## sys

| Class | Status | Location | Problem | Note |
|---|---|---|---|---|
| A | fixed | `impl/sys/mi_sys_poll.c` `MI_COMMON_Ioctl` | A pointer from the application is used as a kernel structure. | the value stays a pointer, but it is looked up in a list of live objects and unknown ones are refused |
| A | fixed | `impl/sys/mi_sys_mma.c` MI_SYS_Mma_PrivateDevChnHeapAlloc2, MI_SYS_Mma_PrivateDevChnHeapFree2 | An absent device is used without a NULL check. |  |
| A | fixed | `impl/sys/mi_sys_mma.c` MI_SYS_Mma_ConfigModDevRingPrivateHeap and three others | The module id from the application is not range checked. |  |
| A | fixed | `impl/sys/mi_sys_mma.c` `MI_SYS_Mma_AllocByChn` | A block size of 0 stops the kernel. |  |
| A | fixed | `impl/sys/mi_sys_buf_mgr.c` `MI_SYS_Buf_MgrGetSize` | An unknown buffer type or frame format stops the kernel. | size 0 and sizes above 32 bits are refused too |
| A | fixed | `impl/sys/mi_sys_mma_heap.c` `MI_SYS_Mma_AllocatorAlloc` | More than 8 sub-planes write past arrays. |  |
| A | fixed | `impl/sys/mi_sys_vma.c` MI_SYS_Vma_MmapBufToUser, MI_SYS_Vma_MmapToUserVirAddr | The same unchecked number of sub-planes is a loop limit. |  |
| A | fixed | `impl/sys/mi_sys_proc_dev.c` `_MI_SYS_Proc_DevParseStringsStart` | More than 20 words, or no word at all, in a debug command. |  |
| A | fixed | `impl/sys/mi_sys_proc.c` `_MI_SYS_PROC_CommonInfo_WriteProc` | Text without a line end is parsed past the end of the buffer. |  |
| A | fixed | `impl/sys/mi_sys_proc.c` `MI_SYS_Proc_Print` | Finished text is used as a format string. | also in `mi_sys_proc_dev.c` |
| A | fixed | `impl/sys/mi_sys_proc.c` `MI_SYS_Proc_Print` | The colour reset after a message with a long format text is written past the end of the stack buffer. | seen on a camera: closing a stream crashes the kernel when its last frame takes more than a second |
| A | fixed | `impl/sys/mi_sys_impl.c` `parse_miuprotect_file` | A moved pointer is freed, and a path is copied into a smaller buffer. |  |
| A | fixed | `impl/sys/mi_sys_impl.c` `_MI_SYS_IMPL_FreeLxMem_write` | The free function runs with missing arguments. |  |
| A | fixed | `impl/sys/mi_sys_mprotect.c` `MI_SYS_Mprotect_AddKRange` | The wrong neighbour range is used and can be NULL. |  |
| A | fixed | `impl/sys/mi_sys_mprotect.c` `_MI_SYS_Mprotect_CpuBusAddrToMiuOffset` | An unknown address gives an array index of 255. | checked in the three callers |
| B | fixed | `impl/sys/mi_sys_pass.c` `_MI_SYS_Pass_InsertDirectBufinfo` | The rollback loop never ends. |  |
| B | fixed | `impl/sys/mi_sys_pass.c` `_MI_SYS_Pass_GetDircetOutputPortBuf` | The buffer is lost when its reference cannot be created. | also for inputs |
| B | fixed | `impl/sys/mi_sys_pass.c` `MI_SYS_Pass_DoDirectBufTask` | A failed task leaves its entry, memory and counter. |  |
| B | fixed | `impl/sys/mi_sys_pass.c` `_MI_SYS_Pass_KickOffInputTask` | The address of a member behind NULL is stored as the last barrier. |  |
| B | fixed | `impl/sys/mi_sys_pass.c` `MI_SYS_Pass_NotifySyncDevConfig` | A timeout is returned as success. | no caller in this module; it is an exported function |
| B | fixed | `impl/sys/mi_sys_chunk.c` `_MI_SYS_Chunk_ShrinkUsedChunk` | The free size changes although the chunk could not be split. |  |
| B | fixed | `impl/sys/mi_sys_mma_heap.c` `MI_SYS_Mma_AllocatorCreate` | Allocations are used without a check. |  |
| B | fixed | `impl/sys/mi_sys_mma.c` `MI_SYS_Mma_ConfigChnPortBufPrivateHeap` | Success is returned when the allocator could not be created. |  |
| B | fixed | `impl/sys/mi_sys_mma.c` `MI_SYS_Mma_ConfigModDevRingPrivateHeap` | A heap entry with a NULL allocator is recorded. |  |
| B | fixed | `impl/sys/mi_sys_vma.c` `MI_SYS_Vma_MmapBufToUser` | Planes mapped before a failure stay mapped. |  |
| B | fixed | `impl/sys/mi_sys_timer.c` `MI_SYS_Timer_Register` | The record of a timer that did not start stays. |  |
| B | fixed | `impl/sys/mi_sys_sg.c` `MI_SYS_Sg_MapSgTableToKernl` | The result of `vmap` is not checked. |  |
| B | not a bug | `impl/sys/mi_sys_meta_heap.c` `mi_sys_meta_allocator_create` | An allocation is used without a check. | all four results are checked; the memory allocation is checked through its address |
| B | fixed | `impl/sys/mi_sys_impl.c` `_MI_SYS_IMPL_InitChannel` | A failed channel pass start is ignored. |  |
| B | fixed | `impl/sys/mi_sys_impl.c` `MI_SYS_IMPL_UnBindChnPort` | The error message reads a target that was not found. |  |
| B | fixed | `impl/sys/mi_sys_impl.c` `MI_SYS_IMPL_ChnDupBufHandle` | A failed duplicate damages the original handle. |  |
| + | fixed | `impl/sys/mi_sys_impl.c` `MI_SYS_IMPL_Va2Pa` | An address that is not mapped stops the kernel. |  |
| + | fixed | `impl/sys/mi_sys_dma.c` memset, memcpy, fill and blit functions | A zero address, stride or size stops the kernel. |  |
| + | fixed | `impl/sys/mi_sys_impl.c` `MI_SYS_IMPL_RegisterDev` | Module ids and counts out of range stop the kernel, and a second driver could take over a device that is in use. |  |
| + | fixed | `impl/sys/mi_sys_poll.c` `MI_SYS_Poll_DestoryPollDev` | A wrong device number is used, so `mi_poll` stays registered after the module is unloaded. The next load fails and the kernel crashes. | seen on a camera |
| + | fixed | `impl/sys/mi_sys_mma_heap.c` | The kernel keeps the MMU error callback after the module is unloaded. |  |
| + | fixed | `impl/sys/mi_sys_dma.c` `MI_SYS_Dma_BufFillPa` | A fill of zero width or height starts the copy engine with length 0. On a camera it never finishes, the caller hangs for good, and every later copy hangs too. | nothing is filled, the call succeeds |
| + | fixed | `impl/sys/mi_sys_dma.c` memset, memcpy, fill and blit functions | An address outside the memory is given to the copy engine, with the same result. | the call returns "illegal parameter" |
| B | fixed | `impl/sys/mi_sys_impl.c` `MI_SYS_IMPL_UnRegisterDev` | The `/proc` file of a device is removed under the lock of the device list, which reading `mi_sys0` takes: both wait for ever. | only when the module is removed |
| A | fixed | `impl/sys/mi_sys_proc_dev.c` `MI_SYS_Proc_DevCommonReg` | The device is set after its `/proc` file was made. A read in that moment uses the freed device that had the place before. |  |
| B | fixed | `impl/sys/mi_sys_buf_mgr.c` | Clearing the padding of a frame uses the mapping without a check. |  |

## ISP

| Class | Status | Location | Problem | Note |
|---|---|---|---|---|
| A | fixed | `impl/isp/mi_isp_debug.c` MI_ISP_DEBUG_DebugSet3DNROnOff and nine others | Debug commands read more words than the caller gave. | in the shared parser (missing words are empty strings, which the commands read as 0) |
| A | fixed | `impl/isp/mi_isp_drvcfg.c` `MI_ISP_DRVCFG_CreateInstance` | The size of the custom IQ version data is not checked before it is copied to the stack. | a size above 64 returns "illegal parameter" |
| A | fixed | `impl/isp/mi_isp_impl.c` `MI_ISP_IMPL_SetIQApiData` | A long IQ call overflows the kernel heap. | length is checked against the real buffer; a failed copy is reported |
| A | fixed | `impl/isp/mi_isp_impl.c` `MI_ISP_IMPL_GetIQApiData` | A long IQ read returns kernel data past the buffer. | same checks |
| A | fixed | `impl/isp/mi_isp_impl.c` `MI_ISP_IMPL_GetSubChnParam` | Every call reads through a NULL pointer. |  |
| A | fixed | `impl/isp/mi_isp_impl.c` `MI_ISP_IMPL_LoadPortZoomTable` | A big entry count overflows the table size. |  |
| A | fixed | `impl/isp/mi_isp_impl.c` `_MI_ISP_IMPL_FreeIQDataBuffAll` | Only the first IQ data buffer is freed. |  |
| A | fixed | `impl/isp/mi_isp_debug.c` `_MI_ISP_DEBUG_WriteInTaskFile` | The number of sub-planes is not limited to 8. |  |
| A | fixed | `impl/isp/mi_isp_debug.c` `MI_ISP_DEBUG_DumpTaskFile` | A path of exactly 32 characters writes one byte past the array. |  |
| A | fixed | `mhal/isp/drv/src/linux/drv_isp_module.c` `_Isp0Fwrite` | A long word overflows the stack; the text is not terminated; the reset command uses an unchecked device number. |  |
| A | fixed | `mhal/ispmid/src/linux/libcamera_module.c` `ispmid_fwrite` | A long word overflows the stack, and a long root path overflows its array. |  |
| A | fixed | `mhal/ispmid/src/linux/libcamera_module.c` `ispmid_fwrite` | Debug commands use unchecked device and channel numbers as indexes. |  |
| A | fixed | `mhal/ispmid/src/linux/libcamera_module.c` `ispmid_isproot_store` | Up to one page is copied into a 128-byte path. |  |
| A | fixed | `mhal/ispalgo/hal/infinity6c/src/camalgo/iq_api.c` `pIQ_Cali_LSC_Apply` | Calibration data with a bad header is still processed and writes past a stack array. |  |
| A | fixed | `mhal/ispalgo/hal/infinity6c/src/camalgo/iq_api.c` `pIQ_Cali_ALSC_Apply` | The same stack overflow. |  |
| A | fixed | `mhal/chip_common/ispmid/src/common/isp_api_iq.c` `MI_ISP_IQ_SetDayNightDetection`, `MI_ISP_IQ_QueryDayNightInfo` | Two results are combined with a bitwise AND, which can hide an error. |  |
| A | fixed | `mhal/ispmid/src/common/isplog.c` `IspLogPrintTimeStamp` | The time log runs past its 512-byte buffer (also in the ISP scaler). | both places |
| A | not a bug | `mhal/ispalgo/hal/infinity6c/src/camalgo/iq_api.c` `IQ_API20_SET_WDRCurveFull` | Entry 0 of the tuning tables is used for every ISO. | the entries of these tables are strength levels, not ISO steps: the dark-tone setting selects the entry, and level 0 is the "off" curve; the default values are also taken from entry 0 |
| A | fixed | `mhal/ispalgo/hal/infinity6c/src/camalgo/iq_api.c` IQ_API20_SET_YEE, IQ_API20_SET_YEE_EX | A tuning byte indexes a 16-entry table without a check. | limited to 15 |
| A | kept | `mhal/ispalgo/hal/infinity6c/src/camalgo/iq_regset.c` `IQ_CCM_SaturctionCalc` | The colour matrix is changed while it is still being read. | the sensor tuning files were made on cameras that calculate this way. Without the bug the colours do not change at 100% saturation, but at 50%, which tuning files use in the dark, red moves by up to 15 of 255 levels, away from what was tuned |
| A | not a bug | `mhal/ispalgo/hal/infinity6c/src/camalgo/iq_regset.c` `IQ_Patch_NR3D` | A 16-bit value is scaled as one byte. | for valid settings (the setting is one byte in the API and the result is limited to 255, so the high byte is always 0) |
| A | fixed | `mhal/ispmid/src/common/libcamera.c` `CameraGetHistoStats` | The second histogram is copied from the wrong address. |  |
| B | fixed | `impl/isp/mi_isp_impl.c` `MI_ISP_IMPL_GetOutputPortParam` | An error returns with the read lock held. |  |
| B | fixed | `impl/isp/mi_isp_impl.c` `MI_ISP_IMPL_LoadPortZoomTable` | A freed zoom table address stays stored and is freed again. |  |
| B | fixed | `impl/isp/mi_isp_impl.c` `MI_ISP_IMPL_CreateChannel` | The instances created before a failure are lost. |  |
| B | fixed | `impl/isp/mi_isp_trans.c` `MI_ISP_TRANS_FrameInfo` | An error message prints a number with `%s`. |  |
| B | fixed | `mhal/isp/drv/src/linux/drv_isp_module.c` `_Isp0Probe` | Failed steps are ignored and undone later as if they had worked. | failed steps are reported and skipped on removal; the probe still goes on, because the ISP needs the rest |
| B | fixed | `mhal/isp/drv/src/common/drv_isp_isr.c` `DrvIspForceIpReset` | The handle is used before its NULL check. |  |
| B | not a bug | `mhal/isp/drv/src/common/drv_isp_work_pool.c` `IspDriverThreadWqInit` | The worker thread is started after a failed allocation. | the thread and all users of the pool check for NULL, here and in the ISP middle layer |
| B | fixed | `mhal/isp/hal/infinity6c/src/isp_interrupt_handler.c` `HalIspIsr` | The FIFO-full interrupt of pipe 3 is not always cleared. | as for pipes 1 and 2; same registers and same order |
| B | fixed | `mhal/ispmid/src/linux/libcamera_poll.c` `IspMid_CusApi_Open` | Every open starts the shared mutex again and every close destroys it. | created and destroyed with the module |
| + | fixed | `impl/isp/mi_isp_impl.c` `MI_ISP_IMPL_CreateDevice` | A failure leaves the interrupt, the device registration and the locks behind. |  |
| + | fixed | `impl/isp/mi_isp_drvcfg.c` `MI_ISP_DRVCFG_RequestEnableIrq` | The interrupt stays requested when enabling it fails. |  |
| + | fixed | `impl/isp/mi_isp_debug.c`, `impl/sensor/mi_sensor_impl.c`, `impl/vif/mi_vif_debug.c`: debug commands | Fewer words than needed read unset pointers. |  |
| + | fixed | `mhal/ispalgo/hal/infinity6c/src/camalgo/iq_api.c` `pIQ_Cali_ALSC_Apply` | The relative lens-shading path writes rows without the 27-column step, so a grid narrower than 27 is wrong. |  |
| + | fixed | `mhal/ispalgo/hal/infinity6c/src/camalgo/iq_api.c` `IQ_API20_SET_ALSC` | The grid size from the application is not checked; above 27x17 it writes past the table. | such a grid is refused |
| + | fixed | `mhal/ispalgo/hal/infinity6c/src/camalgo/iq_api.c` `IQ_API20_SET_GAMA_C2A_ISP` | Adaptive gamma: a blend ratio of 0 (nothing reported yet) wraps to 65535 and gives a random curve. | the normal curve is used |
| + | fixed | `mhal/ispalgo/hal/infinity6c/src/camalgo/iq_regset.c` `IQ_Patch_YEE1` | The scaled sharpness of the second block is written into the first block. |  |
| + | fixed | `mhal/ispscl/hal/infinity6c/src/hal_ispscl_interrupt.c` `HalIspSclShowInts` | The line counters of outputs 2 and 3 are printed from the wrong entries. |  |
| + | not a bug | `mhal/ispalgo/hal/infinity6c/src/camalgo/iq_api.c` `IQ_API20_SET_HSV` | An ISO index of 0xFF would read past the table. | nothing calls it with 0xFF |
| + | not a bug | `mhal/ispalgo/hal/infinity6c/src/camalgo/iq_api.c` `IQ_API20_SET_PFC_EX` | The bypass check uses the entry of the basic function. | the HDR pair works the same way: the basic bypass switches the block off |

## Sensor and CSI

| Class | Status | Location | Problem | Note |
|---|---|---|---|---|
| A | fixed | `impl/sensor/mi_sensor_impl.c` `MI_SENSOR_IMPL_CustFunction` | A failed allocation stops the kernel. | returns "no memory" |
| A | fixed | `mhal/sensorif/drv/src/linux/sensorif_module.c` `_SensorIfFWrite` | A long word overflows a stack array in the sensor, CSI, VIF and ISP scaler nodes. | all four nodes and their test commands |
| B | fixed | `mhal/sensorif/drv/src/common/drv_sensor_if.c` `DrvSensorAeNotify` | The sensor pointer is used before its NULL check. |  |
| B | fixed | `mhal/sensorif/drv/src/common/drv_sensor_if.c` `_DrvSensorSetSkipFrame` | The skip flag stays set after a failure. |  |
| B | fixed | `mhal/csi/drv/src/linux/drv_csi_module.c` `_CsiProbe` | An interrupt number that was never set is freed. |  |
| B | fixed | `impl/sensor/mi_sensor_impl.c` `MI_SENSOR_IMPL_Init` | Success is returned after a failed allocation. |  |
| + | fixed | `mhal/sensorif/drv/src/common/pwm_hacking.c` | The PWM channel is not given back on unload, so the next load cannot use it. | seen on a camera |
| + | fixed | `mhal/sensorif/drv/src/common/pwm_hacking.c` `WritePWMDuty` | Sets the period from an uninitialised value, not the duty cycle. A failed request is used as a NULL pointer here and in two more functions. |  |
| + | fixed | `mhal/csi/drv/src/linux/drv_csi_module.c` `SstarCsiExit` | The device number stays reserved after the module is unloaded. |  |

## VIF

| Class | Status | Location | Problem | Note |
|---|---|---|---|---|
| A | fixed | `impl/vif/mi_vif_debug.c` `MI_VIF_DEBUG_ProcDumpFrame` | The dump path has no length limit; device and port are not checked. |  |
| A | fixed | `impl/vif/mi_vif_debug.c` `MI_VIF_DEBUG_ProcChangeBuf` | Several debug commands use an unchecked device number. |  |
| A | fixed | `mhal/vif/hal/infinity6c/src/hal_vif.c` `HalVifShowInfo` | A register value is used as an index into 8 names without a check. |  |
| A | fixed | `mhal/vif/drv/src/drv_vif.c` `DrvVifPortDisableBt656` | The "write done" callback is not unregistered. |  |
| A | fixed | `impl/vif/mi_vif_drvcfg.c` `MI_VIF_DRVCFG_FifoFullReset` | The reset flag of the wrong device is cleared. |  |
| B | fixed | `impl/vif/mi_vif_impl.c` MI_VIF_IMPL_EnableDev, MI_VIF_IMPL_DisableDev, MI_VIF_IMPL_EnableOutputPort | An error returns with the device lock held. |  |
| B | fixed | `impl/vif/mi_vif_internal.c` `mi_vif_SwitchSnr` | An error returns with the lock held, and one wait has no limit. |  |
| B | fixed | `impl/vif/mi_vif_impl.c` `MI_VIF_IMPL_CreateDevGroup` | A device that failed is skipped and success is returned. | error is returned and the group is undone |
| B | fixed | `mhal/vif/drv/mhal/mhal_vif.c` `MHal_VIF_DevReset` | The reset waits for the hardware without a limit. | also the write DMA reset |
| B | fixed | `mhal/vif/drv/src/linux/vif_sys_linux.c` `_DrvVifInitCommon` | Failed probe steps are ignored. | same way as for the ISP |
| + | fixed | `impl/vif/mi_vif_impl.c` `MI_VIF_IMPL_DeInit` | The frame callbacks stay registered after the device stops; when a streaming process is killed, the next start uses freed memory and the kernel stops. |  |

## Scaler, command queue and mload

| Class | Status | Location | Problem | Note |
|---|---|---|---|---|
| A | fixed | `mhal/vpe/drv/src/hal_scl_sysfs.c` `_HAL_SCL_SYSFS_SplitString` | The word splitter has no limit, and an empty last word writes in front of the array. |  |
| A | fixed | `mhal/vpe/drv/src/hal_scl_sysfs.c` `_HAL_SCL_SYSFS_ProcStore` | The id 50 is accepted for a table with 50 entries. |  |
| A | fixed | `mhal/vpe/drv/src/hal_scl_sysfs.c` `_HAL_SCL_SYSFS_IntsStore` | An unknown word sets a mode that is outside the tables. | an unknown word keeps the old mode |
| A | fixed | `mhal/vpe/drv/src/hal_scl_sysfs.c` `_HAL_SCL_SYSFS_GetHvspSramBuffer` | The SRAM load command loses both buffers on a read error and uses unset pointers when the file is short. |  |
| A | fixed | `mhal/cmdq/drv/src/linux/cmdq_proc.c` `_CmdqStatProcWrite` | The channel number is not checked. |  |
| A | fixed | `mhal/cmdq/drv/src/linux/cmdq_proc.c` `_CmdqDumpAllCmdProcShow` | "Dump all" reads 1 MB, whatever the size of the buffer (also line 349). |  |
| A | fixed | `mhal/mload/drv/src/linux/mload_module.c` `mload_fwrite` | A word of any length is read into 64 bytes, and the allocation is not checked. |  |
| A | fixed | `impl/scl/mi_scl_debug.c` `MI_SCL_DEBUG_ResetDev` | The debug command reads more words than it got (SCL part of the entry for all modules). | the RGN commands had the same bug and are fixed too |
| A | fixed | `impl/scl/mi_scl_debug.c` `MI_SCL_DEBUG_DumpTaskFile` | A path of exactly 32 characters is terminated one byte past the array (SCL part of the entry in the ISP list). |  |
| A | fixed | `impl/scl/mi_scl_pass.c` `MI_SCL_PASS_OnBindInputPort` | The check for a realtime ISP binding uses "and" where "or" is needed. |  |
| B | fixed | `impl/scl/mi_scl_impl.c` `MI_SCL_IMPL_CreateChannel` | A failed creation loses resources and returns 3. |  |
| B | fixed | `impl/scl/mi_scl_impl.c` `MI_SCL_IMPL_PreInitImi` | An allocation is not checked, and errors lose memory. | a missing SRAM buffer still counts as success on purpose: otherwise the start test would run again at every later device creation, while other devices are working |
| B | fixed | `mhal/vpe/drv/src/hal_scl_ctx.c` `HAL_SCL_CTX_Allocate` | A failed allocation leaves the slot marked as used. |  |
| B | fixed | `mhal/cmdq/drv/src/mhal_cmdq.c` `MHAL_CMDQ_CreateMemoryScriptCmdq` | A failed allocation leaves the slot used, and an interface without a context can be returned. |  |
| B | fixed | `mhal/cmdq/drv/src/mhal_cmdq.c` `MHAL_CMDQ_DeinitCmdqMmapInfo` | The "started" flag is cleared before a step that can fail. |  |
| + | fixed | `impl/scl/mi_scl_check.c` `MI_SCL_CHECK_DestroyDev` | A refused `DestroyDevice` has already lowered the reference count, and the module then prints messages without an end when the application exits. |  |
| + | fixed | `impl/scl/mi_scl_check.c` | The message "need use Device%d" has no argument (also "port %d no support" and two debug messages). |  |
| + | fixed | `impl/scl/mi_scl_debug.c` `MI_SCL_DEBUG_ClearBuf` | The channel is checked before it is read from the command, and the port is not checked, so a wrong number stops the kernel. |  |

## RGN

| Class | Status | Location | Problem | Note |
|---|---|---|---|---|
| + | fixed | `impl/rgn/mi_rgn_drv.c` `_MI_RGN_DRV_HalGopUpdate` | The scaler has one overlay engine for all its outputs. Attaching an OSD to a second output returns success, but nothing is drawn. | a warning says which port has no engine. The video and JPEG encoders have their own: attach to the encoder channel instead |
| A | fixed | `impl/rgn/mi_rgn_drv.c` `_MI_RGN_DRV_CalFrontBuffer` | The current item stays NULL when framebuffers use every window. | returns "no buffer" |
| A | fixed | `impl/rgn/mi_rgn_impl.c` `_MI_RGN_IMPL_DumpRgnBufToFile` | The canvas list semaphore stays held when the list is empty. |  |
| A | fixed | `impl/rgn/mi_rgn_drv.c` `_MI_RGN_DRV_UpdateFrontBufferInfo` | Only one window owned by a framebuffer is skipped. |  |
| A | fixed | `mhal/rgn/hal/infinity6c/src/hal_rgn_if.c` `HalRgnIfGopCheckProcCtxChange` | A Y position is compared with an X position (also line 568). |  |
| B | fixed | `impl/rgn/mi_rgn_drv.c` `_MI_RGN_DRV_GetChnPortListHead` | Allocations are used without a check. |  |
| B | fixed | `impl/rgn/mi_rgn_impl.c` `_MI_RGN_IMPL_DumpFrontBufToFile` | The memory for the file name is not checked (also lines 748-751). |  |
| B | fixed | `impl/rgn/mi_rgn_impl.c` `MI_RGN_IMPL_GetCanvasInfo` | A canvas that cannot be mapped stays marked as taken. |  |
| B | fixed | `impl/rgn/mi_rgn_impl.c` `MI_RGN_IMPL_Init` | Failed start steps are ignored. |  |
| B | fixed | `impl/rgn/mi_rgn_impl.c` `mi_rgn_MemAllocCnt` | A failed allocation hits `BUG` (also line 1814). |  |
| B | fixed | `impl/rgn/mi_rgn_drv.c` `_MI_RGN_DRV_MisysBufDel` | A buffer is given back to the wrong heap (also line 1095). | line 1095 fixed; line 1110 is not a bug (the free function of the private heap falls back to the main heap) |
| B | fixed | `mhal/rgn/drv/src/drv_rgn_ctx.c` `DrvRgnCtxAllocGopCtx` | A failed creation leaves the slot marked as used (also line 80 and `drv_rgn_if.c:201-245`). |  |
| B | fixed | `mhal/rgn/drv/src/linux/drv_rgn_module.c` `DrvRgnModuleInit` | A driver that could not be registered is unregistered. |  |
| + | fixed | `interface/src/rgn/rgn_ioctl.c`, `mhal/rgn/drv/src/linux/rgn_module.c` | Nothing is released on unload, so the `mrgn` device stays registered. |  |

## LDC

| Class | Status | Location | Problem | Note |
|---|---|---|---|---|
| A | fixed | `interface/src/ldc/cv/neon_MI_CV_map_gen.c` `MI_CV_ParseMapJsBuf` | More than 14 distortion values in the JSON text overflow an array on the stack. |  |
| A | fixed | `interface/src/ldc/cv/neon_MI_CV_map_gen.c` `MI_CV_ParseMapJsBuf` | A `module` value that is not a string gives a NULL pointer. |  |
| A | fixed | `interface/src/ldc/cv/neon_MI_CV_map_gen.c` `MI_CV_ParseMapJsBuf` | A calibration text without a zero byte at its end is read past its size. |  |
| A | fixed | `interface/src/ldc/cv/neon_MI_CV_map_gen.c` `MI_CV_ParseMapJsBuf` | A wrong grid size loses the JSON tree. |  |
| A | fixed | `interface/src/ldc/cv/MI_CV_map_gen.c` `MI_CV_ParseStaticPara` | Memory is allocated inside a NEON section, where sleeping is not allowed. | the NEON sections now cover only the number conversions |
| A | fixed | `impl/ldc/mi_ldc_impl.c` `_MI_LDC_IMPL_DestroyChannelWrap` | Destroying an attached channel returns with the device lock held. |  |
| A | fixed | `impl/ldc/mi_ldc_pass.c` `MI_LDC_PASS_Process` | The time log array is indexed by the block number (also `mi_ldc_debug.c:241`). | only blocks inside the array are timed, other blocks show 0 |
| A | fixed | `impl/ldc/mi_ldc_drv.c` `MI_LDC_DRV_UpdateViewRes` | A view number of 16 or more hits `BUG`. |  |
| A | fixed | `impl/ldc/src/ldc_dbin.c` `_LDC_DBIN_GenViewBin` | Counts and offsets in the binary map are trusted. | checked in `_LDC_DBIN_ParseCfg` and `MI_LDC_DRV_UpdateViewRes`; a missing configuration is refused too |
| A | fixed | `impl/ldc/mi_ldc_impl.c` `_MI_LDC_IMPL_SetChnAttr` | The configuration is read and terminated one byte past the end. |  |
| A | fixed | `impl/ldc/mi_ldc_impl.c` `_MI_LDC_IMPL_SetChnAttr` | The X and Y displacement maps share one slot. | a failed call also no longer frees the buffers in use |
| A | fixed | `impl/ldc/mi_ldc_debug.c` `_MI_LDC_DEBUG_ProcDumpViewTableBin` | File names are built without a limit. |  |
| A | fixed | `impl/ldc/src/ldc_cvlib.c` `LDC_CVLIB_UpdateCfg` | Each update loses a handle (also lines 459 and 465). |  |
| B | fixed | `interface/src/ldc/cv/MI_CV_map_gen.c` `MI_CV_GenBIN` | Two allocations are used without a check. | also in `alg_map_gen.c` |
| B | fixed | `interface/src/ldc/cv/MI_CV_Parse.c` `MI_CV_Init` | The failure path uses the NULL handle. |  |
| B | fixed | `impl/ldc/mi_ldc_impl.c` `_MI_LDC_IMPL_CreateDeviceWrap` | The device is cleared before the allocation is checked, and a failed step returns success. |  |
| B | fixed | `impl/ldc/src/ldc_dbin.c` `_LDC_DBIN_GenBins` | An allocation is used without a check. |  |
| B | fixed | `impl/ldc/mi_ldc_drv.c` `MI_LDC_DRV_UpdateViewRes` | When one view fails, the earlier views are lost. |  |
| + | fixed | `impl/ldc/mi_ldc_pass.c` `MI_LDC_PASS_Process` | An error after the view was chosen leaves its reference raised, so the view can never be replaced. |  |
| + | fixed | `impl/ldc/mi_ldc_pass.c` `MI_LDC_PASS_Process` | No usable view, or a block map on an ISP channel, hits `BUG`. | the frame passes without LDC |
| + | fixed | `impl/ldc/src/ldc_dbin.c` `_LDC_DBIN_ParseCfg` | A channel in LDC mode without a configuration crashes. |  |
| + | fixed | `impl/ldc/mi_ldc_genbin.c` `MI_LDC_GENBIN_UpdateCfg` | A failed update loses the library handle. |  |
| + | fixed | `impl/ldc/mi_ldc_genbin.c` `MI_LDC_GENBIN_CheckDynamicParam` | An ISP channel with a binary map hits `BUG` on the first frame. | the map is used; its header and size are checked first, and a bad map makes the frame pass without LDC |
| + | fixed | `impl/ldc/mi_ldc_internal.c` `mi_ldc_Process` | When all three frame slots are in use, the view reference stays raised. | a frame without a free slot is passed on uncorrected before the hardware gets it |
| + | fixed | `impl/ldc/mi_ldc_common.c` `MI_LDC_COMMON_Memcpy` | A failed copy from the application is ignored. | the call returns an error; tested with a bad address |
| + | fixed | `interface/src/ldc/cv/alg_map_gen.c` `ALG_MAP_Undist_Map_Model_1D_TestBD_Dynamic` | The crop size from the JSON text is not limited, so the table size can overflow. | the limit is 8192 grid points a side, more than a 65535-pixel picture needs |
| + | fixed | `impl/ldc/src/ldc_cvlib.c` `_LDC_CVLIB_IsParamNoChanged` | New lens values with the same picture size are treated as "no change". | the lens values are compared too. SigmaStar's module ignores new distortion, focal length and shift values; tested with both modules |
| A | fixed | `impl/ldc/mi_ldc_impl.c` `_MI_LDC_IMPL_DestroyDeviceWrap` | The `/proc` file of the device is removed under the module lock, which its reader takes: both wait for ever, and so does every later open and close of a device. | create and destroy have a lock of their own now |
| A | fixed | `impl/ldc/mi_ldc_debug.c` | Reading the `/proc` file while the device is created or destroyed hits `BUG`. | the read returns an error |

## VENC and the encoder driver

| Class | Status | Location | Problem | Note |
|---|---|---|---|---|
| A | fixed | `impl/venc/mi_venc_impl.c` `_MI_VENC_IMPL_CheckInputTaskStatus` | When the scaler stops before an encoder with a ring binding, the encoder waits for ever for the rest of the frame, and so does the application that unbinds it. Only a restart helps. | while the channel is being unbound or stopped, the encoder is reset after 1.3 seconds and the frame is dropped; its output task is finished too |
| B | fixed | `mhal/vcodec/drv/common/drv_codec_module.c` `DrvVcodecDevReset` | The encoder's own processor and the CPU share a register lock (bank 0x1201, registers 0x12 and 0x13). A reset stops that processor while it may hold the lock, and loading its firmware again then fails. | seen several times while testing the fix above. The lock is taken back while the encoder's clock is off |
| A | fixed | `impl/venc/mi_venc_impl.c` `MI_VENC_IMPL_SetSmartVideoCoding` | The rectangle count is not checked when smart coding is disabled. |  |
| A | fixed | `impl/venc/mi_venc_impl.c` `_MI_VENC_IMPL_DequeueInputTask` | The drop path uses the task pointer before it is set. |  |
| A | fixed | `impl/venc/mi_venc_impl.c` `_MI_VENC_IMPL_OnPreProcessInputTask` | The drop position is written through a NULL channel (also in the enqueue function). |  |
| A | fixed | `impl/venc/mi_venc_impl.c` `MI_VENC_IMPL_GetAvailableCustomMap` | The mutex is released twice on a retry and stays locked when the channel is destroyed. |  |
| A | not a bug | `impl/venc/mi_venc_impl.c` `MI_VENC_IMPL_OnBindInputPort` | The channel comparison looks reversed. | no effect: `mi_sys` refuses to bind an input that is already bound before this check runs |
| A | fixed | `impl/venc/mi_venc_impl.c` `MI_VENC_IMPL_SetSmartVideoCoding` | H.265 rectangles are rounded with 31 instead of 63. |  |
| A | fixed | `impl/venc/mi_venc_impl.c` `_MI_VENC_IMPL_CheckInputTaskStatus` | A cached task is never found because the comparison is after the loop. |  |
| A | fixed | `impl/venc/mi_venc_impl.c` `MI_VENC_ModParam_Init` | The firmware path and one test path are taken from the wrong parameter. |  |
| A | fixed | `impl/venc/mi_venc_impl.c` `MI_VENC_IMPL_SetMaxStreamCnt` | A stream count of 0, which only the library refuses, ends in BUG() at the first start of the channel. |  |
| B | fixed | `impl/venc/mi_venc_impl.c` `_MI_VENC_IMPL_DequeueInputTask` | After a failed hardware reset the drop path runs a second time. |  |
| B | fixed | `impl/venc/mi_venc_impl.c` `MI_VENC_IMPL_CreateChn` | The new channel is cleared before the allocation is checked (also the device structure). |  |
| B | fixed | `impl/venc/mi_venc_impl.c` `MI_VENC_IMPL_StartRecvPicEx` | A failed start frees the buffers but does not mark them as missing. |  |
| B | fixed | `impl/venc/mi_venc_impl.c` `MI_VENC_IMPL_StopRecvPic` | A blocking stop waits for ever for a task that never ends. | it returns "not ready" after 10 s |
| B | fixed | `impl/venc/mi_venc_impl.c` `MI_VENC_IMPL_SetSmartVideoCoding` | The result of the memory mapping is not checked. |  |
| B | fixed | `mhal/vcodec/drv/common/drv_codec_module.c` `DrvVcodecIrqHandler` | With no matching instance the interrupt is not cleared, and the instance number is used before its check. | the normal clear sequence runs |
| B | fixed | `mhal/vcodec/drv/common/drv_codec_module.c` `DrvVcodecIrqHandler` | The wait for the bus has no limit. | about 10 ms |
| A | fixed | `mhal/vcodec/drv/sstar_v2/vdi/vdi.c` `DrvVcodecVdiFioWriteRegister` | The value is used as the register number, so the bus of the encoder is not stopped before a reset and not released after it. | the mercury6 module uses the register number |
| B | fixed | `mhal/vcodec/drv/sstar_v2/vdi/vdi.c` `DrvVcodecVdiWaitBusBusy` | Three wait functions do not use their timeout. |  |
| B | fixed | `mhal/vcodec/drv/sstar_v2/vpuapi/vpuapi.c` `_DrvVcodecVpuApiInitializeVpu` | The semaphore loop has no limit. |  |
| B | fixed | `mhal/vcodec/drv/sstar_v2/vpuapi/vpuapifunc.c` `DrvVcodecVpuFuncGetInstOfCodec` | The slot stays used when an instance cannot be opened. |  |
| B | fixed | `mhal/vcodec/drv/sstar_v2/venc/drv_venc_wrapper.c` `MHAL_VENC_Wrapper_CreateInstance` | A failed allocation unlocks a mutex that was never taken. |  |
| B | fixed | `mhal/vcodec/drv/sstar_v2/venc/drv_venc_wrapper.c` `_VencWrapperSetSequenceInfo` | Start and stop of a stream repeat without a limit while the encoder is busy. | limit of about 3 s for start and 10 s for stop |
| B | fixed | `mhal/vcodec/drv/sstar_v2/venc/drv_venc_wrapper.c` `MHAL_VENC_Wrapper_DestroyDevice` | A failed stop leaves the device half removed. |  |
| B | fixed | `mhal/vcodec/drv/common/linux/drv_venc_sys.c` `_DrvVcodecSysClockGet` | The clock list loop does not move on when it skips an entry. |  |
| B | fixed | `mhal/vcodec/drv/jpe/sstar_v3/mhal_jpe.c` `MHAL_JPE_CreateInstance` | The release function is called with NULL when no instance can be created. |  |
| A | fixed | `impl/venc/mi_venc_impl.c` `MI_VENC_IMPL_DestroyChn` | A channel cannot be destroyed while the application holds one of its pictures. The library has then already removed their memory from the program, and releasing them no longer reaches the driver: the channel and the device stay, and later recordings get no pictures. | held pictures no longer stop the channel from being destroyed; tested in QEMU only |
| A | fixed | `impl/venc/mi_venc_impl.c` `MI_VENC_IMPL_StartRecvPicEx` | A stop that ends with "busy" has already switched off the channel's ports, but the channel still counts as started. The next start does nothing and no more pictures come. | the start switches the ports on again, or returns the error and tries again at the next start; tested in QEMU only |
| A | fixed | `impl/venc/mi_venc_impl.c` `MI_VENC_IMPL_StopRecvPic`, `MI_VENC_IMPL_DestroyChn`, `_MI_VENC_IMPL_StopMiDevice` | The waits for a running picture end at once when a signal is pending. After `kill -9` the limit of 10 s is over in no time, so the device stays, the next recording gets no pictures and unloading the module crashes the kernel. | the waits cannot be interrupted; tested in QEMU only |
| B | fixed | `impl/venc/mi_venc_impl.c` `_MI_VENC_IMPL_DequeueInputTask` | The time of a dropped picture counts as encoding time. The time limit is made from that average, so it doubles with every picture that the encoder does not finish. | only finished pictures count; tested in QEMU only |
| + | fixed | `impl/venc/mi_venc_impl.c` `MI_VENC_IMPL_DeInitDev` | When stopping the device failed, it was already marked as gone, so its thread stayed alive and the kernel crashed after the module was unloaded. | when a device cannot be stopped, the module refuses to be unloaded until a later program has stopped it; tested in QEMU only |
| + | fixed | `impl/venc/mi_venc_impl.c` `MI_VENC_IMPL_InitDev` | A device number that the chip does not have stops the kernel. | an error is returned |
| + | fixed | `impl/venc/mi_venc_impl.c` `MI_VENC_IMPL_CreateChn` | User rate control without a registered callback calls address 0. | "not supported" is returned |
| + | fixed | `mhal/vcodec/drv/sstar_v2/vpuapi/wave/wave5.c` `DrvVcodecWave5VpuEncGetResult` | A frame index from the encoder firmware is used on a table without an upper limit. |  |
| + | fixed | `mhal/vcodec/drv/jpe/sstar_v3/drv_jpe_dev.c` `DrvJpeDevBspRingUpdateAddrInfo` | A JPEG interrupt without a running task reads through NULL. |  |
| + | fixed | `mhal/vcodec/drv/sstar_v2/vpuapi/vpuapifunc.c` `DrvVcodecVpuFuncLockCore` | The loop has no limit. | the wait ends after about a second with an error, and all callers check it |
| + | fixed | `mhal/vcodec/drv/sstar_v2/vpuapi/vpuapi.c` `DrvVcodecVpuApiGetCodecInstance` | The slot stays used when the second allocation fails. | the slot is released |
| + | fixed | `mhal/vcodec/drv/sstar_v2/venc/drv_venc_wrapper.c` `MHAL_VENC_Wrapper_CreateInstance` | Returns success when no codec instance is left, with the memory already freed. |  |
| + | fixed | `mhal/chip_common/vcodec/drv/sstar_v2/venc/mhal_venc.c` `MHAL_VENC_Init` | When the JPEG encoder fails to start, the video encoder stays registered. |  |

## AI

| Class | Status | Location | Problem | Note |
|---|---|---|---|---|
| A | fixed | `impl/ai/mi_ai_impl.c` `MI_AI_IMPL_SetMute` | The group number indexes the lock array before it is checked, and failed checks return with both locks held. |  |
| A | fixed | `impl/ai/mi_ai_impl.c` `_MI_AI_IMPL_GetI2sRxUsingStateFromAttachIf` | I2S interfaces B, C and D write past a one-entry array. |  |
| A | fixed | `impl/ai/mi_ai_impl.c` `_MI_AI_IMPL_ProcDumpMhalChn` | On a parameter error a write lock is released that was never taken (also in _MI_AI_IMPL_ProcDumpMiChn). | a dump file that cannot be opened no longer crashes either |
| A | fixed | `impl/ai/mi_ai_impl.c` `_MI_AI_IMPL_OnPollingAsyncOutputTaskConfigCb` | When the device is not started, a mutex is unlocked that was never taken (also in the enqueue callback). |  |
| B | fixed | `impl/ai/mi_ai_impl.c` `MI_AI_IMPL_EnableChnGrp` | A channel stays enabled when its output port cannot be enabled. |  |
| + | fixed | `impl/ai/mi_ai_impl.c` `MI_AI_IMPL_AttachIf` | The DMA stays open when attaching fails. | the DMA is closed on every error path |
| + | fixed | `interface/src/ai/ai_ioctl.c` `MI_AI_IOCTL_AttachIf` | More than four interfaces overflow an array on the kernel stack before the count is checked. |  |

## AO

| Class | Status | Location | Problem | Note |
|---|---|---|---|---|
| + | fixed | `impl/ao/mi_ao_impl.c` `_MI_AO_IMPL_AttachIf` | The output stays muted after the first open, while the driver reports 0 dB and not muted. | the reported volume and mute are written when the first interface is attached |
| A | fixed | `impl/ao/mi_ao_impl.c` `MI_AO_IMPL_Write` | The byte count is not compared with the size of the output buffer. | the user library already refuses the same sizes |
| A | fixed | `impl/ao/mi_ao_impl.c` `MI_AO_IMPL_GetIfMute` | The interface bit is used as an index into a 6-entry table. | the function now returns the value that was set |
| A | fixed | `impl/ao/mi_ao_impl.c` `_MI_AO_IMPL_ProcDumpPcmData` | The dump file is closed without the lock of the write path. |  |
| B | fixed | `impl/ao/mi_ao_impl.c` `MI_AO_IMPL_Write` | The write and start loops repeat for ever with the locks held. | "busy" is returned after 3 failures |
| B | fixed | `impl/ao/mi_ao_impl.c` `_MI_AO_IMPL_AttachIf` | The first channel stays attached when the second fails. |  |
| + | fixed | `impl/ao/mi_ao_impl.c` `MI_AO_IMPL_Close` | A PCM dump file that is still open when the device closes is never closed. | closed with the device |

## Audio driver

| Class | Status | Location | Problem | Note |
|---|---|---|---|---|
| A | fixed | `mhal/aio/drv/src/common/drv_audio.c` `_AudDmaRdCopyI32` | The copy functions for 32-bit samples are empty. | the three empty functions copy now. MI_AI and MI_AO accept only 16-bit samples, so only a direct caller of the driver can reach them; not tested with sound |
| B | fixed | `mhal/aio/drv/src/common/drv_audio.c` `DrvAudOpenDma` | A failed DMA start loses the buffer and the interrupt. | also when the prepare step after it fails |

## IPU

| Class | Status | Location | Problem | Note |
|---|---|---|---|---|
| A | fixed | `impl/ipu/ipu_v2/src/interface.c` `MI_IPU_IMPL_CreateDev`, `MI_IPU_IMPL_DestroyDev` | The number of the variable group from the application is not checked, so a number above 3 writes behind two tables. | creating and destroying the device then return an error; tested in QEMU only |
| A | fixed | `impl/ipu/ipu_v2/src/interface.c` `MI_IPU_IMPL_Invoke`, `MI_IPU_IMPL_DestroyCHN`, `MI_IPU_IMPL_PutChannelId`, `MI_IPU_IMPL_CreateCHN` | A job on a channel that does not exist crashes the kernel, and a channel can be destroyed while its jobs run. The number of a live channel can be released, and a channel can be created on a number that nobody asked for. | such calls return an error; destroying a channel waits for its jobs; tested in QEMU only |
| A | fixed | `impl/ipu/ipu_v2/src/interface.c` `MI_IPU_IMPL_CreateCHN`, `MI_IPU_IMPL_Invoke` | The addresses of the model, its commands, the MMU table and the tensors go from the application to the IPU unchecked, so it can read and write any memory. | addresses outside of the MMA heaps now return an error; tested in QEMU only |
| A | fixed | `impl/ipu/ipu_v2/src/interface.c` `MI_IPU_IMPL_PutChannelId`, `MI_IPU_IMPL_CreateCHN`, `MI_IPU_IMPL_DestroyCHN`, `MI_IPU_IMPL_Invoke` | Every process can release, create, destroy and run the channels of another one. | only the process that got the number may use it, and its children that use the same open device; tested in QEMU only |
| A | fixed | `impl/ipu/ipu_v2/src/interface.c` `MI_IPU_IMPL_CreateCHN`, `MI_IPU_IMPL_Invoke` | The numbers of batch types, jobs and tensors from the application are not checked against the tables they fill, so they write over the kernel stack and heap. | such calls return an error; tested in QEMU only |
| A | fixed | `impl/ipu/ipu_v2/src/interface.c` `MI_IPU_TrackThreadExit` | A process that opens the device twice loses all its channels and the device when it closes one of the two. The cleanup also takes its locks in the opposite order of the calls, so it can hang together with a thread that gets or releases a channel. | the cleanup now comes with the last close of the process; tested in QEMU only |
| A | fixed | `impl/ipu/ipu_v2/src/interface.c` `MI_IPU_IMPL_Invoke` | The batch type of a job is not compared with the number of types that the model has. For a type that is missing the IPU starts with commands at address 0. | such a job returns an error; tested in QEMU only |
| B | fixed | `impl/ipu/ipu_v2/src/task.c` `MI_IPU_PostTask` | A job that times out waits for a lock that creating and destroying the device hold while they wait for this job. Both hang for good, and every later job too. | the job gives the IPU back without that lock; tested in QEMU only |
| A | fixed | `impl/ipu/ipu_v2/src/task.c` `MI_IPU_PostTask`, _MI_IPU_ResumeTaskEntity | A job of several runs stops between two of them when the variable buffer has to change. It wakes the other side and waits with the same semaphore, so it can take its own wake-up. Then the buffer changes while the IPU uses it, or both hang. | a second semaphore for the way back; tested in QEMU only |
| A | fixed | `impl/ipu/ipu_v2/src/task.c` `MI_IPU_PostTask` | A job of several runs takes the lock of the device again before each run. Creating and destroying the device hold it while they wait for the job, so both can hang. | the job keeps the IPU between its runs and needs the lock only for the first; tested in QEMU only |
| B | fixed | `impl/ipu/ipu_v2/src/interface.c` `MI_IPU_IMPL_CreateDev` | Starting the device again marks all channel numbers as free, also those of live channels. The next channel then gets a number that is in use and cannot be created. | the numbers stay taken; tested in QEMU only |
| B | fixed | `impl/ipu/ipu_v2/src/task.c` _MI_IPU_IncreaseVariable, _MI_IPU_DecreaseVariable | Without memory the task queue stays stopped. | the queue always starts again; the old size is allocated again if possible, otherwise inferences return an error |
| B | fixed | `impl/ipu/ipu_v2/src/interface.c` `ipu_log_store` | The old log buffer is freed while the hardware still uses it. |  |
| B | not a bug | `impl/ipu/ipu_v2/src/interface.c` `MI_IPU_TrackThreadInit` | A failed allocation counts the thread without a record. | the exit function lowers the counter with or without a record |
| B | fixed | `impl/ipu/ipu_v2/src/interface.c` `MI_IPU_IMPL_GetChannelId` | Success is returned when no channel is free. | the number 256 is still written, because the library tests for it |
| B | fixed | `impl/ipu/ipu_v2/src/irq.c` `MI_IPU_CCIF_dev_init` | A failed interrupt request is only logged. | creating the device then returns an error |
| + | fixed | `interface/src/ipu/ipu_v2/ipu_ioctl.c` | There is no unload code. The interrupt handler, `/sys/dla` and the register mappings stay after the module is gone, and the kernel crashes on the next load or when `/proc/interrupts` is read. | seen on a camera |

## shadow

| Class | Status | Location | Problem | Note |
|---|---|---|---|---|
| A | fixed | `impl/shadow/mi_shadow_impl.c` MI_SHADOW_IMPL_GetPortBuf and three others | A mutex that was never taken is released. |  |
| A | fixed | `impl/shadow/mi_shadow_impl.c` `MI_SHADOW_IMPL_RegisterDev` | The channel count from the application is not limited. | limit 72, the same as in sys |
| A | fixed | `impl/shadow/mi_shadow_impl.c` `MI_SHADOW_IMPL_OnDumpDevAttr` | Text from the application is used as a format string. |  |
| A | fixed | `impl/shadow/mi_shadow_impl.c` `MI_SHADOW_IMPL_WaitOnInputTaskAvailable` | A timeout or an unknown device returns success. |  |
| A | fixed | `impl/shadow/mi_shadow_impl.c` `MI_SHADOW_IMPL_WaitCallBack` | The timeout of the caller is ignored. | up to one second; longer waits still end after one second, because the device list is locked meanwhile |
| B | fixed | `impl/shadow/mi_shadow_impl.c` `MI_SHADOW_IMPL_RegisterDev` | Without memory the function returns with the lock held and loses memory. |  |
| B | fixed | `impl/shadow/mi_shadow_impl.c` `MI_SHADOW_IMPL_GetPortBuf` | A failed id allocation is returned as success. |  |
| + | fixed | `impl/shadow/mi_shadow_impl.c` channel, port and buffer configuration calls | Device handle, channel and port numbers from the application are not checked. |  |

## Class C: harmless

Line numbers are those of the first version of the source.
Most of these paths cannot be reached in a test; the fixes were checked by reading.

### interface (ioctl layer)

- `interface/src/venc/venc_ioctl.c:1143` `MI_VENC_IOCTL_FreeResource`: "DeInit" is logged when one process exits, also when the module stays started. **Fixed.**

### sys

- `impl/sys/mi_sys_chunk.c:277` `MI_SYS_Chunk_ReCountMemPeak`: the debug command for the peak size changes the first heap whose name does not match. **Fixed.**
- `impl/sys/mi_sys_chunk.c:905` `MI_SYS_Chunk_Shrink`: the lock is taken before the magic number is checked (also 960 and 1088). **Fixed.**
- `impl/sys/mi_sys_pass.c:3457` `MI_SYS_Pass_NotifySyncDevConfig`: range checks are off by one (also 3492), and the condition at 3500 is never true. **Fixed.**
- `impl/sys/mi_sys_adaptor_heap.c`, `impl/sys/mi_sys_directbuf_cust_heap.c`: mapping a buffer with several planes of a custom heap into an application uses the user address as a pointer to a table in the kernel, and mapping a buffer of a direct task maps the start of the memory. **Fixed:** such a buffer has its table now, as in the MMA heap; buffers of a direct task have no mapping and give an error. Nothing in the module maps one today.
- `impl/sys/mi_sys_cmdq.c:187` `MI_SYS_Cmdq_GetCMDQ`: a pointer is used before its NULL check (also `mi_sys_frc.c:31` and `mi_sys_poll.c:29`). **Fixed.**
- `impl/sys/mi_sys_directbuf_cust_heap.c:39` `MI_SYS_Directbuf_HeapAlloc`: the memory is allocated only when it already exists. **Fixed:** the branch could never run and is gone; the heap only counts its buffers.
- `impl/sys/mi_sys_ringpool.c:51` `MI_SYS_Ringpool_Create`: the number of records is not limited; `:1032` has no caller. **Fixed.**
- `impl/sys/mi_sys_mma_heap.c:1038` `_MI_SYS_Mma_AllocatorVmapKern`: a second kernel mapping of the same buffer returns the address of the pointer array, not of the mapping; no path that maps twice was found. **Fixed.**
- `impl/sys/mi_sys_vma.c:238` `MI_SYS_Vma_MmapToUserVirAddr`: a log line has `%d` without an argument. **Fixed.**
- `impl/sys/mi_sys_impl.c:2628` `MI_SYS_IMPL_BindChnPortWithParam`: a success message is printed after a failure. **Fixed.**
- `impl/sys/mi_sys_impl.c:3951` `MI_SYS_IMPL_DisableOutputPort`: the bare number 0x12 is returned instead of an error code. **Fixed.**
- `impl/sys/mi_sys_impl.c:780` `MI_SYS_IMPL_MmapBufToMultiUserVirAddr`: objects from a slab cache are freed with `kfree` (also 790), and the cache at 1970 is never destroyed. **Fixed.**
- `impl/sys/mi_sys_impl.c:3327` `MI_SYS_IMPL_GetChnOutputPortDepth`: the depth query is refused only when both pointers are NULL; the callers always pass both. **Fixed.**
- `impl/sys/mi_sys_impl.c:3171` `MI_SYS_IMPL_SetChnMMAConf`: the memory setting is refused when another device earlier in the list uses the MMU. **Fixed:** only the device itself counts. Setting it for other modules after the encoder was created works now.
- `impl/sys/mi_sys_impl.c:3579` `MI_SYS_IMPL_ChnInputPortPutBuf`: a buffer is unmapped even if it was never mapped. **Fixed.**

### isp and ispmid

- `impl/isp/mi_isp_pass.c:1202` `MI_ISP_PASS_OnEnqueueInputTask`: the private data of the output is set twice. **Fixed.**
- `mhal/isp/hal/infinity6c/src/hal_isp.c:3435` `HalIspIrqResetIp`: this partial reset puts the 4:2:0 DMA into reset and does not take it out again; the full reset does. **Fixed.**
- `mhal/isp/hal/infinity6c/src/hal_isp.c:8973` `HalIspShowInfo`: the terminator of the information page could be written past its end. **Fixed.**
- `mhal/ispmid/src/common/isp_api_iq.c:3046` `MI_ISP_IQ_ApiExecuteCmd`: more than 6 parameters overflow a stack array, and the file loader at 3134 never ends on a wrong magic number; neither has a caller. **Fixed.**
- `mhal/ispmid/src/linux/libcamera_poll.c:418` `IspMid_CusApi_fread`: the lengths in an event are trusted, but nothing sends such events. **Fixed.**
- `mhal/ispmid/src/common/libcamera.c:10000` `IspMidEarlyInit`: only a quarter of a table is cleared (also 10055). **Fixed.**
- `mhal/ispmid/src/common/libcamera.c:9069` `CameraIsp_CaptureHdrRawRdmaDoneProc`: the device number changes between lock and unlock (also 9142); this chip has only one device. **Fixed.**
- `mhal/ispmid/src/common/libcamera.c:10557` `CameraIsp_CheckOpenAttrParamValid`: the limit check lets one channel number too many pass. **Fixed.**
- `mhal/ispmid/src/common/libcamera.c:3895` `FrameDoneProcFrameMode`: a flag is not reset in the loop, so the IQ step can run once more than needed. **Fixed.** Brightness and colour on the camera did not change.
- `mhal/ispmid/src/linux/libcamera_module.c:367` `IspGetRiuAddrBase`: the register area is mapped on each call and never unmapped. **Fixed.**

### sensor and CSI

- `mhal/csi/drv/src/common/drv_csi_isr.c:180` `DrvCsiIsrHandler`: errors of virtual channel 2 are counted for channel 3. **Fixed.**
- `mhal/sensorif/drv/mhal_src/mhal_sensorif.c:625` `MHal_SNR_SetAnadecSrcAttr`: the value is written to the wrong structure field. **Fixed.**

### vif

- `impl/vif/mi_vif_debug.c:243` `MI_VIF_DEBUG_ChangeBuf`: a remainder is taken with a divisor that can be zero. **Fixed.**
- `mhal/vif/drv/src/linux/vif_sys_linux.c:216` `_DrvVifInitCommon`: the wrong device-tree property is used as a count. **Fixed.**
- `mhal/vif/drv/mhal/mhal_vif.c:255` `MHal_VIF_DevSetConfig`: a return leaves the lock held, but it cannot be reached. **Fixed.**

### scl, command queue and mload

- `impl/scl/mi_scl_check.c:397` `MI_SCL_CHECK_InputSizeValid`: checks that never fail or test the wrong value (also 78, 100 and 665). **Fixed.** A 4:2:2 input below 16x16 and a pixel format without a known plane count are now refused, as the messages say.
- `mhal/vpe/hal/infinity6c/src/hal_scl_utility.c:50` `_HAL_SCL_UTILITY_GetBufInfo`: 1000 SRAM commands are allowed, but only 336 are allocated; no path that needs more was found. **Fixed.**
- `mhal/vpe/hal/infinity6c/src/hal_scl_chip.c:790` `_HAL_SCL_CHIP_SetRdmaEn`: a 4-plane input would write past 3-entry arrays; no such input format is used. **Fixed:** at most three planes are switched on.
- `mhal/cmdq/drv/src/drv_cmdq.c:1446` `MDrvCmdqCmdDelay`: the delay function reads the interrupt mask with a wrong id. **Fixed.**

### rgn

- `impl/rgn/mi_rgn_drv.c:811` `_MI_RGN_DRV_GetChnPortListHead`: the channel number is not compared, so two channels in the same hash bucket would be mixed up; this does not happen for channels below 64. **Fixed.**
- `impl/rgn/mi_rgn_drv.c:756` `_MI_RGN_DRV_GetModTypeCapability`: the X overlap value is stored in the general overlap field. **Fixed.**
- `impl/rgn/mi_rgn_drv.c:2560` `_MI_RGN_DRV_UpdateFrontBuffer`: success is returned for a wrong index (also 2594). **Fixed.**
- `impl/rgn/mi_rgn_impl.c:797` `_MI_RGN_IMPL_DumpChannelPortInfo`: a structure on the stack is not cleared. **Fixed.**

### venc and the encoder driver

- `impl/venc/mi_venc_impl.c:15907` `MI_VENC_IMPL_GetH265Trans`: the Cb offset is returned as the common chroma offset. **Not a bug:** the set function writes the common value to both Cb and Cr.
- `impl/venc/mi_venc_impl.c:13040` `_MI_VENC_IMPL_MhalVencGetParam`: the get function checks the pointer of the set function. **Fixed.**
- `mhal/vcodec/drv/sstar_v2/venc/drv_venc_wrapper.c:1646` `_VencWrapperSetParamStreamOff`: NULL is logged and then used; the callers never pass NULL. **Fixed.**
- `mhal/vcodec/drv/sstar_v2/venc/drv_venc_wrapper.c:2461` `MHAL_VENC_Wrapper_CreateInstance`: a log call has more arguments than its text uses. **Fixed.**

### ldc

- `impl/ldc/mi_ldc_impl.c:981` `_MI_LDC_IMPL_CreateChannelWrap`: channel number 16 passes the check. **Fixed.**
- `impl/ldc/mi_ldc_impl.c:281` `_MI_LDC_IMPL_SetChnAttr`: success is returned for a mode that is not supported. **Fixed:** the call returns `MI_ERR_LDC_NOT_SUPPORT`. A channel created without a mode is still accepted, because the mode can be set later.
- `impl/ldc/mi_ldc_pass.c:258` `_MI_LDC_PASS_MapXProcess`: a grid size of 0 is used as a divisor. **Not a bug:** grid size 0 is refused when the table is loaded.
- `mhal/ldc/drv/src/drv_ldc.c:137` `DrvLdcDeviceIsrFunction`: a pointer is used before its NULL check, and a positive error from the registration at 52 is taken as success. **Fixed.**

### audio

- `mhal/aio/hal/infinity6c/src/hal_audio.c:2440` `HalAudDmaClearInt`: clearing the input interrupt waits for the output bit. **Fixed:** each direction waits for the bit it cleared. Tested with sound input on the camera.
- `mhal/aio/hal/infinity6c/src/hal_audio.c:3253` `HalAudDigMicSetGain`: the gain is written before its range check. **Fixed.**
- `mhal/aio/drv/src/common/mhal_audio.c:1779` `MHAL_AUDIO_AO_Config`: the bare number 3 is returned instead of an error code. **Fixed.**

### ipu

- `impl/ipu/ipu_v2/src/interface.c:1047` `ipu_log_store`: the wrong size is tested, and bytes are compared with units of 32 bytes, so the log buffer is allocated again each time. **Fixed.**
- `impl/ipu/ipu_v2/src/task.c:262` `hal_swdisp_isr_handle`: a result is ignored. **Fixed.**
