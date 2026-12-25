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
| A | fixed | `interface/src/common/device.c`, `impl/sys/mi_sys_poll.c` | An open `/dev/mi_*` or `/dev/mi_poll` does not hold the module. `rmmod` right after `kill -9` of a streaming process crashes the kernel. | each open file holds the module that registered the device (`mi_ipu.ko` too); `rmmod` answers "busy" until the last release is done |
| A | fixed | `linux/init/isp/ispmid_init.c`, `linux/init/sensor/csi_init.c`, `linux/init/sensor/sensor_init.c` | The misc devices name no owner either. |  |
| A | fixed | `impl/sys/mi_sys_poll.c` `MI_COMMON_GetPoll` | The private data of any file descriptor from the application is used as a poll record. | only a file of `/dev/mi_poll` is accepted |
| B | fixed | `interface/src/common/device.c` `MI_DEVICE_Unregister` | A file of a device that a second module registered (`mi_debug`) stays open when that module is removed; closing it later uses freed memory. | the file answers "no such device" from then on |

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
