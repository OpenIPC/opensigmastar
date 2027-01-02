# Ifado: SigmaStar bugs found

Bugs found in SigmaStar's Ifado kernel module `sstar_mi.ko` (Linux 5.10.117)
while rebuilding it from the binary. The fixes were tested in QEMU, in an
instruction emulator and by reading the code, not on a camera. The interface to
SigmaStar's libraries is unchanged. Classes and status are those of
[infinity6c-vendor-bugs.md](infinity6c-vendor-bugs.md).

Locations are relative to `kernel/ifado/`. The [last section](#libraries) is about
SigmaStar's libraries, compared in QEMU; its locations are relative to `userspace/`.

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
| A | fixed | `impl/isp/hal_common/ispmid/libcamera_io.c` `LIBCAMERA_IO_CamIspSetAfWindow` | The number of autofocus rows from the application is not checked. Above 16 the pixel count of the windows is written past its table; above 255 the loop never ends. The mode is not checked either. | refused |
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
| A | fixed | `interface/src/isp/isp_ioctl.c` MI_ISP_IOCTL_CallBackTaskRegister, MI_ISP_IOCTL_CallBackTaskUnregister | An application can set the address that the kernel calls at the end of a frame. | only kernel modules may do that now, as in VIF |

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
| C | fixed | `interface/src/common/device.c` `core_module_exit` | Every load and unload of the module loses 64 bytes: a lock is not given back. |  |

## VENC

| Class | Status | Location | Problem | Note |
|---|---|---|---|---|
| A | fixed | `impl/venc/mi_venc_core.c` `MI_VENC_CORE_PreResetCodec`, `impl/venc/mi_venc_impl.c` `MI_VENC_IMPL_DestroyChn` | With `mi_timeout_reset` 0 a hung encoder is never reset, also when its application is gone: the channel and the device stay, and after `rmmod` the encoder thread runs in freed memory. | the stock module crashes in QEMU with an encoder that never finishes; the reset is always made for a channel whose owner has exited |
| B | fixed | `impl/venc/mi_venc_impl.c` `MI_VENC_IMPL_DestroyChn` | After a failed stop the use count stays 0, so the channel can never be destroyed. |  |
| B | fixed | `impl/venc/mi_venc_impl.c` `MI_VENC_IMPL_DestroyChn` | The channel stays locked when the device has no driver functions. |  |
| B | fixed | `impl/venc/mi_venc_impl.c` `MI_VENC_IMPL_DeInitDev` | A device created together with a channel is never destroyed at the last exit when its channel failed to stop. |  |
| A | fixed | interface/src/venc/venc_ioctl.c, RingPool ioctls and ReleaseFrame | The pool handle sent by the application was used as a kernel pointer, so any program could crash the kernel or read through it | Only handles of living channels are accepted. Reproduced with the stock module: a made-up handle gives an Oops |
| A | fixed | impl/venc/mi_venc_core.c, IsFrameLost | Division by zero when two IDR frames follow each other with frame dropping on | The last known rate is used |
| A | fixed | impl/venc/mi_venc_core.c, SetSplitInfo | A slice row count of 0xffffffff became 0 and was divided by | Rounded without overflow |
| A | fixed | impl/venc/mi_venc_core.c, ring pool release | A pool was destroyed while poll() could still read it | The handle is cleared and the poll lock passed before the pool is freed |
| A | fixed | impl/venc/mi_venc_core.c, AddRecordToBspRingList and mi_venc_drvcfg.c | Sleeping allocation inside a spinlock with interrupts off, unchecked allocations, and the interrupt handler changed the list without the lock |  |
| A | fixed | impl/venc/mi_venc_pass.c, DequeueInputTask, CheckInputTaskStatus, ResetDevPass | The first waiting task was used also when the list was empty |  |
| A | fixed | impl/venc/mi_venc_pass.c, DequeueInputTask | A device that cannot be reset was retried for ever with the locks held | Ten tries |
| A | fixed | impl/venc/mi_venc_pass.c, CheckInputTaskStatus | Division by the source frame rate, which may be 0 |  |
| A | fixed | impl/venc/mi_venc_impl.c, SetParams | SetMaxStreamCnt with 0 returned with the channel locked, the next call for the channel never came back |  |
| A | fixed | impl/venc/mi_venc_impl.c, StopRecvPic | On module exit a task that never ends was waited for without limit | Gives up after 10 s |
| A | fixed | impl/venc/mi_venc_impl.c, SetCrop, SetRoiCfgParam | Offset plus size could overflow and pass the check |  |
| A | fixed | impl/venc/mi_venc_core.c, ValidateResolution, CalChnBufsize | Width times height and the stream buffer size could overflow, and a picture higher than the channel maximum was accepted | A rotated picture of the same area is still accepted |
| B | fixed | impl/venc/mi_venc_impl.c, CreateChn | An error after the instance was made returned the result of the cleanup (often success), left the channel half created, or leaked its debug data |  |
| B | fixed | impl/venc/mi_venc_impl.c, StartRecvPicEx | After a failed start the buffers were freed but not allocated again at the next start |  |
| B | fixed | impl/venc/mi_venc_impl.c, InitDev, DeInitDev, DupChn | Device numbers were used as an index before any check, and devices that the chip does not have could be created |  |
| B | fixed | impl/venc/mi_venc_impl.c, SetRoiCfgParam, AllocCustomMaps | A failed mapping was cleared through a NULL pointer, and a failed allocation left the region enabled without a map |  |
| B | fixed | impl/venc/mi_venc_impl.c, SetChnAttr | JPEG attributes were accepted for an H.264 channel and the reverse |  |
| B | fixed | impl/venc/mi_venc_impl.c, GetParamRcAdvance | CBR reported the lowest I frame QP as the lowest P frame QP |  |
| B | fixed | impl/venc/mi_venc_impl.c, SetParams | A JPEG quality above 100 replaced the default just chosen for it, and a failed copy of user data was ignored |  |
| B | fixed | impl/venc/mi_venc_impl.c, ApplyCustomMap | An unknown map address was reported as success |  |
| B | fixed | impl/venc/mi_venc_impl.c, Query | The byte count of waiting streams went down by the number of packets, so it only grew | Bytes are subtracted when a record is read |
| B | fixed | impl/venc/mi_venc_impl.c and mi_venc_pass.c, ring channel bitmaps | Bits above 31 of the 64-bit maps were set with a 32-bit shift |  |
| B | fixed | impl/venc/mi_venc_impl.c, DeInit | Took the module semaphore twice when a channel was left over at the last exit |  |
| B | fixed | impl/venc/mi_venc_core.c, CreateMiDevice, CreateMhalDevice, DestroyMhalDevice, DestroyMiDevice | User counts, debug data and a lock were not put back on errors |  |
| B | fixed | impl/venc/mi_venc_core.c, DestroyDevice | The command buffer of the region drawing was freed before the device had stopped |  |
| B | fixed | impl/venc/mi_venc_core.c, max_chn_num | 0 or a negative module parameter was taken as it is | The limit of 8 channels is used |
| B | fixed | impl/venc/mi_venc_pass.c, OnBindInputPort, OnUnBindInputPortPost | A failed ring binding left the ring mode counted, and an unbind after the main channel was gone left the channel marked as bound |  |
| B | fixed | impl/venc/mi_venc_pass.c, OnSuspend | The encoder stayed suspended when suspending the region drawing failed |  |
| C | fixed | impl/venc | Log lines with missing or wrong arguments (two of them read values that were never passed), a division by zero in a log line, missing line ends |  |
| C | fixed | interface/src/venc/venc_ioctl.c, RingPoolGetHeadRecord | Waits for a stream with the module's lock held, so every other call waits as well | It waits in steps of 10 ms, gives the lock up between them and checks the handle again |
| C | not a bug | interface/src/venc/venc_ioctl.c, CreateChn, DupChn | Creating a channel that exists returns success | Programs rely on it |
| C | fixed | impl/venc/mi_venc_debug.c, MI_VENC_DEBUG_UpdateStatTimeInfo | Device and channel come from the application and were used as indexes unchecked |  |
| C | fixed | impl/venc/mi_venc_debug.c, MI_VENC_Debug_InitProcFs, DeinitProcFs | The parameter block is taken twice and given back once, so it is never freed; ven_para_cfg is not removed |  |
| B | fixed | impl/venc/mi_venc_debug.c, _VencVenParaCfgProcWrite | Tag and path of any length are written into 128 byte arrays on the stack |  |
| C | fixed | impl/venc/mi_venc_debug.c, input dumps | The result of the mapping is not checked before it is written to the file |  |
| C | fixed | impl/venc/mi_venc_debug.c, buffer-full records | Records left when a dump ends early or the channel goes are never freed |  |
| B | fixed | impl/venc/hal_common/drv/venc/mi_venc_wrapper.c, MI_VENC_Wrapper_SetModParam | OnlyRingBlockScl is read as 16 bits into an 8 bit variable and clears the first byte of the parameter file path behind it |  |
| C | fixed | impl/venc/hal_common/drv/venc/mi_venc_wrapper.c, _VencWrapperIsrProcess | An interrupt for a channel that has just been destroyed uses a NULL pointer |  |
| C | fixed | impl/venc/hal_common/drv/venc/mi_venc_wrapper.c, _VencWrapperCreateCmdq, MI_VENC_Wrapper_CreateDevice | A failed step leaves the command queue and the clocks on, a clock error is returned as success without a handle, and errors of the buffer and firmware set-up are ignored |  |
| B | fixed | impl/venc/hal_common/drv/venc/mi_venc_wrapper.c, _VencWrapperSetMapData | H.265 regions: with an odd number of 32 pixel columns, a region at the right edge moves the right border of every region set after it by one block | The offset is worked out for each region; regions are also cut at the picture edge |
| B | fixed | impl/venc/hal_common/drv/venc/mi_venc_wrapper.c, MI_VENC_Wrapper_SetFrameConfig | Every change of the frame size limits allocates the re-encode buffers again and loses the old ones |  |
| B | fixed | impl/venc/hal_common/drv/venc/mi_venc_wrapper.c, MI_VENC_Wrapper_EncodeOneFrame | Refused input buffers (error codes other than 1) are not noticed and the frame is encoded from the buffers of the frame before |  |
| B | fixed | impl/venc/hal_common/drv/venc/mi_venc_wrapper.c, MI_VENC_Wrapper_SetInputMode, StreamOff | The ring address of the last binding is kept, so a channel bound again to another ring, or to normal frames, refuses every buffer |  |
| C | fixed | impl/venc/hal_common/drv/venc/mi_venc_wrapper.c, MI_VENC_Wrapper_EncodeAddOutBuff | The count of slice buffers is not limited to the 15 entries of the list |  |
| C | fixed | impl/venc/hal_common/drv/venc/mi_venc_wrapper.c, MI_VENC_WRAPPER_DriverProbe | After an error it undoes steps that were never done |  |
| C | fixed | impl/venc/hal_common/drv/venc/mi_venc_wrapper.c, Resume and DevReset | Clock and firmware errors are reported as success |  |
| C | fixed | impl/venc/hal_common/drv/venc/drv_venc_dev.c, DrvVencDevInit | After a failed allocation the register access, the mutexes and the heap protection count stay taken |  |
| C | fixed | impl/venc/hal_common/drv/venc/drv_venc_dev.c, DrvVencDev50Release | Without a protected heap the use count is never lowered, so the heap is never asked for again |  |
| C | fixed | impl/venc/hal_common/drv/venc/drv_venc50_common.c, DrvVenc50AllocateBuf | After a failed mapping the freed buffer keeps the address 0xffffffff, which is then freed again |  |
| B | fixed | impl/venc/hal_common/drv/venc/drv_venc_ctx.c, _DrvVencAllocRefBuf | When a reference buffer cannot be allocated, the others are freed by the address of their luma part and not by the start of the buffer, so they are lost |  |
| B | fixed | impl/venc/hal_common/drv/venc/drv_venc_ctx.c, DrvVencCtxAcquire | When creating a channel fails, its tables and buffers are lost; if the register buffer is what fails, success is returned with a freed channel |  |
| C | fixed | impl/venc/hal_common/drv/venc/drv_venc_ctx.c, DrvVencCtxStreamOn | The motion statistics buffer is lost when a later step fails |  |
| C | fixed | impl/venc/hal_common/drv/venc/drv_venc_ctx.c, _DrvVencCtxSetScdnConfig | A scaled output wider than 2048 is refused with success, and the encoder writes with the old settings |  |
| C | fixed | impl/venc/hal_common/drv/venc/drv_venc_ctx.c, DrvVencDumpBuffer | The motion reference is read through its offset taken as an address; more than 255 commands never end |  |
| B | fixed | impl/venc/hal_common/drv/venc/drv_venc_ramlog.c, _DrvVencRamlogThread | Lines from the firmware's shared memory are taken apart without limits on their length and number of values, and a long line is written to the file beyond the end of its buffer |  |
| C | fixed | impl/venc/hal_common/drv/venc/drv_venc_ramlog.c, DrvVencStarRamlogthread | A second start makes a second thread and loses the open file; an error leaves the mutex locked |  |
| B | fixed | impl/venc/hal_common/drv/venc/proc/mi_venc50_proc.c | dev_info lists only as many channel numbers as channels exist, so channel 1 alone is not shown; ctx_info crashes when there is no device |  |
| C | fixed | impl/venc/hal_common/drv/venc/proc/mi_venc50_proc.c | A channel can be freed while it is being printed; the channel number of ven_para_cfg is not checked; the two motion scale values are swapped; the QP of absolute regions is shown 32 too low |  |
| C | fixed | impl/venc/hal_common/drv/venc/proc/drv_venc_sys.c | ven_clock uses the device before it checks the device number |  |
| A | fixed | impl/venc/hal_common/hal/ifado/venc/sstar_v5/venc/hal_venc_ios.c, IsrHandlerPartB | The number of re-encode passes read from the hardware is used as an array index (times - 1) without a check; 0 reads and copies from before the array | Values outside 1..4 are ignored |
| A | fixed | impl/venc/hal_common/hal/ifado/venc/sstar_v5/venc/hal_venc_ios.c, interrupt handler | The encoder error interrupts are enabled and reported but never acknowledged, so one error keeps the interrupt line active for ever | The error bits are acknowledged like the others |
| B | fixed | impl/venc/hal_common/hal/ifado/venc/sstar_v5/venc/hal_venc_ios.c, HalVencIosFire | The "abort done" flag of an earlier abort is never cleared; the next abort returns at once while the hardware still runs | Cleared when a frame is started |
| A | fixed | impl/venc/hal_common/hal/ifado/venc/sstar_v5/venc/hal_venc_dpb.c | The SAD output address is taken from the SAD buffer also when SAD output is off and there is no buffer | Checked before use |
| B | fixed | impl/venc/hal_common/hal/ifado/venc/sstar_v5/venc/hal_venc_dpb.c, HalVencDpbInit | A failing GOP or reference set calculation is ignored; streaming starts with an empty reference set | The error is returned |
| B | fixed | impl/venc/hal_common/hal/ifado/venc/sstar_v5/mhe/hal_mhe_syntax.c, level calculation | Luma rate times frame rate numerator overflows 32 bits for rates written as 30000/1001, and the stream gets a level that is too low | Calculated in 64 bits; a denominator of 0 is rejected |
| C | fixed | impl/venc/hal_common/hal/ifado/venc/sstar_v5/mhe/hal_mhe_syntax.c, slice headers | A failure while writing the header of the second or later slice is ignored, and the log prints the length of the first one | The error is returned, the right length printed |
| A | fixed | impl/venc/hal_common/hal/ifado/venc/sstar_v5/mfe/hal_mfe_syntax.c, slice header | The bounds of the reference reorder list (3 entries) and of the memory management list (4 entries) are checked with >, one entry too late | >= |
| A | fixed | impl/venc/hal_common/hal/ifado/venc/rate_control/source/frame_rc/ss_rc.c, ss_rc_get_bpp_lut | A maximum QP below the minimum QP (possible with a ven_para.cfg whose single values are all allowed) gives a negative index into a table on the stack; the next frame crashes the kernel | The range is kept at one entry or more |
| B | fixed | impl/venc/hal_common/hal/ifado/venc/rate_control/source/frame_rc/ss_rc.h, cvbr_param_t | CVBR: the long term statistics time (1 to 1440 minutes) is stored in 8 bits, so 256 minutes becomes 0 and 300 becomes 44 | Stored in 32 bits |
| A | fixed | impl/venc/hal_common/hal/ifado/venc/rate_control/frame_rc/source/config/ss_config_log.c, config_parse_content | The table of words has 512 entries without a check, a file that ends after a name or an equals sign is read through a NULL pointer, and a value that is not a number stores an uninitialised one |  |
| A | fixed | impl/venc/hal_common/hal/ifado/venc/rate_control/frame_rc/source/config/ss_config_log.c, config_test_params | Values outside their limits are reported and used all the same; bandwidth_level above 15 reads outside a table | Such values are skipped while the file is read |
| A | fixed | impl/venc/hal_common/hal/ifado/venc/rate_control/frame_rc/source/config/ss_config_log.c, config_parse_array | An array with too many values is written one entry beyond its end, and the end of the text is stepped over when the last character is a digit |  |
| B | fixed | impl/venc/hal_common/hal/ifado/venc/rate_control/frame_rc/source/config/ss_config_log.c, ss_config_get_default_params | The channel number of an earlier file stays valid for a later file without one; when the default file names another channel, a new channel starts without any default values |  |
| B | fixed | impl/venc/hal_common/hal/ifado/venc/rate_control/frame_rc/source/config/ss_config_log.c | Updating or printing one channel uses the motion tables, bandwidth level and lambda factors of the channel created last, and the IFBC and defloat levels of the last picture instead of the configured ones |  |
| B | fixed | impl/venc/hal_common/hal/ifado/venc/rate_control/frame_rc/source/config/ss_config_log.c, config_update_lambda | One picture with fixed QP switches the adaptive lambda off for the rest of the channel's life, also after a change to CBR or VBR |  |
| B | fixed | impl/venc/hal_common/hal/ifado/venc/hal_venc_rc.c, HalVencRcSetVenParaCfgUpdatePath | A file that does not fit the stream headers is reported as refused but stays in use, and the caller is told that it worked | The old values are put back and the error is returned |
| B | fixed | impl/venc/hal_common/hal/ifado/venc/hal_venc_rc.c, HalVencRcEncode | H.264 CAVLC re-encode: the rule for the header length in bits is the wrong way round compared with the first pass |  |
| C | fixed | impl/venc/hal_common/hal/ifado/venc/hal_venc_rc.c | The default for the P picture size limit is taken from the I picture limit, both in bits instead of bytes; reading the file does not check the memory allocation or read errors, writing it does not check the result |  |
| B | fixed | impl/venc/hal_common/drv/venc/mi_venc_wrapper.c, MI_VENC_Wrapper_CreateInstance | The configuration code works on global variables; two channels created at the same time, or one created while ven_para_cfg is written, mix their values | Done under the device mutex |
| A | fixed | impl/venc/hal_common/drv/jpe/sstar_v3/drv_jpe_rc.c, DrvJpeRcSeqInit | The bits per frame are bit rate times frame rate denominator divided by the numerator in 32 bits, which overflows for rates such as 30000/1001: at 20 Mbit/s the pictures get less than half of the wanted size | Calculated in 64 bits; seen in QEMU as 184 KB against 432 KB for 16 pictures |
| A | fixed | impl/venc/hal_common/drv/jpe/sstar_v3/drv_jpe_ctx.c, DrvJpeCtxEncodeFrame | New quantisation tables from MI_VENC_SetJpegParam are ignored as long as the Q-factor stays the same | The tables are also rebuilt when the rate control parameters were set |
| B | fixed | impl/venc/hal_common/drv/jpe/sstar_v3/drv_jpe_ctx.c, DrvJpeCtxEncodeFrame | The parameters and their change flags are read and cleared without the parameter lock that the setters use, so a change made meanwhile can be lost | The parameter lock is held while a frame is prepared |
| B | fixed | impl/venc/hal_common/drv/jpe/sstar_v3/drv_jpe_ctx.c, _DrvJpeCtxCaculateQFactor | The Q-factor offset is subtracted in 8 bits: a small factor wraps round and the picture is encoded with the best quality instead of the lowest | Calculated as a signed number, then limited to 1..100 |
| B | fixed | impl/venc/hal_common/drv/jpe/sstar_v3/drv_jpe_ctx.c, DrvJpeCtxStreamOn | Failures to set up the task buffers and the output ring are ignored | Returned, so the start of the channel fails |
| B | fixed | impl/venc/hal_common/drv/jpe/sstar_v3/drv_jpe_ctx.c, DrvJpeCtxAcquire | A failed allocation of the header buffer is ignored and the first picture is written through a null pointer | The instance is refused |
| B | fixed | impl/venc/hal_common/drv/jpe/sstar_v3/drv_jpe_ctx.c, DrvJpeCtxUpdateBspRingReadPtr | The check for a missing ring entry tests the address after adding an offset and never matches | The base address is tested |
| C | fixed | impl/venc/hal_common/drv/jpe/sstar_v3/drv_jpe_ctx.c, DrvJpeCtxEncodeDone | A 64-bit interrupt type is printed with a 32-bit format, so the rest of the message is wrong | Format corrected |
| C | fixed | impl/venc/hal_common/drv/jpe/sstar_v3/drv_jpe_ctx.c, DrvJpeCtxEncodeCancel | The counter of finished cancels is not raised when there is no task | Counted |
| B | fixed | impl/venc/hal_common/drv/jpe/sstar_v3/drv_jpe_dev.c, DrvJpeDevIsr and DrvJpeDevAddOutBuff | The channel and task numbers read from the hardware index the tables without a check, and an unused channel is a null pointer in the interrupt handler | Checked, the interrupt is only logged then |
| B | fixed | impl/venc/hal_common/drv/jpe/sstar_v3/mi_jpe_wrapper.c, DrvJpeIsrProcess | The interrupt status is used uninitialised when the handler finds no known cause | Preset to no channel and other status |
| B | fixed | impl/venc/hal_common/drv/jpe/sstar_v3/mi_jpe_wrapper.c, MI_JPE_Wrapper_CreateDevice | The device is leaked when its clock is missing | Freed |
| B | fixed | impl/venc/hal_common/drv/jpe/sstar_v3/mi_jpe_wrapper.c, MI_JPE_WRAPPER_DriverProbe | When the registers or the interrupt cannot be set up the probe reports success and an interrupt that was never requested is freed | An error is returned and only a requested interrupt is freed |
| C | fixed | impl/venc/hal_common/drv/jpe/sstar_v3/mi_jpe_wrapper.c, MI_JPE_Wrapper_SetDevClk | A clock rate that cannot be set is reported as success | Logged and returned |
| C | fixed | impl/venc/hal_common/drv/jpe/sstar_v3/mi_jpe_wrapper.c, MI_JPE_Wrapper_SetResolution | An unknown pixel format changes the size, keeps the old format and reports success | Refused before anything is changed |
| C | fixed | impl/venc/hal_common/drv/jpe/sstar_v3/mi_jpe_wrapper.c, MI_JPE_Wrapper_EncodeFrameDone | The bit rate statistics add an uninitialised size for dropped pictures | The size starts at 0 |
| B | fixed | impl/venc/hal_common/drv/jpe/sstar_v3/drv_jpe_marker.c, DrvJpeMarkerEncHeader | Errors are returned as -1 while the caller tests for 0, so a failed header is taken as 4 GB long; a partly built header stays cached | 0 is returned and the partial header dropped |
| B | fixed | impl/venc/hal_common/drv/jpe/sstar_v3/drv_jpe_marker.c, DrvJpeMarkerEncHeader | The size of the output buffer is only checked when the header is built, not when the cached one is copied | Checked for every picture |
| C | fixed | impl/venc/hal_common/drv/jpe/sstar_v3/drv_jpe_marker.c, DrvJpeMarkerEncHeader and _DrvJpeMarkerAlloc | Two error messages print a pointer where a number belongs | Arguments corrected |
| A | fixed | `impl/venc/mi_venc_impl.c` `MI_VENC_IMPL_DestroyChn` | A channel cannot be destroyed while the application holds one of its pictures. The library has then already removed their memory from the program, and later recordings of the same process get no pictures. | a stop still returns "busy" while pictures are held |
| A | fixed | `impl/venc/mi_venc_impl.c` `MI_VENC_IMPL_StartRecvPicEx` | A stop that ends with "busy" has already switched off the ports of the channel, but the channel still counts as started. The next start does nothing and no more pictures come. |  |
| B | fixed | `impl/venc/mi_venc_impl.c` StopRecvPic, DestroyChn, `impl/venc/mi_venc_core.c` `_MI_VENC_CORE_StopMiDevice` | The waits for a running picture end at once when a signal is pending, as after `kill -9`, so their time limits do not hold. | no device stayed behind because of this in QEMU, also not with an encoder that never finishes |
| B | fixed | `impl/venc/mi_venc_pass.c` | The time of a dropped picture goes into the average encoding time. The time limit is made from that average, so it grows with every picture that the encoder does not finish. |  |
| A | fixed | `impl/venc/mi_venc_impl.c` `MI_VENC_IMPL_DeInit` | A device that cannot be stopped at the last exit keeps its thread, and unloading the module then crashes the kernel. A device with more than one user is not stopped at the last exit. | seen in QEMU with a failure built into the driver; the module now refuses to be unloaded until a later exit has stopped the device |

## SYS

| Class | Status | Location | Problem | Note |
|---|---|---|---|---|
| B | fixed | `impl/sys/mi_sys_impl.c` `MI_SYS_IMPL_CheckExitReady` | The device counter is not reset between rounds, so a device that goes away late is never noticed. |  |
| B | fixed | `impl/sys/mi_sys_impl.c` `MI_SYS_IMPL_Exit` | When a device is still registered the cleanup stops half way and its threads go on in freed memory after `rmmod`. | the threads are ended now; `rmmod` waits for a task that hangs in the hardware, and the memory of such a device is not given back |
| A | fixed | `impl/sys/mi_sys_dma.c` | Physical addresses and lengths from the application go to the DMA engine unchecked; an address outside the memory stops the kernel. | the whole range has to lie in the memory of the kernel or in an MMA heap |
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
| A | fixed | `impl/sys/mi_sys_impl.c` `MI_SYS_IMPL_FlushRealTimeOutputBuf` | Undoing a realtime binding waits without limit for the last frame. When the sensor delivers none (no clock, loose cable), the process can neither stop nor be killed, and only a restart helps. | seen on an SSC375A camera; such a frame is dropped after 3 s now |
| A | fixed | `impl/sys/mi_sys_impl.c` `MI_SYS_IMPL_FlushInputPortTasks` | The same wait on the receiving side, when the sensor stops in the middle of a stream and the command queue does not report its 1 s timeout. | the command queue is reset after 5 s, as its timeout does |
| B | fixed | `impl/sys/mi_sys_proc.c` `MI_SYS_Proc_DevCommonReg` | The device is set after its `/proc` file was made, so a read in that moment uses a pointer that is not set. | only with `mi_debug.ko` loaded |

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
| C | fixed | `impl/rgn/mi_rgn_common.c` `MI_RGN_COMMON_Rmmod` | Unloading loses the lock of every channel that was used, 64 bytes each. |  |

## CSI

| Class | Status | Location | Problem | Note |
|---|---|---|---|---|
| A | fixed | `impl/sensor/drv/src/common/csi/drv_csi_isr.c` `DRV_CSI_ISR_IsrHandler` | Frames of virtual channel 2 are counted for channel 3. |  |
| A | fixed | `impl/sensor/drv/src/linux/csi/drv_csi_module.c` `DRV_CSI_ISR` | The events of the first receiver are handled a second time as those of pad 1, which has no receiver. |  |
| B | fixed | `impl/sensor/drv/src/linux/csi/drv_csi_module.c` DRV_CSI_MODULE_Init, DRV_CSI_MODULE_Deinit | The interrupts are requested before the registers are mapped and freed after they are unmapped; a failed start keeps them. |  |
| B | fixed | `impl/sensor/drv/src/linux/csi/drv_csi_module.c` `DRV_CSI_MODULE_Init` | The lane count from the device tree is not checked against the lane tables. |  |
| B | fixed | `impl/sensor/hal/chip/ifado/src/hal_csi.c` `HalCsiMacUserDef` | The pad number is used as the receiver number, so pad 2 is outside the table. | nothing calls it |
| B | fixed | `impl/sensor/drv/src/common/csi/drv_csi_clk.c` | A failed clock start leaves the earlier clocks on; the clock query does not check the pad. |  |

## VIF

| Class | Status | Location | Problem | Note |
|---|---|---|---|---|
| A | fixed | `impl/vif/mi/mi_vif_impl.c` `_MI_VIF_IMPL_GroupStitchCfg` | The stitch mask from the application is not checked; a bit above 2 uses memory behind the input table. | such a mask is refused |
| A | fixed | `impl/vif/mi/mi_vif_impl.c` `_MI_VIF_IMPL_MultiChnDevCfg` | The HDR fusion type from the application is a loop limit without a check. |  |
| A | fixed | `interface/src/vif/vif_ioctl.c` MI_VIF_IOCTL_CustFunction, MI_VIF_IOCTL_CallBackTaskRegister | An application can set the address that the kernel calls at the end of a frame. | only kernel modules may do that now; the user library never sends these commands |
| A | fixed | `impl/vif/mi/mi_vif_pass.c` `MI_VIF_PASS_OnBindOutputPort` | A refused realtime binding leaves the device locked. |  |
| A | fixed | `impl/vif/mi/mi_vif_impl.c` `MI_VIF_IMPL_DeInit` | The sensor callback is removed when the first of several applications exits. |  |
| A | fixed | `impl/vif/mi/mi_vif_impl.c` `_MI_VIF_IMPL_SetForceFrameCntParam` | Success is returned when the sensor is not in sleep mode and nothing was set. |  |
| A | fixed | `impl/vif/mi/mi_vif_modparam.c` | Only the first of three test pattern groups is read, only the first output number gets its default, and the group count is not set before use. |  |
| A | fixed | `impl/vif/mi/mi_vif_pass.c` `_MI_VIF_PASS_SetMultiPlaneFrameId` | The frame number of every HDR plane is written to the first plane. |  |
| A | fixed | `impl/vif/mi/mi_vif_debug.c` | Debug commands: the group number is not checked, a remainder is taken with a divisor that can be zero, the height of an HDR dump is halved again for every plane, and failed mappings are used. |  |
| A | fixed | `impl/vif/drv/src/common/drv_vif_debug.c`, `linux/init/vif/vif_init.c` | Writing to `/dev/vif`: the text is not terminated, words are read into 32 bytes without a limit, 32-bit values are read into 16-bit variables, and width and height of an output are swapped. |  |
| A | fixed | `impl/vif/hal/chip/ifado/hal_vif.c` `HAL_VIF_ShowInfo` | A register value is used as an index into 8 names without a check. |  |
| B | fixed | `impl/vif/hal/chip/ifado/hal_vif.c` HAL_VIF_ItuTdmEnable, HAL_VIF_ItuTdmConfig | The second input uses an address behind the table of two. |  |
| B | fixed | `impl/vif/hal/chip/ifado/hal_vif.c` `HAL_VIF_GpioSelectWM` | Without a command queue the sensor switch can be set and never cleared. |  |
| B | fixed | `impl/vif/drv/src/common/drv_vif_virtual.c` `DRV_VIF_VirtDeInit` | The lists of 4 of the 12 virtual channels are lost. |  |
| B | fixed | `impl/vif/drv/src/common/drv_vif_api.c` `DRV_VIF_QueryOutputInfo` | Only 4 bytes of the status are cleared. |  |
| B | fixed | `impl/vif/drv/src/linux/drv_vif_module.c` `drv_vif_module_insmod` | A failed start keeps its interrupts and memory. |  |
| B | fixed | `impl/vif/mi/mi_vif_impl.c` MI_VIF_IMPL_EnableDev, MI_VIF_IMPL_DisableDev, MI_VIF_IMPL_EnableOutputPort | An error returns with the device lock held. |  |
| B | fixed | `impl/vif/mi/mi_vif_impl.c` MI_VIF_IMPL_Init, MI_VIF_IMPL_CreateDevGroup, _MI_VIF_IMPL_DevCfg | Failed steps are skipped, or their parts stay registered. |  |
| B | fixed | `impl/vif/mi/mi_vif_workpool.c` | A failed allocation is used, two devices can take the same slot, and pending work is lost on exit. |  |
| B | fixed | `impl/vif/mi/mi_vif_pass.c` | Three functions use a pointer before its NULL check. |  |
| B | open | `impl/vif/hal/chip/ifado/hal_vif.c` `HAL_VIF_AffClkEnable` | Switching on the clock of any line FIFO resets the first one. | may be intended: the bit names also allow that all inputs feed the first FIFO; needs two sensors on a camera |
| C | not a bug | `impl/vif/mi/mi_vif_impl.c` `MI_VIF_IMPL_CallBackTaskRegister` | Callbacks stay registered when an application is killed. | only kernel modules register them, and they are not tied to an application |
| B | fixed | `impl/vif/drv/src/common/drv_vif_devtree.c` `DRV_VIF_GetSubDevHandle` | Reading `/proc/mi_modules/mi_vif/debug_hal/vif0/vif_info` while no VIF device is open uses a NULL pointer and stops the kernel. | seen in QEMU with the stock module |
| C | fixed | `impl/vif/hal/chip/ifado/hal_vif.c` `HAL_VIF_FifoMuxSelectWM` | The registers are mapped again for every frame and never unmapped. | costs nothing on these kernels, which map all registers at start |
| C | fixed | `impl/vif/drv/src/linux/drv_vif_module.c`, `impl/vif/mi/mi_vif_impl.c` | The clock and the status table are not given back when the module is unloaded. |  |

## SCL

| Class | Status | Location | Problem | Note |
|---|---|---|---|---|
| A | fixed | `impl/scl/mi_scl_impl.c` `MI_SCL_IMPL_DestroyDevice` | When a second application creates the same scaler device and releases it, the scaler hardware is switched off under the first one. | the first stream stopped for good in QEMU with the stock module |
| A | fixed | `impl/scl/mi_scl_check.c` `MI_SCL_CHECK_DestroyDev` | A refused `DestroyDevice` has already lowered the reference count, and the module then prints messages without an end when the application exits. | seen in QEMU with the stock module |
| A | fixed | `impl/scl/mi_scl_impl.c` `_MI_SCL_IMPL_StretchBuf` | A grey picture: when a check fails, the address of the second plane given by the application is freed. | the stock module freed the application's own buffer in QEMU |
| A | fixed | `impl/scl/mi_scl_impl.c` `_MI_SCL_IMPL_StretchBuf` | A failed allocation for a grey picture is reported as success. |  |
| A | fixed | `impl/scl/mi_scl_impl.c` `MI_SCL_IMPL_StretchBufOsd` | After an error in one overlay the windows of the earlier ones stay in use. |  |
| A | fixed | `impl/scl/mi_scl_impl.c` `MI_SCL_IMPL_EnableOutputPort` | A refused call leaves the port enabled in `mi_sys`, and it cannot be disabled again. |  |
| A | fixed | `impl/scl/mi_scl_modparam.c` | Arrays of the JSON settings are read with the size in bytes as the number of entries, and device and channel numbers from the settings are not checked. |  |
| A | fixed | `impl/scl/mi_scl_drvcfg.c` `_MI_SCL_DRVCFG_StringTransFilterTblVal` | A filter file with too few values reads through a NULL pointer. |  |
| A | fixed | `impl/scl/mi_scl_pass.c` `_MI_SCL_PASS_NeedDropTask` | The frame numbers are compared without their 16-bit wrap, so a wrong frame can be dropped later. |  |
| A | fixed | `impl/scl/mi_scl_pass.c` `MI_SCL_PASS_OnBindInputPort` | The check for a realtime ISP binding uses "and" where "or" is needed. |  |
| A | fixed | `impl/scl/mi_scl_pass.c` `MI_SCL_PASS_Lock` | A channel that is destroyed while the function waits for its lock is used after it was freed. |  |
| A | fixed | `impl/scl/mi_scl_check.c` MI_SCL_CHECK_AddrValid, MI_SCL_CHECK_InputSizeValid | A plane with the placeholder address makes an earlier bad plane valid again; a 4:2:2 picture below the smallest size is reported as an error and still used. |  |
| B | fixed | `impl/scl/mi_scl_impl.c` MI_SCL_IMPL_CreateDevice, MI_SCL_IMPL_CreateChannel | A failed creation loses memory, keeps the hardware counted as used, or returns 3. |  |
| B | fixed | `impl/scl/mi_scl_impl.c` `MI_SCL_IMPL_StretchBufByVdec` | A failed task is freed while it is still in the list. | no video decoder on this chip, nothing calls it |
| B | fixed | `impl/scl/mi_scl_drvcfg.c` | A missing clock is used through NULL, stops the setup of the clocks after it, and the clocks already found are not released. |  |
| B | fixed | `impl/scl/mi_scl_trans.c` `MI_SCL_TRANS_SysOutputTaskToCommonBufferInfo` | The line count of the first port is used for all ports. |  |
| C | not a bug | `interface/src/scl/scl_ioctl.c` `MI_SCL_IOCTL_FreeResource` | The bindings of a killed application are not removed here. | `mi_sys` removes them |

## Sensor framework

| Class | Status | Location | Problem | Note |
|---|---|---|---|---|
| A | fixed | `impl/sensor/hal/chip/ifado/src/hal_sensor_if.c` | A sensor driver that asks for a 12 MHz clock gets 72 MHz: the table has 120000000. | QEMU: clock input 9 is selected now, the stock module selects input 1 |
| A | fixed | `impl/sensor/drv/src/common/sensorif/drv_sensor_if.c` | A board without a reset or power-down GPIO in its device tree gets GPIO 0, so every start and stop of the sensor drives pad SD1_IO1. | the device tree of an SSC373 camera is such a case |
| A | fixed | `impl/sensor/drv/src/common/sensorif/drv_sensor_if.c` DRV_SENSOR_IF_Enable, DRV_SENSOR_IF_Disable | The pixel clock of sensors with 2 or 3 planes (HDR) is not switched on. |  |
| A | fixed | `impl/sensor/drv/src/common/sensorif/drv_sensor_if.c` | Pad 3 of three is accepted, and plane 0xff and group 0xff are used as indexes. |  |
| A | fixed | `impl/sensor/drv/src/common/sensorif/drv_sensor_if.c`, GetPadInfo | The lane number and data format are filled in for parallel sensors and left unset for MIPI ones; other fields hold stack contents. |  |
| A | fixed | `impl/sensor/drv/src/common/sensorif/sensorif_ut.c`, `linux/init/sensor/sensor_init.c` | Text written to `/dev/sensorif` is not terminated, and a word of any length goes into 128 bytes on the stack. |  |
| A | fixed | `impl/sensor/mi/src/mi_sensor_impl.c`, CustFunction | The size comes from the application, and a failed allocation is used. |  |
| A | fixed | `impl/sensor/mi/src/mi_sensor_cjsonparser.c` | Mistakes in `sensor_v3.json` (missing fields, long names, more than 48 entries, unknown pads) use NULL or write behind arrays. The second path, `/config/model/sensor_v3.json`, is never read. |  |
| B | fixed | `impl/sensor/drv/src/common/sensorif/drv_sensor_if.c`, `impl/sensor/hal/chip/ifado/src/hal_sensor_if.c` | The 37.125 MHz clock is always refused: it is missing in the rate table and its device tree name is wrong. |  |
| B | fixed | `impl/sensor/drv/src/common/sensorif/drv_sensor_if.c` | Planes stay powered when the init of the sensor fails, and SetPlaneMode keeps the new mode after an error. |  |
| B | fixed | `impl/sensor/drv/src/common/sensorif/drv_sensorif_work_pool.c` | The queue of frame end notices uses memory without a check, and two interrupts can take the same slot. |  |
| B | fixed | `impl/sensor/drv/src/common/sensorif/i2c_hacking.c` | A sensor on an I2C bus that does not exist uses a NULL adapter. A burst read of 16-bit registers returns success and reads nothing. |  |
| B | fixed | `impl/sensor/mi/src/mi_sensor_impl.c` | The use counter stays raised after a failed start; for several sensors on one bus, missing entries of a module parameter send them to pad 0. |  |
| C | fixed | `linux/init/sensor/sensor_init.c` | Register mappings are made again on every resume and never undone. |  |
| C | fixed | `impl/sensor/drv/src/common/sensorif/sensor_drv_math.c` | The integer square root shifts by the full word width from 2^31 on. |  |
| C | not a bug | `impl/sensor/drv/src/common/sensorif/drv_sensor_clk.c` | A sensor driver that asks for 48 MHz gets 43.2 MHz. | the chip has no such clock; a message says so now |
| C | fixed | `impl/sensor/mi/src/mi_sensor_impl.c` | The status table is not given back when the module is unloaded without having been used. |  |
| A | fixed | `impl/sensor/mi/src/mi_sensor_impl.c` MI_SENSOR_IMPL_Enable, MI_SENSOR_IMPL_Disable | The first process that disables the sensor switches it off, also when another one has enabled it since. A streamer that starts while its predecessor ends then gets no frames. | seen on an SSC375A camera; the last user switches the sensor off now |
| C | open | `impl/sensor/drv/src/common/sensorif/drv_sensor_if.c` `DRV_SENSOR_IF_SetExternalConfig` | The GPIO, I2C bus and I2C speed of a sensor in `sensor_v3.json` have no effect; the device tree is used. | kept, because cameras run with files whose values were never tried; a line is printed |

## AIO, AI, AO

| Class | Status | Location | Problem | Note |
|---|---|---|---|---|
| A | fixed | `interface/src/ai/ai_ioctl.c`, the attach call | Up to 1020 bytes from the application are copied into an array of 32. |  |
| A | fixed | `impl/ai/mi_ai_impl.c` `MI_AI_IMPL_SetMute` | The group number indexes the lock array before it is checked, and failed checks return with both locks held. | as on infinity6c |
| A | fixed | `impl/ai/mi_ai_impl.c`, the output task callbacks | While the device is stopped, a mutex is unlocked that was never taken. | as on infinity6c |
| A | fixed | `impl/ao/mi_ao_impl.c` `MI_AO_IMPL_Write` | The byte count is not compared with the size of the buffer, and a failing write or start is repeated for ever. | gives up after three tries |
| A | fixed | `impl/ao/mi_ao_impl.c` MI_AO_IMPL_GetIfMute, MI_AO_IMPL_SetIfMute | The interface bit is used as an index into a table of 6. | as on infinity6c |
| A | fixed | `impl/ao/mi_ao_impl.c`, GetLatency | Division by zero on a closed device. |  |
| A | fixed | `impl/aio/hal_common/mhal_audio.c` | Pausing or resuming a direct DMA returns with a spinlock held. |  |
| A | fixed | `impl/aio/hal_common/mhal_audio.c` | Starting, stopping and the gain of a direct input DMA act on the output DMA. |  |
| A | fixed | `impl/ai/mi_ai_impl.c`, `impl/ao/mi_ao_impl.c` | Setting the same I2S configuration again is refused as busy when the caller did not fill in the slot count. |  |
| A | fixed | `impl/ao/mi_ao_impl.c` | The "double right" channel mode drives the left channel on I2S. |  |
| A | fixed | `impl/ao/mi_ao_impl.c` | The slot count of a configuration file is read from `bSyncClock`. |  |
| B | fixed | `impl/ai/mi_ai_impl.c`, `impl/ao/mi_ao_impl.c` | A failed attach, open or configuration file leaves the DMA open, so every later try fails; a channel stays enabled after a failed enable. |  |
| B | fixed | `impl/aio/hal_common/mhal_audio.c`, `impl/aio/hal_common/drv_audio.c` | A failed DMA open loses memory and an interrupt, closing a DMA that never opened frees an interrupt nobody asked for, and a refused threshold is ignored. |  |
| B | fixed | `impl/ai/mi_ai_impl.c`, resume | Attaches the wrong number of interfaces, mixes the gains of groups and interfaces, enables groups that were off, loses the mutes and the I2S settings. | compiled only: the test kernel has no suspend |
| B | fixed | `impl/ao/mi_ao_impl.c`, resume | Skips devices without an interface, keeps the pause flag and loses the mutes. | compiled only |
| B | fixed | `impl/ai/mi_ai_impl.c`, dump files | Closed twice after an error. |  |

## IVE

| Class | Status | Location | Problem | Note |
|---|---|---|---|---|
| A | fixed | `impl/ive/mi_ive_impl.c` | The 24 operations that the engine has no hardware for return success and leave the output as it was. | they return NOT_SUPPORT now: Filter, CSC, FilterAndCSC, Sobel, MagAndAng, Dilate, Erode, Integ, Hist, 16To8Bit, OrdStatFilter, Map, Ncc, Ccl, Gmm, Lbp, Resize, Bernsen, AdpThresh, Bat, MatrixTransform, ImageDot, AlphaBlending and Bgblur |
| A | fixed | `interface/src/ive/ive_ioctl.c`, `impl/ive/mi_ive_impl.c` | The channel number from the application is used as an index in every call without a check. |  |
| A | fixed | `impl/ive/mi_ive_impl.c`, destroy | The first request of the queue is removed, which may belong to another channel, while the channel's own one can stay behind and point to freed memory. |  |
| B | fixed | `impl/ive/mi_ive_impl.c`, create | Two callers can get the same channel; errors of the clock and of the debug memory are not handled. |  |
| B | fixed | `impl/ive/mi_ive_impl.c`, probe and remove | A failed probe leaves a pointer to freed memory that is used later; the interrupt is requested before its work queue exists. | compiled only |
| C | fixed | `impl/ive/mi_ive_impl.c`, suspend | Reports a timeout when the engine becomes ready on the last try. | compiled only |

## IPU

| Class | Status | Location | Problem | Note |
|---|---|---|---|---|
| A | fixed | `impl/ipu/ipu_v2/src/ifado/share` | The registers are reached through one banked window; an interrupt or a second thread can move it between the choice of the bank and the access. | every access holds one lock |
| A | fixed | `impl/ipu/ipu_v2/src/ipu_interface.c` | The tensor counts of a run and the batch types of a new channel are copied from the application into fixed arrays without a check. |  |
| A | fixed | `interface/src/ipu/ipu_v2/ipu_ioctl.c` | The channel number is used as an index into the lock table before it is checked. |  |
| B | fixed | `impl/ipu/ipu_v2/src/ipu_task.c` | Without memory for the variable buffer the task queue stays stopped, with the size of the freed buffer on record. |  |
| B | fixed | `impl/ipu/ipu_v2/src/ipu_irq.c` | A failed interrupt request is ignored, and unloading frees the interrupt after the memory it uses. |  |
| B | fixed | `impl/ipu/ipu_v2/src/ipu_interface.c` | A run on a channel that is destroyed meanwhile leaves the run counter raised, which blocks suspend. |  |
| A | fixed | `impl/ipu/ipu_v2/src/ipu_interface.c`, create and destroy a device | The number of the variable group from the application is used as an index into tables of four. | seen in QEMU: the next IPU program stops the kernel |
| A | fixed | `impl/ipu/ipu_v2/src/ipu_interface.c`, create a channel, run | The addresses of the model, its commands and the tensors go to the hardware unchecked. | they have to lie in an MMA heap, like the variable buffer |
| B | fixed | `impl/ipu/ipu_v2/src/ipu_interface.c` | A process can release, destroy or run the channel of another one. | "permission denied", as `MI_IPU_DupCHN` answers |
| B | fixed | `impl/ipu/ipu_v2/src/ipu_interface.c`, GetChannelId | After a new start of the device the number of a live channel is given out again. |  |
| A | fixed | `impl/ipu/ipu_v2/src/ipu_interface.c`, run | The batch type of a job is not compared with the number of types that the model has. For a type that is missing the IPU starts with commands at address 0. | such a job returns an error |
| A | fixed | `impl/ipu/ipu_v2/src/ipu_interface.c` `MI_IPU_TrackThreadExit` | A process that opens the device twice loses all its channels and the device when it closes one of the two. The channels are freed without their lock, also while another thread or process uses them. | the cleanup now comes with the last close of the process and takes the locks |
| A | fixed | `impl/ipu/ipu_v2/src/ipu_interface.c`, release a number, create a channel | The number of a live channel can be released, and a channel can be created on a number that was released. The real owner of the number then gets errors. | both return an error |
| B | fixed | `impl/ipu/ipu_v2/src/ipu_interface.c` `MI_IPU_IMPL_CreateDev` | Starting the device again marks the numbers of live channels as free, so releasing them later fails. | the numbers stay taken |
| B | fixed | `impl/ipu/ipu_v2/src/ipu_task.c` `MI_IPU_PostTask` | A job that times out waits for a lock that creating and destroying the device hold while they wait for this job. Both hang for good, and every later job too. | the job gives the IPU back without that lock |
| A | fixed | `impl/ipu/ipu_v2/src/ipu_task.c` `MI_IPU_PostTask`, _MI_IPU_ResumeTaskEntity | A job of several runs stops between two of them when the variable buffer has to change. It wakes the other side and waits with the same semaphore, so it can take its own wake-up. Then the buffer changes while the IPU uses it, or both hang. | a second semaphore for the way back |
| A | fixed | `impl/ipu/ipu_v2/src/ipu_task.c` `MI_IPU_PostTask` | A job of several runs takes the lock of the device again before each run. Creating and destroying the device hold it while they wait for the job, so both can hang. | the job keeps the IPU between its runs and needs the lock only for the first |
| B | fixed | `impl/ipu/ipu_v2/src/ipu_interface.c`, GetChannelId, PutChannelId | A child of fork() that uses the open device of its parent gets channel numbers that are on no list for the cleanup, so they are lost when it ends. A failure to put a number on the list is ignored, with the same result. | the numbers belong to the process that opened the device; without memory the call returns an error |
| C | fixed | `impl/ipu/ipu_v2/src/ifado/share/public/hal_ipu_log_public.c` | The log file reads behind the end of its text. |  |
| C | fixed | `linux/init/ipu/ipu_init.c` | The clock and its device tree node are not given back when the module is unloaded. |  |

## Debug module

The debug files and commands of `mi_debug.ko`. Only root can write to them.

| Class | Status | Location | Problem | Note |
|---|---|---|---|---|
| A | fixed | `impl/debug/hal_vif_debug.c` `debug_hal/vif0/vif_info`, `impl/vif` `DRV_VIF_ShowInfo` | Reading the file before the VIF was opened uses a NULL pointer and stops the kernel. | seen in QEMU with both of SigmaStar's modules; `mi.ko` checks it now, so SigmaStar's `mi_debug.ko` can be read on it too |
| A | fixed | `impl/debug/hal_isp_debug.c`, `hal_scl_debug.c`, `hal_venc_debug.c` | Words from the written text are copied into arrays of 32 to 128 bytes with an unlimited `%s`. |  |
| A | fixed | `impl/debug/hal_*_debug.c` | Channel, pad, table and queue numbers from the text are used as an index without a check. |  |
| A | fixed | `impl/debug/mi_debug_sys_proc.c`, command line | A line with more than 20 words writes past the argument table, and an empty line runs a command without a name. |  |
| A | fixed | `impl/debug/mi_debug_*.c`, commands | Most commands read their arguments before they count them and use device, channel and port numbers without a check. | one table per module with the number of arguments; every number has a range |
| A | fixed | `impl/debug/mi_debug_{isp,scl,vif,rgn,venc,sys}.c`, paths | Directory names are copied without a limit, or lose the zero at their end. | a path that is too long is refused |
| A | fixed | `impl/debug/mi_debug_vif.c` resethw, changebuf | For a device that was never enabled a lock is taken that does not exist, and the kernel stops. | refused |
| A | fixed | `impl/vif/mi/mi_vif_impl.c` `MI_VIF_IMPL_DisableOutputPort` | The kernel stops on purpose when the module behind the port does not give its picture back within a second. | an error is returned, and the call can be repeated |
| A | fixed | `impl/isp/hal_common/isp/drv_isp_isr.c` `DRV_ISP_ISR_ForceIpReset` | A reset without a running stream polls a variable a thousand million times. | waits up to 200 ms |
| A | fixed | `impl/debug/mi_debug_sys.c` free_buf | The list is walked on from a chunk that was just freed, and the offset is ignored. |  |
| A | fixed | `impl/debug/mi_debug_sys.c` alloc_buf | The names of the heap and the buffer are copied into 32 bytes without a limit. |  |
| A | fixed | `impl/debug/mi_debug_sys.c` mask_local_irq | Interrupts stay off for any time that is asked for. | one second at most |
| A | fixed | `impl/debug/mi_debug_sys.c`, monitor thread | Removing the last monitor waits for the thread while holding the lock that the thread needs. |  |
| B | fixed | `impl/debug/mi_debug_sys.c`, monitor thread | A thread that ended early is stopped again, and removing an unknown monitor lowers the counter. |  |
| A | fixed | `impl/debug/mi_debug_sys.c` module_ops_delay, cmdq_reset_delay, debug_mem_peak | The range checks accept every value, success is reported as an error, and the test of the heap name is inverted. |  |
| B | fixed | `impl/debug/mi_debug_sys.c` miu_bist | The memory is not limited and stays allocated after unloading. |  |
| A | fixed | `impl/debug/mi_debug_sys_proc.c` `miu_protect` | The start and size of the protected memory are printed with the wrong width, and the written text is not ended. |  |
| A | fixed | `impl/debug/mi_debug_sys_proc.c` `mma_heap_name0` | A name from the written text can overflow the array of the test allocator. |  |
| A | fixed | `impl/debug/mi_debug_sys_proc.c`, `reserve_2_free` | Writing an empty text uses memory that is not there. |  |
| B | fixed | `impl/debug/mi_debug_sys_proc.c` | Failed allocations and files that did not open are used; freed values are printed. |  |
| A | fixed | `impl/debug/mi_sys_dump_common_info.c` | Division by zero for a frame rate with denominator 0. |  |
| A | fixed | `impl/debug/mi_debug_ai.c` dump_mi_chn, dump_mhal_chn | Wrong arguments release a lock that was not taken. |  |
| A | fixed | `impl/debug/mi_debug_ai.c` set_dpga_gain | The echo gain is set on channel 0 when there is no echo input. |  |
| C | fixed | `impl/debug/mi_debug_ao.c` | Only the first of two I2S outputs is shown, and two commands name each other in their errors. |  |
| A | fixed | `impl/debug/mi_debug_isp.c` setsnrpadsort | The channel is not checked and is multiplied with the wrong size. |  |
| A | fixed | `impl/debug/hal_isp_debug.c` ae_gain, awb_gain | Written to an older layout, eight bytes off the fields they name. |  |
| C | fixed | `impl/debug/hal_isp_debug.c` `isp_ints`, `ispmid_info` | Time stamps are read past their tables; rotation and frame count come from an older layout. |  |
| A | fixed | `impl/debug/hal_isp_debug.c` `reg_info` | Every read loses 1024 bytes of memory. |  |
| A | fixed | `impl/debug/mi_debug_scl.c` dumptaskfile | The file name is not ended when it has 128 characters, and a second dump frees the file handle while the thread still writes to it. |  |
| A | fixed | `impl/debug/mi_debug_scl.c` clearbuf, ptsth | The buffers of channel 0 are cleared whichever channel is named; the threshold keeps only 8 bits. |  |
| C | fixed | `impl/debug/mi_debug_scl.c`, `dumptaskfile` text | The bind settings of all ports are written to entry 0, and the number of arguments is printed in place of the values. |  |
| A | fixed | `impl/debug/mi_debug_rgn.c` dumpRgnBuf | The buffer lock stays taken when there is no picture to write. |  |
| A | fixed | `impl/debug/mi_debug_rgn.c` | Two readers share one list, so one can use entries that the other has just freed. |  |
| B | fixed | `impl/debug/mi_debug_rgn.c` setRecorder | A different function pointer is tested than the one called. |  |
| A | fixed | `impl/debug/hal_rgn_debug.c` `gop_irq` | The interrupt entry is used before it is filled, and interrupts that were switched on stay after unloading. |  |
| A | fixed | `impl/debug/mi_debug_vif.c` devmask | The mark to start again always goes to device 0. |  |
| A | fixed | `impl/debug/mi_debug_venc.c`, rate control | When the parameters cannot be read, old stack contents are printed. |  |
| A | fixed | `impl/debug/mi_debug_venc.c` loop_output_reg | Selecting a ring entry waits for the hardware without an end. | 1 ms at most |
| C | fixed | `impl/debug/mi_debug_venc.c` show_all | 0 hides the device table completely, and two drop counters are printed in each other's column. |  |
| A | fixed | `impl/debug/hal_sys_debug.c`, command queue | The ring index and the end of the buffer are wrong, so entries behind the buffer are shown; a reset can set the length of the history to zero. |  |
| A | fixed | `impl/debug/mi_debug_{isp,scl}.c`, `mi_debug_sys_proc.c` | Kernel addresses are printed into files that every user can read. | yes or no is printed for the command queue |
| C | fixed | `impl/debug/mi_debug_{sensor,isp,rgn,scl,sys}.c`, messages | Several messages print a number that was never passed. |  |
| B | fixed | `impl/debug/hal_*_debug.c`, unloading | Files that were never created are removed. |  |
| A | fixed | `impl/venc/hal_common/drv/venc/drv_venc_ramlog.c` | `ramlog 0` destroys the lock of the encoder log. The next `ramlog 1`, or the end of the encoder, stops the kernel. | seen in QEMU |
| C | fixed | `impl/venc/hal_common/drv/venc/drv_venc_ramlog.c`, `mi_venc_wrapper.c` | Every `ramlog 0` leaves a sleeping kernel thread behind, and unloading does not wait for it. After a failed start of the encoder driver the log uses and destroys locks that were never made. | the thread is ended; the log is refused without the encoder |
| A | fixed | `impl/vif/mi/mi_vif_impl.c`, `impl/sensor/mi/src/mi_sensor_impl.c`, deinit | The functions behind the status files are freed when the last program ends, but the files stay. Reading `mi_vif/debug_hal/vif0/frame_event` or `mi_sensor/debug_hal/csi_clk0` after a stream then jumps into freed memory. | seen in QEMU; kept until unload |
| A | fixed | `impl/sys/hal_common/mhal_cmdq.c`, `impl/debug/hal_sys_debug.c` | The command buffer is freed while `dumpall`, `dumpcmd`, `stat` or `runpos` prints it, and before its queue is stopped. | seen in QEMU; a lock, and the queue is stopped first |
| A | fixed | `impl/debug/hal_venc_debug.c` `ex_log` | The context number of `rclog` is used as the address of a path. |  |
| A | open | `impl/debug/mi_debug_venc.c` loop_output_reg | The two register dumps of the ring entries use different addresses for the same register, and the status of one entry is written back as its control value. | kept as SigmaStar has it; needs the chip |

## Libraries

| Class | Status | Location | Problem | Note |
|---|---|---|---|---|
| A | fixed | `infinity6c/libmi_iqserver/iqserver_iq.c` `MI_IQSERVER_LoadIQXml` | When the tuning tool asks for `isp_api.xml` or `nir_api.xml` and the file is missing, the answer is a success with an empty file. | an error now, as in SigmaStar's Infinity6c library |
| A | fixed | `ifado/libmi_iqserver/iqserver_common.c` `MI_IQSERVER_MultiPlaneGetVif` | A raw picture fails if several VIF devices take the sensor and the ISP uses a later one. If no device takes it, the picture of another sensor can be sent. |  |
| A | fixed | `ifado/libmi_isp/userspace_3a.c` | `MI_ISP_EnableUserspace3A` and `MI_ISP_DisableUserspace3A` do their work on Linux alone but return `MI_ERR_ISP_BUSY`. |  |
| A | fixed | `ifado/libmi_isp/isp_api.c` `MI_ISP_CreateDevice` | An error of the driver is reported as success. |  |
| B | fixed | `ifado/libmi_isp/isp_api.c` `MI_ISP_LoadPortZoomTable` | Beside an RTOS the buffer is freed twice when it cannot be mapped, and a missing table stops the program. |  |
| A | fixed | `infinity6c/libispalgo/drv_cam_autoexposure.c` | An exposure table with an F-number of 0 divides by zero and ends the program. | an error now, as for a gain of 0 |
| A | fixed | `ifado/libispalgo/drv_cam_autofocus.c` | The autofocus stops the auto exposure while it searches. When the program pauses the autofocus or chooses the one-shot algorithm during a search, the exposure stays frozen. | `DoAf` starts it again. Not when the autofocus itself is switched off during a search |
| B | kept | `ifado/libispalgo/drv_cam_autofocus.c` `AF_InitParameters` | The search range starts as 320 to 700, whatever range the lens driver gives. | SigmaStar's tuning; a program sets its range with `MI_ISP_AF_SetMotor` |
| B | kept | `ifado/libispalgo/drv_cam_autofocus.c` `AF_Acc_CheckUnstable` | The threshold is scaled with the gain once for every window of the loop, so it grows or shrinks from window to window when the scale is not 100. | SigmaStar's tuning |
