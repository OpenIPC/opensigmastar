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
| A | fixed | `hal/ifado/ispalgo/iq_api.c` pIQ_Cali_LSC_Apply, pIQ_Cali_ALSC_Apply | Calibration data with a bad header is still processed and writes past stack and heap arrays. |  |
| A | fixed | `hal/ifado/ispalgo/iq_api.c` `pIQ_Cali_ALSC_Apply` | A grid of 27 columns copies 27 step sizes into 26 entries. |  |
| A | fixed | `hal/ifado/ispalgo/iq_api.c` `pIQ_Cali_ALSC_Apply` | The relative lens-shading path writes rows without the 27-column step, so a narrower grid is wrong. |  |
| A | fixed | `hal/ifado/ispalgo/iq_api.c` `pIQ_Cali_LSC_Apply` | 32 entries are copied from tables that can be shorter. |  |
| A | fixed | `hal/ifado/ispalgo/iq_api.c` `pIQ_Cali_AWB_Apply` | Division by zero for calibration data with a zero gain. |  |
| A | fixed | `hal/ifado/ispalgo/iq_api.c` `pIQ_Cali_NE_Apply` | More than 11 noise segments write past the 12 nodes of the tuning block. |  |
| A | fixed | `hal/ifado/ispalgo/iq_api.c` `IQ_API20_SET_ALSC` | The grid size from the application is not checked; above 27x17 it writes past the table. | such a grid is refused |
| A | fixed | `hal/ifado/ispalgo/iq_api.c` `IQ_EeDeringSum` | A tuning byte indexes a 16-entry table without a check. | limited to 15 |
| A | fixed | `hal/ifado/ispalgo/iq_api.c` `IQ_API20_SET_GAMA_C2A` | Adaptive gamma: a blend ratio of 0 (nothing reported yet) wraps to 65535 and gives a random curve. | the normal curve is used |
| A | fixed | `hal/ispmid/isplog.c` `IspLogPrintTimeStamp` | The time log runs past its buffer. |  |
| A | fixed | `hal/ispmid/libcamera.c` `LIBCAMERA_CameraIspGetHistoStats` | The second histogram is copied from the wrong address. |  |
| A | fixed | `hal/ispmid/libcamera_io.c` `MS_CAM_IspApiGet` | Reading the autofocus gamma mode writes the caller's buffer into the settings instead. |  |
| A | fixed | `linux/init/isp/ispmid_init.c` `LIBCAMERA_MODULE_CameraReadIqData` | A root path of up to 127 characters is printed into 64 bytes. |  |
| B | fixed | `linux/init/isp/ispmid_init.c` `LIBCAMERA_POLL_IspmidAlgoEvent` | An unknown algorithm type writes through a NULL pointer. |  |
| B | fixed | `linux/init/isp/ispmid_init.c` | The register window is mapped again on every call, and failed device registration is not reported. |  |
| B | fixed | `hal/ispmid/libcamera.c` `LIBCAMERA_CameraIspAlgoLoadIqFile` | The tuning buffer is read although its mapping failed. |  |
| B | fixed | `hal/ispmid/libcamera.c` | The channel pointer is used before its NULL check, and only part of a device table is cleared. |  |
| B | fixed | `hal/ispalgo/drv_ms_rwcfg.c`, `hal/ispalgo/drv_cam_iq.c`, `hal/ifado/ispalgo/iq_shadow.c`, `hal/ifado/ispalgo/iq_api.c` | Allocations are used without a check. |  |
| B | fixed | `hal/ispalgo/isp_iq_if.c` `DrvAlgo_IF_IQ_SetWDRCURVE_Param` | The NULL check of the handle does not stop the copy. |  |
| B | fixed | `hal/isp/drv_isp_isr.c` `DRV_ISP_ISR_ForceIpReset` | The handle is used before its NULL check. |  |
| B | fixed | `hal/ifado/isp/hal_isp.c` `_HalIspCheckRstSgdma` | The reset handles the first image output DMA twice and never the third. | Infinity6c resets the third one there |
| B | fixed | `hal/ifado/ispalgo/iq_shadow.c` `IspRegSetWDRLOC_LocalSizeEX` | Division by zero for a picture without a size. |  |
| B | fixed | `impl/isp/mi_isp_impl.c` CreateDevice, CreateChannel, Init | After a failed step the interrupt, locks, instances and the 3A group stay in use. |  |
| B | fixed | `impl/isp/mi_isp_impl.c` `MI_ISP_IMPL_DestroyChannel` | The 3A group of a channel with several planes is released twice. |  |
| B | fixed | `impl/isp/mi_isp_drvcfg.c` `_GetSensorId` | The sensor of the second plane is taken from the first plane's bits. |  |
| B | fixed | `impl/isp/mi_isp_debug.c` | The plane count is not limited to the array, and failed mappings are used. |  |
| A | fixed | `hal/ispmid/common_isp.c` `COMMON_ISP_Close` | A channel that was created and never started is not counted, so destroying it resets and switches off the ISP under the channel that streams. | the first channel stopped for good in QEMU on the stock module |
| B | fixed | `hal/ispalgo/iq_utility.c` `Get_Uniform_Rows_average`, `Get_Color_Ratio` | Auto shading: a perfectly even picture divides by zero and gives a ratio of 0. |  |
| B | fixed | `hal/ispalgo/iq_utility.c` `Check_Shading_Performance` | The zero check for the vertical samples looks at the horizontal ones. |  |
| B | fixed | `hal/ifado/ispalgo/iq_api.c` `IQ_API20_SET_WDRCurveFull`, `IQ_API20_SET_WDR_LOC` | `u8GlobalDarkToneEnhance` indexes a 16-entry table without a check. | limited to 15 |
| B | fixed | `hal/ifado/ispalgo/iq_regset.c` `IQ_Patch_WDRLOC_calc_defog`, `hal/ispalgo/drv_cam_autoexposure_simple.c` | Division by zero when there are no statistics. |  |
| A | open | `hal/ifado/ispalgo/iq_regset.c` `IQ_CCM_SaturctionCalc` | The colour matrix is changed while it is still being read. | a fix changes the colours of existing tuning files; needs a picture comparison on a camera |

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

## SYS

| Class | Status | Location | Problem | Note |
|---|---|---|---|---|
| B | fixed | `impl/sys/mi_sys_impl.c` `MI_SYS_IMPL_CheckExitReady` | The device counter is not reset between rounds, so a device that goes away late is never noticed. |  |
| B | fixed | `impl/sys/mi_sys_impl.c` `MI_SYS_IMPL_Exit` | When a device is still registered the cleanup stops half way and its threads go on in freed memory after `rmmod`. | the threads are ended now; `rmmod` waits for a task that hangs in the hardware, and the memory of such a device is not given back |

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
