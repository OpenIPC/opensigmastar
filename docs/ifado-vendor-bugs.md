# Ifado: SigmaStar bugs found

Bugs found in SigmaStar's Ifado kernel module `sstar_mi.ko` (Linux 5.10.117)
while rebuilding it from the binary. The fixes were tested in QEMU, in an
instruction emulator and by reading the code, not on a camera. The interface to
SigmaStar's libraries is unchanged. Classes and status are those of
[infinity6c-vendor-bugs.md](infinity6c-vendor-bugs.md).

Locations are relative to `kernel/ifado/`.

## ISP

`hal/` is short for `impl/isp/hal_common/`.

| Class | Status | Location | Problem | Note |
|---|---|---|---|---|
| A | fixed | `impl/isp/mi_isp_impl.c` SetIQApiData, GetIQApiData | The data length from the application is not checked; above 81920 bytes the call reads or writes past the kernel buffer. | the stock module crashes in QEMU; such a length is refused now |
| A | fixed | `impl/isp/mi_isp_impl.c` `MI_ISP_IMPL_GetIQApiData` | A failed copy to the application is reported as success. |  |
| A | fixed | `impl/isp/mi_isp_impl.c` `MI_ISP_IMPL_LoadPortZoomTable` | The table size overflows for a large entry count, and the copy reads up to 63 bytes past the caller's table. |  |
| A | fixed | `impl/isp/mi_isp_impl.c` `MI_ISP_IMPL_StartPortZoom` | The attribute pointer is used before its NULL check. |  |
| A | fixed | `impl/isp/mi_isp_impl.c` `MI_ISP_IMPL_GetOutputPortParam` | The channel stays locked when the port does not exist. |  |
| A | fixed | `impl/isp/mi_isp_modparam.c` | Arrays of the JSON settings are read with the size in bytes as the number of entries, so a longer JSON array writes past them. | the same call is wrong in other modules |
| A | fixed | `impl/isp/mi_isp_modparam.c` `setsnrpadsort` | The channel comes from the wrong array and only the first group is loaded. |  |
| A | fixed | `impl/isp/mi_isp_pass.c` | The realtime bind counter stays raised after a failed bind and is lowered by an unbind that was not realtime. |  |
| A | fixed | `impl/isp/mi_isp_trans.c` | 64-bit metadata addresses are copied over 32-bit ones as one block. |  |
| A | fixed | `impl/isp/hal_common/ifado/ispalgo/iq_api.c` pIQ_Cali_LSC_Apply, pIQ_Cali_ALSC_Apply | Calibration data with a bad header is still processed and writes past stack and heap arrays. |  |
| A | fixed | `impl/isp/hal_common/ifado/ispalgo/iq_api.c` `pIQ_Cali_ALSC_Apply` | A grid of 27 columns copies 27 step sizes into 26 entries. |  |
| A | fixed | `impl/isp/hal_common/ifado/ispalgo/iq_api.c` `pIQ_Cali_ALSC_Apply` | The relative lens-shading path writes rows without the 27-column step, so a narrower grid is wrong. |  |
| A | fixed | `impl/isp/hal_common/ifado/ispalgo/iq_api.c` `pIQ_Cali_LSC_Apply` | 32 entries are copied from tables that can be shorter. |  |
| A | fixed | `impl/isp/hal_common/ifado/ispalgo/iq_api.c` `pIQ_Cali_AWB_Apply` | Division by zero for calibration data with a zero gain. |  |
| A | fixed | `impl/isp/hal_common/ifado/ispalgo/iq_api.c` `pIQ_Cali_NE_Apply` | More than 11 noise segments write past the 12 nodes of the tuning block. |  |
| A | fixed | `impl/isp/hal_common/ifado/ispalgo/iq_api.c` `IQ_API20_SET_ALSC` | The grid size from the application is not checked; above 27x17 it writes past the table. | such a grid is refused |
| A | fixed | `impl/isp/hal_common/ifado/ispalgo/iq_api.c` `IQ_EeDeringSum` | A tuning byte indexes a 16-entry table without a check. | limited to 15 |
| A | fixed | `impl/isp/hal_common/ifado/ispalgo/iq_api.c` `IQ_API20_SET_GAMA_C2A` | Adaptive gamma: a blend ratio of 0 (nothing reported yet) wraps to 65535 and gives a random curve. | the normal curve is used |
| A | fixed | `impl/isp/hal_common/ispmid/isplog.c` `IspLogPrintTimeStamp` | The time log runs past its buffer. |  |
| A | fixed | `impl/isp/hal_common/ispmid/libcamera.c` `LIBCAMERA_CameraIspGetHistoStats` | The second histogram is copied from the wrong address. |  |
| A | fixed | `impl/isp/hal_common/ispmid/libcamera_io.c` `MS_CAM_IspApiGet` | Reading the autofocus gamma mode writes the caller's buffer into the settings instead. |  |
| A | fixed | `linux/init/isp/ispmid_init.c` `LIBCAMERA_MODULE_CameraReadIqData` | A root path of up to 127 characters is printed into 64 bytes. |  |
| B | fixed | `linux/init/isp/ispmid_init.c` `LIBCAMERA_POLL_IspmidAlgoEvent` | An unknown algorithm type writes through a NULL pointer. |  |
| B | fixed | `linux/init/isp/ispmid_init.c` | The register window is mapped again on every call, and failed device registration is not reported. |  |
| B | fixed | `impl/isp/hal_common/ispmid/libcamera.c` `LIBCAMERA_CameraIspAlgoLoadIqFile` | The tuning buffer is read although its mapping failed. |  |
| B | fixed | `impl/isp/hal_common/ispmid/libcamera.c` | The channel pointer is used before its NULL check, and only part of a device table is cleared. |  |
| B | fixed | `impl/isp/hal_common/ispalgo/drv_ms_rwcfg.c`, `impl/isp/hal_common/ispalgo/drv_cam_iq.c`, `impl/isp/hal_common/ifado/ispalgo/iq_shadow.c`, `impl/isp/hal_common/ifado/ispalgo/iq_api.c` | Allocations are used without a check. |  |
| B | fixed | `impl/isp/hal_common/ispalgo/isp_iq_if.c` `DrvAlgo_IF_IQ_SetWDRCURVE_Param` | The NULL check of the handle does not stop the copy. |  |
| B | fixed | `impl/isp/hal_common/isp/drv_isp_isr.c` `DRV_ISP_ISR_ForceIpReset` | The handle is used before its NULL check. |  |
| B | fixed | `impl/isp/hal_common/ifado/isp/hal_isp.c` `_HalIspCheckRstSgdma` | The reset handles the first image output DMA twice and never the third. | Infinity6c resets the third one there |
| B | fixed | `impl/isp/hal_common/ifado/ispalgo/iq_shadow.c` `IspRegSetWDRLOC_LocalSizeEX` | Division by zero for a picture without a size. |  |
| B | fixed | `impl/isp/mi_isp_impl.c` CreateDevice, CreateChannel, Init | After a failed step the interrupt, locks, instances and the 3A group stay in use. |  |
| B | fixed | `impl/isp/mi_isp_impl.c` `MI_ISP_IMPL_DestroyChannel` | The 3A group of a channel with several planes is released twice. |  |
| B | fixed | `impl/isp/mi_isp_drvcfg.c` `_GetSensorId` | The sensor of the second plane is taken from the first plane's bits. |  |
| B | fixed | `impl/isp/mi_isp_debug.c` | The plane count is not limited to the array, and failed mappings are used. |  |
| A | fixed | `impl/isp/hal_common/ispmid/common_isp.c` `COMMON_ISP_Close` | A channel that was created and never started is not counted, so destroying it resets and switches off the ISP under the channel that streams. | the first channel stopped for good in QEMU on the stock module |
| B | fixed | `impl/isp/hal_common/ispalgo/iq_utility.c` `Get_Uniform_Rows_average`, `Get_Color_Ratio` | Auto shading: a perfectly even picture divides by zero and gives a ratio of 0. |  |
| B | fixed | `impl/isp/hal_common/ispalgo/iq_utility.c` `Check_Shading_Performance` | The zero check for the vertical samples looks at the horizontal ones. |  |
| B | fixed | `impl/isp/hal_common/ifado/ispalgo/iq_api.c` `IQ_API20_SET_WDRCurveFull`, `IQ_API20_SET_WDR_LOC` | `u8GlobalDarkToneEnhance` indexes a 16-entry table without a check. | limited to 15 |
| B | fixed | `impl/isp/hal_common/ifado/ispalgo/iq_regset.c` `IQ_Patch_WDRLOC_calc_defog`, `impl/isp/hal_common/ispalgo/drv_cam_autoexposure_simple.c` | Division by zero when there are no statistics. |  |
| A | open | `impl/isp/hal_common/ifado/ispalgo/iq_regset.c` `IQ_CCM_SaturctionCalc` | The colour matrix is changed while it is still being read. | a fix changes the colours of existing tuning files; needs a picture comparison on a camera |

## Common

| Class | Status | Location | Problem | Note |
|---|---|---|---|---|
| A | fixed | `interface/src/common/device.c` `MI_DEVICE_Ioctl` | A failed copy of the ioctl header is ignored, and the stack contents are used as address and length. |  |
| A | fixed | `interface/src/common/device.c` `MI_DEVICE_Ioctl` | A test ioctl without an argument runs the entry of the normal table, and an entry without a function is called. |  |
| A | fixed | `interface/src/common/device.c` `MI_DEVICE_Ioctl` | An ioctl that needs a structure is run with a NULL pointer when the caller passes none. | -EINVAL now |
| A | fixed | `interface/src/common/device.c` `MI_DEVICE_Ioctl` | The buffer of a read ioctl is not cleared, so kernel heap contents reach the application when the call fails. |  |
| B | fixed | `interface/src/common/device.c` `MI_DEVICE_Open` | Opening a minor number without a device uses the list head as a device. |  |
| B | fixed | `interface/src/common/device.c` `MI_DEVICE_Register` | The minor number stays taken when the device node cannot be created. |  |
| B | fixed | `interface/src/common/common_process.c` `MI_COMMON_AddResource` | The process list stays locked when an allocation fails. |  |
| A | fixed | `impl/common/mi_common_cjson.c` `_getAllPath` | Paths of up to 128 characters are copied into 64 bytes on the stack. |  |
| B | fixed | `impl/common/mi_common_cjson.c` `mi_common_CjsonLoad` | A file that cannot be opened is still read and closed. |  |
| B | fixed | `impl/common/mi_common_cjson.c` `mi_common_CjsonAddCustomerCjson` | The parsed file is lost when the list entry cannot be allocated. |  |
| A | fixed | `impl/common/mi_common_modparam.c` `mi_common_ModParamDelete` | The pointer to the freed settings stays set; writing a bad path to /proc/mi_modules/mi_common/modparam leaves later readers with freed memory. |  |
| A | fixed | `impl/common/mi_common_modparam.c` `MI_COMMON_MODPARAM_GETSTRING` | The buffer size is ignored, and a value that is not a string is printed through NULL. |  |
| A | fixed | `impl/scl/mi_scl_modparam.c`, `impl/ai/mi_ai_impl.c` | Arrays of the JSON settings are read with the size in bytes as the number of entries. |  |
| A | fixed | `interface/src/common/device.c`, `impl/sys/mi_sys_poll.c` | An open `/dev/mi_*` or `/dev/mi_poll` does not hold the module. `rmmod` right after `kill -9` of a streaming process crashes the kernel. | each open file holds the module that registered the device (`mi_ipu.ko` too); `rmmod` answers "busy" until the last release is done |
| A | fixed | `linux/init/isp/ispmid_init.c`, `linux/init/sensor/csi_init.c`, `linux/init/sensor/sensor_init.c` | The misc devices name no owner either. |  |
| A | fixed | `impl/sys/mi_sys_poll.c` `MI_COMMON_GetPoll` | The private data of any file descriptor from the application is used as a poll record. | only a file of `/dev/mi_poll` is accepted |
| B | fixed | `interface/src/common/device.c` `MI_DEVICE_Unregister` | A file of a device that a second module registered (`mi_debug`) stays open when that module is removed; closing it later uses freed memory. | the file answers "no such device" from then on |
| B | fixed | `interface/src/common/device.c` ioctl entry | A result that cannot be copied to the application is reported as success. | now `-EFAULT` |
| A | fixed | `interface/src/common/common_process.c` add, delete and exit | The resource record of a process can be freed by one thread while another one still uses it, and it leaves the list outside the lock. | kept alive by a use count |

## VENC

| Class | Status | Location | Problem | Note |
|---|---|---|---|---|
| A | fixed | `impl/venc/mi_venc_core.c` `MI_VENC_CORE_PreResetCodec`, `impl/venc/mi_venc_impl.c` `MI_VENC_IMPL_DestroyChn` | With `mi_timeout_reset` 0 a hung encoder is never reset, also when its application is gone: the channel and the device stay, and after `rmmod` the encoder thread runs in freed memory. | the stock module crashes in QEMU with an encoder that never finishes; the reset is always made for a channel whose owner has exited |
| B | fixed | `impl/venc/mi_venc_impl.c` `MI_VENC_IMPL_DestroyChn` | After a failed stop the use count stays 0, so the channel can never be destroyed. |  |
| B | fixed | `impl/venc/mi_venc_impl.c` `MI_VENC_IMPL_DestroyChn` | The channel stays locked when the device has no driver functions. |  |
| B | fixed | `impl/venc/mi_venc_impl.c` `MI_VENC_IMPL_DeInitDev` | A device created together with a channel is never destroyed at the last exit when its channel failed to stop. |  |

## SYS

| Class | Status | Location | Problem | Note |
|---|---|---|---|---|
| B | fixed | `impl/sys/mi_sys_impl.c` `MI_SYS_IMPL_CheckExitReady` | The device counter is not reset between rounds, so a device that goes away late is never noticed. |  |
| B | fixed | `impl/sys/mi_sys_impl.c` `MI_SYS_IMPL_Exit` | When a device is still registered the cleanup stops half way and its threads go on in freed memory after `rmmod`. | the threads are ended now; `rmmod` waits for a task that hangs in the hardware, and the memory of such a device is not given back |
| A | fixed | `impl/sys/mi_sys_dma.c` | Physical addresses and lengths from the application go to the DMA engine unchecked; an address outside the memory stops the kernel. | ranges that end behind the memory are refused |
| A | fixed | `impl/sys/mi_sys_dma.c` `MI_SYS_Dma_MemcpyPaEx` | A length of 0 stops the kernel. | success, nothing copied |
| A | fixed | `impl/sys/mi_sys_dma.c` BufFillPa, BufBlitPa | An unsupported compress mode is reported as success, the last pixels of an odd I2 or I4 rectangle are not filled, and a plane of width 0 starts an endless transfer. |  |
| A | fixed | `impl/sys/mi_sys_buf_mgr.c` `MI_SYS_Buf_MgrGetSize` | A picture without a size stops the kernel, and a very large one overflows 32 bits, so the buffer is too small. | refused |
| A | fixed | `impl/sys/mi_sys_buf_mgr.c` | The padding of NV21 pictures is not cleared, and the extra settings are used before the NULL check. |  |
| B | fixed | `impl/sys/mi_sys_buf_mgr.c` `MI_SYS_Buf_CreateRealtimeBufref` | A failed size calculation and a wrong plane count are ignored. |  |
| A | fixed | `impl/sys/mi_sys_mma.c` AllocByChn, PrivateDevChnHeapAlloc2, PrivateDevChnHeapFree2 | A size of 0, an unknown device or a channel out of range stops the kernel. |  |
| A | fixed | `impl/sys/mi_sys_mma.c` `MI_SYS_Mma_Free` | Freeing a buffer that is still in use stops the kernel. | refused |
| A | fixed | `impl/sys/mi_sys_mma.c` `MI_SYS_Mma_ConfigModDevRingPrivateHeap` | The module number is an array index without a check, sizes of 0 are accepted, and a heap that could not be created is entered in the list. |  |
| B | fixed | `impl/sys/mi_sys_mma.c` `MI_SYS_Mma_PrivateDevChnHeapAlloc` | A caller without allocation settings gets an alignment of 0, and the chunk allocator stops the kernel. |  |
| A | fixed | `impl/sys/mi_sys_mma_heap.c` | The keys of the mappings of a buffer with several planes are those of the next buffers in memory, so unmapping one buffer removes the mapping of another. |  |
| B | fixed | `impl/sys/mi_sys_mma_heap.c` | Mapping a buffer into the kernel a second time returns the address of the table instead of the address, and the plane count is not checked. |  |
| A | fixed | `impl/sys/mi_sys_vma.c` `MI_SYS_Vma_UserMap` | Two threads that map the same buffer at the same time stop the kernel, and so does a lack of memory. |  |
| B | fixed | `impl/sys/mi_sys_vma.c` | A mapping that fails for one plane leaves the other planes mapped; without a cache flush the kernel address of a plane is not set. |  |
| A | fixed | `impl/sys/mi_sys_adaptor_heap.c`, `impl/sys/mi_sys_directbuf_cust_heap.c` | Mapping a buffer of a custom heap into an application uses the address as a pointer to a table. | buffers of a direct task have no mapping and give an error |
| A | fixed | `impl/sys/mi_sys_ringpool.c` `MI_SYS_Ringpool_Create` | The number of pools is not checked against the array, and the size overflows. |  |
| A | fixed | `impl/sys/mi_sys_ringpool.c` | Releasing the last record takes a lock through a NULL pointer. |  |
| A | fixed | `impl/sys/mi_sys_mprotect.c` | The number of the protection block from the command line of `/proc` is accepted one too high, and a negative one is not refused. |  |
| B | fixed | `impl/sys/mi_sys_mprotect.c` | Growing the following range switches off the protection of the preceding one; a failed allocation leaves the hardware block on. |  |
| B | fixed | `impl/sys/mi_sys_sram.c` | The state is not cleared after the old buffer is freed, so it is freed twice. |  |
| B | fixed | `impl/sys/mi_sys_timer.c` | The hardware timer interrupt can use the timer data after it was freed, and registering and unregistering at the same time is not locked. |  |
| C | fixed | `impl/sys/mi_sys_chunk.c` | The lock stays taken on the return after a chunk that is not found. | behind a call that stops the kernel |
| A | fixed | `impl/sys/mi_sys_poll.c` `MI_SYS_FileGet` | Any file descriptor passed as a poll handle is taken for an open `/dev/mi_poll`; its private data is then used as an address. | only files opened through our own `open` are accepted |
| A | fixed | `interface/src/sys/sys_ioctl.c` several commands | Outputs of failed calls carry old kernel stack contents, and `PrivateDevChnHeapAlloc` and `MmaAlloc` hand kernel addresses to the application. |  |
| A | fixed | `interface/src/sys/sys_ioctl.c` heap names | Names from the application are used without a terminating zero; `PrivateDevChnHeapAlloc` reads the name directly from user memory. |  |
| A | fixed | `interface/src/sys/sys_ioctl.c` `InjectBuf` | After a failed injection the buffer is put back on the resource list even if its handle is already gone. |  |
| A | fixed | `impl/sys/mi_sys_impl.c` `ChnDupBufHandle`, `MmapBufToMultiUser` | The reference is counted after the mapping, so an unmap in between frees the buffer; an error path returns the record to the wrong cache. |  |
| B | fixed | `impl/sys/mi_sys_impl.c` `BindChannelPort` | When a module refuses the bind, the port keeps the new bind type and frame rate control, and the input side stays bound if the output side refuses. |  |
| B | fixed | `impl/sys/mi_sys_impl.c` `InitChannel`, device pass setup | A failed pass setup is ignored or keeps its pass number for ever. |  |
| A | fixed | `impl/sys/mi_sys_impl.c` `parse_miuprotect_file` | Reads up to 100 bytes into a 100 byte buffer, then writes a zero behind it, frees a moved pointer and copies the path into a buffer that is too small. |  |
| A | fixed | `impl/sys/mi_sys_impl.c` `GetChnMMAConf`, `SetUserPicture`, `SetMaxEnqueueTasks`, `RegisterDev` | Length 0, frame rate 0, channel number and module number are not checked before they are used. |  |
| B | fixed | `impl/sys/mi_sys_impl.c` `ChnInputPortGetBuf` | When no buffer can be allocated the call returns success with an invalid handle. |  |
| C | fixed | `impl/sys/mi_sys_impl.c`, `mi_sys_timer.c` | Several calls return the bare number of an error instead of the full `MI_ERR_SYS_*` code. |  |
| B | not a bug | `impl/sys/mi_sys_impl.c` `ChnDupBufHandle` | Two buffer kinds seem to use the wrong hash key. | the code cannot be reached for these kinds |
| A | fixed | `impl/sys/mi_sys_pass.c` InsertDirectBufinfo, GetDircetOutputPortBuf | When a buffer record of a direct task cannot be created, the allocation is lost, only the last of the inserted buffers is taken back, and the pass is woken for a task that failed. |  |
| B | fixed | `impl/sys/mi_sys_pass.c` `MI_SYS_Pass_DoDirectBufTask` | A task without waiting that cannot be inserted stays in the list for ever. |  |
| C | fixed | `impl/sys/mi_sys_pass.c` IsOutputTaskHwringOrRealtimeType | Goes through the output buffers with the number of input ports. |  |
| B | fixed | `impl/sys/mi_sys_pass.c` `_MI_SYS_Pass_KickOffInputTask` | The output task is lost when power management drops the input task. |  |
| B | fixed | `impl/sys/mi_sys_pass.c` `MI_SYS_Pass_TryProcessAsyncOutputTask` | The task of one channel is used again for the next channel. |  |
| B | fixed | `impl/sys/mi_sys_pass.c` NotifyWakeup calls, `MI_SYS_Pass_NotifySyncDevConfig` | The pass number is accepted one too high, the channel number is an array index without a check, and a timeout is reported as success. |  |
| C | fixed | `impl/sys/mi_sys_pass.c` | The delayed command queue reset uses the last queue without a NULL check, and a warning prints a value that was not passed. |  |
| B | fixed | `impl/sys/hal_common/mhal_cmdq.c` | Several error returns keep a mutex locked, so the next call on the command queue hangs. |  |
| B | fixed | `impl/sys/hal_common/mhal_cmdq.c` memory scripts | The mutex is created on first use and destroyed on last use without a lock, a failed allocation keeps the slot, and the destroy path runs without the mutex. |  |
| B | fixed | `impl/sys/hal_common/mhal_cmdq.c` `MHal_cmdq_GetBridgeFreeId` | Looks for engines behind the four that Ifado has. |  |
| B | fixed | `impl/sys/hal_common/mhal_cmdq.c` `MHal_cmdq_Suspend`, `MHal_cmdq_Resume` | Stop at the first engine that is not used, so the engines behind it are neither stopped nor started again. | not tested, the QEMU machine has no suspend |
| C | fixed | `impl/sys/hal_common/drvcmdq_stat.c` `DrvCmdqStatInit` | Clears the statistics of one engine instead of all. |  |
| A | fixed | `linux/init/sys/sys_init.c` `parese_Cmdline` | The buffer has the size of the first value; a longer second value is written past its end. A value at the end of the command line keeps the line feed. |  |
| C | fixed | `impl/sys/mi_sys_proc.c` `MI_SYS_Proc_DrvExit` | Removes a `/proc` entry that is never created. |  |
| C | not a bug | `impl/sys/mi_sys_sram.c` | A request for SRAM on a chip without it returns success. | the encoder and the scaler ask for it and go on with DRAM; an error would make them try for ever |

## RGN

| Class | Status | Location | Problem | Note |
|---|---|---|---|---|
| A | fixed | `impl/rgn/mi_rgn_impl.c` `MI_RGN_IMPL_SetBitMap` | A wrong picture address is only noticed as a kernel message: the size of the check is 0 and the result of the copy is ignored, so an unfinished picture is shown as success. An unknown pixel format is reported as success too. |  |
| A | fixed | `impl/rgn/mi_rgn_combine.c` `_MI_RGN_COMBINE_ValHolderDoUpdateSwGwinPointer` | The wrong pointer is tested, so the reference on the canvas shown before is never given back and the canvas is never freed. |  |
| A | fixed | `impl/rgn/mi_rgn_osd.c` `_MI_RGN_OSD_UpdateFrontBufferInfo` | Only one window owned by a frame buffer is skipped; with two in a row the region takes the window of the frame buffer, and the end of the window table is not checked. |  |
| A | fixed | `impl/rgn/mi_rgn_osd.c` `_MI_RGN_OSD_GetFrontBufferInfo` | A wrong window index returns with the lock held, so the next call hangs. |  |
| A | fixed | `impl/rgn/mi_rgn_common.c` | The table of channel ports is searched without comparing the channel, and unloading and "all channels" calls visit only the channels 0 to 63, so a port above that is lost. | the channel number itself is still not limited, because the stock module accepts any number too |
| A | fixed | `impl/rgn/hal_common/ifado/hal_rgn_gop.c` | The tables of pixel formats are shorter than the range the check allows. |  |
| B | fixed | `impl/rgn/mi_rgn_impl.c` `MI_RGN_IMPL_GetCanvasInfo`, `MI_RGN_IMPL_SetBitMap` | The canvas stays mapped when a window cannot be held. |  |
| B | fixed | `impl/rgn/mi_rgn_impl.c` `MI_RGN_IMPL_Destroy` | A canvas the application took and did not give back stays mapped. |  |
| B | fixed | `impl/rgn/mi_rgn_impl.c` `MI_RGN_IMPL_Init` | A drawing thread that cannot be created is ignored. | the start is undone and the error returned |
| B | fixed | `impl/rgn/*.c`, `impl/rgn/hal_common/ifado/*.c` | Allocations are used without a check or stop the kernel through `BUG`. | "no memory" is returned and what was allocated before is freed |
| B | fixed | `impl/rgn/hal_common/ifado/hal_rgn_cmdq.c` `HAL_RGN_CMDQ_NormalRegUpdate` | The wait for a register value has no limit. | 0.1 s |
| B | fixed | `impl/rgn/hal_common/ifado/hal_rgn_if.c` `HAL_RGN_IF_Destory` | An unknown device is read through NULL, and the last message uses the device after it was cleared. |  |
| B | fixed | `interface/src/rgn/rgn_ioctl.c` `MI_RGN_IOCTL_DetachFromChn` | After a failed detach the resource is recorded with the channel in place of the region handle. |  |
| B | fixed | `linux/init/rgn/rgn_init.c` | The use count stays raised when the interrupt is missing. |  |
| C | fixed | `impl/rgn/mi_rgn_line.c` `_MI_RGN_LINE_WindowSetAttr` | When only the palette of a line changes, the colour references are not moved to the new palette. |  |
| C | fixed | `impl/rgn/mi_rgn_combine.c` | 32 KB are allocated and cleared for every drawing step and never used. |  |
| C | fixed | `impl/rgn/hal_common/ifado/hal_rgn_geometry.c` | The sine and arc tangent tables are allocated and copied for every line. |  |
| C | fixed | `impl/rgn/*.c`, `impl/ai/*.c`, `impl/ao/*.c` | Messages print code bytes instead of the function name, name the wrong setting or have no arguments, and some calls return a bare error number. |  |
| C | open | `impl/rgn/mi_rgn_frame.c`, `impl/rgn/mi_rgn_cover.c` | The group number is passed where the type of the drawing unit is expected, so frames for the encoder are aligned to 2 pixels instead of 1. | whether the encoder draws odd positions correctly needs a camera |
