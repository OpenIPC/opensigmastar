# Infinity6: SigmaStar bugs found

Bugs found in SigmaStar's infinity6 modules and libraries while rebuilding
them from source. The sources here carry the fixes only.

- fixed: fixed in this repository
- open: not fixed; the source comment says why where there is a reason

The module tables are taken from the "Vendor bug" comments in
`kernel/infinity6`, so their wording is that of the source. "Location" is the
function the comment belongs to. The bugs are not rated by severity, and most
of the fixed failure paths have not been run.

Totals for the modules: fixed 434, open 68.

## mhal

| Status | Location | Problem |
|---|---|---|
| fixed | `MHAL_AUDIO_GetPcmOutStartPts` | both words were copied to \*out anyway, so the caller got the index and the out pointer as its pts |
| open | `HalAudDpgaSetGain` | an unknown ch is logged, but the register is still written back unchanged and 1 is returned |
| open | `HalAudDmaSineGen` | channel 0 passes the value 1 under mask 0x1000 above, so HalBachWriteReg clears bit 12 for both channels. Kept: which channel the bit selects is not known, and only a test tone depends on it |
| fixed | `DrvSclCtxInit` | the buffer at +0x20 was cleared before the allocations are checked, a NULL dereference when that one fails. The flag stays set on a failure, which lets DrvSclCtxDeInit free the buffers that were allocated |
| fixed | `DrvSclCtxAllocate` | the buffers were cleared before they are checked, a NULL dereference when an allocation fails, and the failure left the slot marked in use, so it could never be taken again |
| fixed | `_DrvSclDebugIntsShowByInst` | a selector of 4 to 0xfe, which any write to the proc or register sysfs files can set, read past the four instance contexts |
| fixed | `DrvSclDebugSetPatgen` | the selector was not range checked here, unlike in DrvSclDebugRegShow. DrvSclDebugInit sets it to 0xff, which makes DrvSclCtxGetCtx return an address far past the four instance contexts, so writing 3, 4 or 6 to the sysfs file followed a stray pointer |
| fixed | `_DrvSclIrqTimeStampCreateEntry` | the allocation was not checked for NULL |
| fixed | `_DrvSclIrqPrintSclTimeStampHead` | the time stamp was read after the entry was freed |
| fixed | `DrvSclModuleRemove` | the device pointer was not cleared after the device is unregistered. _DrvSclVpeModuleInit only creates a device when that pointer is NULL, so a second bind had no device and a second remove used a freed one |
| fixed | `DrvSclModuleProbe` | the result of alloc_chrdev_region was ignored, and after a failure the major came from an uninitialised dev_t |
| fixed | `_DrvSclOsSplit` | the number of tokens was not limited, so a long write to a sysfs file ran past the 100 pointers that both callers provide on their stack |
| fixed | `DrvSclOsSplitString` | an empty last token (str is empty or ends in a space) made the final store write one byte before that token, which for an empty str is outside the buffer. _DrvSclOsSplit limits the number of tokens to argv |
| fixed | `Reg_store` | nothing checked count, so the skips could step past the end of the text and take a command from whatever follows it. The text is now parsed in a zero-filled buffer, which ends the parsing after such a skip; 125 characters are far more than the seven fields need |
| open | `HalUtilityAddDelayCmd` | ms \* 1000 is a value in microseconds, but MDrvCmdqCmdDelay, behind MHAL_CMDQ_CmdDelay, logs its argument as nanoseconds |
| fixed | `isp_ioctl` | a failed copy_from_user() was a BUG(), so a bad user pointer took the kernel down instead of returning -EFAULT |
| fixed | `isp_fwrite` | the vmalloc() result was not checked |
| fixed | `isp_fwrite` | the copied text was not NUL-terminated before sscanf() |
| fixed | `isp_fwrite` | "%s" was unbounded, so a word of 32 characters or more overran cmd |
| fixed | `isp_fwrite` | cmd was uninitialised if the input held no word at all |
| fixed | `isp_fwrite` | a failed copy returned 0 instead of -EFAULT, which makes a caller retry |
| fixed | `ISP_AWB_SetWin` | a block count of 0, which the AWB sampling call of the ISP API passes on from user space, was used as a divisor. It now returns -1 |
| fixed | `ISP_AF_SetWins` | win was not range checked. It is a byte from user space (the AF window call of the ISP API), and an index above 15 took the register offsets and masks from past the end of the table |
| fixed | `HalIsp_ShowInfo` | both halves of the Histo0 address came from the register at +0x2c. The low half is at +0x28: the function that sets the address writes it to register 0x14 |
| fixed | `mload_fwrite` | the vmalloc result was not checked, the copied text was not NUL terminated before sscanf, "%s" could overflow the 64-byte cmd, cmd was printed uninitialized when sscanf matched nothing, and a failed copy returned 0, which makes a caller retry |
| fixed | `MHal_VIF_RegisterEventCallback` | the callback tables have entries for devices 0 and 1 only, and any other device overwrote what follows them |
| fixed | `resetDeviceSHMRing` | nothing calls initialSHMRing(), so the record pointer is always NULL and this function wrote through it. The other users of the pointer have the same check |
| fixed | `DrvVif_GetFillingRingBufElm` | the ring was not checked, see resetDeviceSHMRing |
| fixed | `DrvVif_SensorReset` | pad 1 maps to channel 2, but only channels 0 and 1 have a register base. The write went through whatever follows the table |
| fixed | `DrvVif_SensorPdwn` | pad 1 maps to channel 2, but only channels 0 and 1 have a register base. The write went through whatever follows the table |
| open | `DrvVif_DevSetConfig_MIPI` | the failure log says "Invalid interface mode" but the value tested is eHDRMode |
| fixed | `DrvVif_DevEnable` | dev was not range checked. The words exist for devices 0 and 1 only |
| fixed | `DrvVif_ChnQuery` | HalDma_GetDmaInfo and HalDma_GetSubDmaInfo only log in the stock binary and never write their output, so the words at +0x1c..+0x28 came from an unset local. In the stock frame that local holds the incoming arguments, so the record got ch and the kernel address of info, twice. They are 0 now |
| fixed | `DrvVif_ChnQuery` | ch was not checked. Only channels 0 and 1 have a register base |
| fixed | `DrvVif_QueueFrameBuffer` | neither the ring pointer, which stays NULL because nothing calls initialSHMRing(), nor the channel was checked |
| fixed | `DrvVif_QueryFrames` | neither the ring pointer, which stays NULL because nothing calls initialSHMRing(), nor the channel was checked |
| fixed | `DrvVif_DequeueFrameBuffer` | neither the ring pointer, which stays NULL because nothing calls initialSHMRing(), nor the channel was checked |
| fixed | `DrvVif_setChnFPSBitMask` | neither the ring pointer, which stays NULL because nothing calls initialSHMRing(), nor the channel was checked. Configuring port 1 of a channel through MI_VIF was enough to get here |
| fixed | `DrvVif_SubChnSetConfig` | the result of the callee was ignored |
| fixed | `DrvVif_ChnSetConfig` | channel 4, the one of device 1, was used as the index where its physical channel 1 is meant. The register base and the callback entry then came from past the end of their tables; the callback argument landed on the interface mode of device 1. The parallel and MIPI functions convert the channel themselves |
| fixed | `DrvVif_DevSetConfig` | dev_id indexed these words without a range check. There are two devices, but mi_vif accepts 0 to 3 from user space, and setting up device 2 overwrote the work and HDR mode of device 0. Such a device could never be used: no channel maps to it |
| fixed | `DrvVif_DevSetConfig` | work mode 4 needs the frame ring, which is never set up, and wrote through the NULL ring pointer (see resetDeviceSHMRing). It is refused now |
| fixed | `vif_ioctl` | CHN_SET_CFG took a kernel function pointer from the user's argument, the line count callback at +0x28, and the interrupt work called it |
| fixed | `vif_ioctl` | DEQUEUE_FRAME flushed cache ranges whose addresses come from the user's argument, before a frame is dequeued into it. The flush is dropped: no frame can be dequeued, because nothing sets up the frame ring |
| fixed | `vif_ioctl` | CONFIG_PARALLEL_IF and CONFIG_MIPI_IF used the channel as an index without a check. The other commands are checked in the functions they call |
| fixed | `mstar_vif_init` | the property just read was ignored |
| fixed | `mstar_vif_init` | the property just read was ignored |
| fixed | `mstar_vif_init` | device_create() returns an ERR_PTR on failure, which passed the NULL test here and in mstar_vif_deinit() |
| fixed | `DrvVif_Init` | the node and device references were never dropped |
| fixed | `vif_fwrite` | The user pointer was handed straight to sscanf(), which faults on a kernel with CONFIG_CPU_SW_DOMAIN_PAN, as on a bad pointer |
| fixed | `vif_fwrite` | Command 12 read the MCU ring without checking that it is there |
| fixed | `vif_fwrite` | Command 13 with fewer than three arguments used an uninitialised mode |
| fixed | `HalVif_IspClkCtrl` | the message lacked the function name, so arg0, a clock number, was taken as the string |
| fixed | `MHal_SNR_GetOrien` | the result of DrvSensorGetOrien was ignored, so a failed read (it fails for every pad but 0) still returned 0. The stock variable is not initialised; its stack slot holds the mirror pointer, which is above 3, so the outputs stay untouched. The initialiser keeps that |
| fixed | `DrvRegisterPlaneDriverEx` | the handle was not freed when the I2C block allocation failed. The init function's result is still ignored: what the sensor drivers return there is not checked by anything, so a stray value would lose a sensor |
| fixed | `DrvSensorGetPlaneInfo` | plane was not range checked. The sensorif char device passes on what user space sends |
| fixed | `DrvSensorGetPlaneInfoByChn` | the DrvVif_GetDev2SNRPadID result is ignored, and pad and plane were uninitialised when it failed without writing them |
| fixed | `DrvSensorSetUs` | the DrvVif_GetDev2SNRPadID result is ignored, and for dev_id >= 2 it leaves pad_id and plane unset, so pad_id was read uninitialised. In plane mode the plane was not range checked either; one without a handle slot now counts as having no handle |
| fixed | `DrvSensorSetGain` | the result of DrvVif_GetDev2SNRPadID is ignored, and pad and plane were uninitialised when it failed without writing them. In plane mode the plane was not range checked either; one without a handle slot now counts as having no handle |
| fixed | `DrvSensorAeNotify` | the result of DrvVif_GetDev2SNRPadID is ignored, and pad and plane were uninitialised when it failed without writing them. In plane mode the plane was not range checked either; one without a handle slot now counts as having no handle |
| fixed | `DrvSensorGetAEMinMaxGain` | the DrvVif_GetDev2SNRPadID result is ignored, and for dev_id >= 2 it leaves pad_id and plane unset, so pad_id was read uninitialised. In plane mode the plane was not range checked either; one without a handle slot now counts as having no handle |
| fixed | `DrvSensorGetShutterInfo` | the DrvVif_GetDev2SNRPadID result is ignored, and for dev_id >= 2 it leaves pad_id and plane unset, so pad_id was read uninitialised. In plane mode the plane was not range checked either; one without a handle slot now counts as having no handle |
| fixed | `DrvRegisterSensorDriverEx` | the handle was not freed when the second allocation failed |
| fixed | `WriteRegisterPair` | the adapter reference was never released with i2c_put_adapter |
| fixed | `ReadRegisterPair` | the adapter reference was never released with i2c_put_adapter |
| fixed | `sensor_shutter_show` | the result of DrvSensorGetPlaneInfo is ignored, and without a sensor driver an uninitialised name was printed |
| fixed | `sensor_gain_show` | the DrvSensorGetPlaneInfo result is ignored, and the name was uninitialised when it failed, as it does without a sensor driver |
| fixed | `mstar_sensorif_probe` | the allocation and the result of misc_register were not checked, although misc->this_device is used below |
| open | `IspMidWorkExecute` | both times are 64-bit but the format takes them as %d |
| fixed | `CameraIspAlgo_DoHdrLinearAeConversion` | the sensor query results were ignored, so the shutter words and gain limits were used uninitialised when a query failed, and the result was programmed into the sensor. That now returns -1 as well |
| fixed | `CameraIspAlgo_IQ_SizeConfig` | the result of DrvSensorGetOrien is ignored, and orien was uninitialised when that call failed. 0 means no mirror and no flip |
| fixed | `CameraContextSwitch` | chn was used unchecked. The ispmid char device passes on what user space sends |
| fixed | `CameraDebugGetMloadHandle` | this oopsed while channel 0 is not open |
| fixed | `CameraDebugSetControlFlag` | the channel, which comes from user space, was not checked, and one that is not open oopsed |
| fixed | `CameraDebugAE` | arg0 comes from user space unchecked |
| fixed | `CameraDebugAWB` | arg0 comes from user space unchecked |
| fixed | `CameraDebugIQ` | arg0 comes from user space unchecked |
| fixed | `MhalCameraOpen` | CameraIsp_CheckOpenAttrParamValid accepts channel 4, but the table has four entries: slot 4 is the first nFlagCus3A word at + 0xb04. The ispmid char device passes on the channel that user space sends |
| open | `MhalCameraOpen` | the error paths release nothing. The context stays in the table, and if Camera3DNR_AllocateBuffer fails the channel stays marked open, so that MhalCameraClose tears it down. If CameraIsp_HdrPipeAllocateBuffer fails it is not, and the buffers allocated before it are lost. Undoing that here needs an order of teardown that no stock path shows |
| open | `MS_CAM_IspApiSet` | the size checked is 0x14 but the message reports 0x24 |
| open | `MS_CAM_IspApiGet` | the message names another control |
| open | `MS_CAM_IspApiGet` | the size checked is 0x14 but the message reports 0x10 |
| open | `MS_CAM_IspApiGet` | the message names another control |
| open | `MS_CAM_IspApiGet` | the message names another control |
| open | `MS_CAM_IspApiGet` | the message names another control |
| fixed | `ispmid_fwrite` | the vmalloc result was not checked, which an empty write is enough to hit |
| fixed | `ispmid_fwrite` | the copy was not NUL-terminated, so sscanf could read past count bytes |
| fixed | `ispmid_fwrite` | "%s" was unbounded for the 32-byte cmd and for the root path, which has 0x80 bytes before the next object in use |
| fixed | `ispmid_fwrite` | an empty text left cmd uninitialised |
| fixed | `ispmid_fwrite` | "dbgiq" parsed two numbers but passed three, so the last was always 0 |
| fixed | `ispmid_fwrite` | "isp_mload_read" read past the table for a large size |
| fixed | `ispmid_ioctl` | a bad user pointer hit BUG() instead of returning -EFAULT |
| fixed | `ispmid_ioctl` | the 3A command handed an address chosen by user space to CameraCapture3AStatistic, which writes to it with memcpy, so it could overwrite kernel memory |
| fixed | `ispmid_ioctl` | the CMDQ kick-off (value 2) dereferenced the service pointer unchecked, so it faulted when value 1 had not registered a service before |
| fixed | `CameraReadIqData` | the root path, up to 0x7f bytes, overran path |
| fixed | `MDrv_XC_DIVP_GetCropInfo` | the word cleared here was +0x10, not the +0xc flag. CheckCropEnable never writes 0 to the flag, so without a crop it kept whatever was on the caller's stack |
| fixed | `MHAL_DIVP_CreateInstance` | when all slots were taken, the new instance was not released and the instance count stayed incremented |
| open | `HAL_XC_DIP_SetDIPRTileReqNum` | With arg1 set and arg2 / 16 odd, the first search finds nothing and leaves the count at 0. The upward search is skipped, -1 is logged and 0x7f is written |
| open | `HAL_XC_DIP_SetDIPRTileReqNum` | A count above 128 found by the upward search is cut to seven bits by the mask |
| fixed | `venc_probe` | When device_create, an interrupt lookup or venc_clock_init failed, the value returned was still the 0 from cdev_add, so the driver stayed bound with its data freed |
| fixed | `venc_probe` | device_create reports failure with an ERR_PTR, but only NULL was tested |
| fixed | `venc_probe` | cdev_del ran on a cdev that was never added when an earlier step failed |
| fixed | `venc_remove` | the struct device was read again for its devt after device_destroy() had dropped it |
| open | `JpeCtxEncPostProc` | addr is printed from the pointer ctx+0x208 |
| fixed | `JpeDevLockAndFire` | a power on failure returned with the semaphore still taken, so the next frame blocked forever |
| fixed | `drv_jpegenc_encoder_HwJpegMarkerInit` | when the header did not fit, the marker pool at ctx + 0x4f8 was not reset, so a few such frames used it up for good; the failed allocation that follows was then not checked before the memset |
| open | `drv_jpegenc_encoder_HwJpegMarkerInit` | the format has no %s for __func__, so the two numbers printed are its address and the header size |
| open | `MHAL_JPE_SetParam` | prints the old crop, not the refused one |
| fixed | `MHAL_JPE_EncodeOneFrame` | errors of the steps without CMDQ were logged and 0 was returned, so the caller waited for a frame that never started |
| fixed | `MHAL_JPE_EncodeOneFrame` | with CMDQ, the steps after a failure still ran. After a failed init the encoder fired with the previous settings, and as the caller drops the frame, nothing released the device semaphore. After a failed fire a stale command table was queued |
| open | `MHAL_JPE_EncodeOneFrame` | the first debug print has four %llx conversions but passes only the module name, so it prints whatever is in the registers and on the stack |
| open | `MHAL_JPE_EncodeOneFrame` | failed queue writes are logged without changing the result |
| open | `MHAL_JPE_EncodeOneFrame` | the wait for room in the queue has no timeout. It resets the engine on an error, and nothing shows how long a busy queue may take |
| fixed | `MHAL_JPE_EncodeFrameDone` | the exit path read ctx + 0x228 even when ctx is NULL |
| open | `MHAL_JPE_EncodeFrameDone` | no code found in the module increments g_bss_18008 or g_bss_1800c, so the done to start averages appear to stay 0 |
| fixed | `jpe_probe` | 0 was returned when device_create, the I/O object check, the memory resource or the clock setup failed, because ret still held an earlier successful result, so the driver stayed bound with its data freed |
| fixed | `jpe_probe` | device_create returns an ERR_PTR, which the NULL test does not catch |
| fixed | `jpe_probe` | cdev_del ran on a cdev that was never added when an earlier step failed |
| fixed | `jpe_probe` | The error path called JpeDevClkDeinit even when the handle was NULL, and after MHAL_JPE_DestroyDevice may have freed it |
| fixed | `jpe_remove` | the struct device was read again for its devt after device_destroy() had dropped it, and the clocks were put through the device handle after MHAL_JPE_DestroyDevice had freed it |
| fixed | `JpeProcShowCtxInfo` | fraction and whole part were swapped |
| fixed | `MfeCtxAcquire` | the context was not released when dev is NULL or MfeOpsAcquire fails |
| open | `_MfeCtxSetParm` | a parameter 1 that fails the checks on arg[1], arg[2] or arg[7] is dropped without a message, and the result is that of the preceding get_conf call instead of an error. MHAL_MFE_SetParam does not look at the result anyway |
| fixed | `MfeCtxEncFireAndReturn` | the state word stayed 1 when a later step failed, so every following frame was refused until the stream was restarted |
| fixed | `MfeProcShowUtilization` | the bank was worked out from the address of the word at dev + 0x1c8, not from the register address that venc_probe stores there. MHE loads its word at +0x1d0 |
| fixed | `MfeProcShowDevInfo` | the bank value was made from the address dev + 0x1c8, with no load from the device (as in MfeProcShowUtilization) |
| fixed | `MHAL_MFE_CreateInstance` | when registration failed, the context was released first and then passed to MfeCtxActions. It was never started, so there is nothing to stop |
| open | `MHAL_MFE_SetParam` | the "Crop Over Rectangle" message has six conversions but gets only four values, so it prints stack contents |
| open | `MHAL_MFE_SetParam` | the "Mfe idx" miu mismatch message prints the address of the Mfc buffer instead of the reference buffer that failed |
| open | `MHAL_MFE_SetParam` | a QP map entry above 51 makes the function return 3, but the map is applied anyway. mi_venc never sets a QP map |
| fixed | `MHAL_MFE_GetParam` | 0x80000008 selected ctrl 14 but passed the zeroed parm block to the parm request, so every value it reported was 0 |
| fixed | `MHAL_MFE_GetParam` | the ROI mode of 0x8000000b derived the enable byte from the QP that the caller passed in, before the QP was replaced, so mi_venc always got 0. MHAL_MFE_SetParam clears the size of a region that is off |
| open | `MHAL_MFE_GetParam` | 0x8000000c sends its first two rate control reads as 0xc0406d02 instead of 0xc04c7102. The mode it then tests is the channel number, which parm 0 returns in word 1, and what it copies from the block is that number or 0. Sending the right request is not enough, as the second read overwrites the mode, and mi_venc never asks for this parameter |
| fixed | `MHAL_MFE_EncodeOneFrame` | the exit path read ctx + 0x30 even when ctx is NULL |
| fixed | `MHAL_MFE_EncodeOneFrame` | with a command queue, a failed MfeCtxEncFireAndReturn was logged, but the registers were still queued, with a wait for an encoder that did not start |
| open | `MHAL_MFE_EncodeOneFrame` | the wait for room in the command queue has no limit |
| open | `MHAL_MFE_EncodeOneFrame` | the results of the MfeCtxActions calls are ignored. When a read fails, the words of arg it should have set are used as they are |
| fixed | `MHAL_MFE_EncodeFrameDone` | the exit path read ctx + 0x30 even when ctx is NULL |
| fixed | `MHAL_MFE_EncodeFrameDone` | MfeCtxEncPostProc returns without filling the result block when the context is in the wrong state. The uninitialised words were then copied to frame |
| fixed | `MheCtxAcquire` | the context was not released when dev is NULL or MheOpsAcquire fails |
| open | `MheCtxSetParm` | when group 1 rejects the picture size or arg[7], it returns the result of the preceding get callback, normally 0, not an error |
| fixed | `MheCtxEncFireAndReturn` | the state word stayed 1 when a later step failed, so every following frame was refused until the stream was restarted |
| fixed | `MHAL_MHE_CreateInstance` | when registration failed, the context was released first and then passed to MheCtxActions. It was never started, so there is nothing to stop |
| fixed | `MHAL_MHE_SetParam` | the sums in the crop and ROI range checks could wrap, so an offset just below 2^32 passed. Both come from user space |
| fixed | `MHAL_MHE_SetParam` | 0x8003000c: an unaligned word 4 cleared the threshold that came from word 3 and left the other one as it was. MHAL_MFE_SetParam clears the right one |
| fixed | `MHAL_MHE_SetParam` | 0x8001000a: the GOP length and the frame rate are kept in 16 bits. Multiples of 0x10000 passed the checks and became 0, which rate control then divides by |
| open | `MHAL_MHE_SetParam` | with 0x80010009, type 1, a QP map entry above 51 is logged and makes the function return 3, but the map is applied anyway. mi_venc never sets a QP map |
| fixed | `MHAL_MHE_GetParam` | 0x80010007 asked for group 17 with the parameter command, which has no such group, so the values from ctrl were the zeros it was cleared with. The setter uses the control command. That returns -1 for this group although it fills in the values, so the result is still ignored |
| fixed | `MHAL_MHE_GetParam` | 0x80010009, type 0, derived the enable byte from the word 5 that the caller passed in, so mi_venc always got 0. MHAL_MHE_SetParam clears the size of a region that is off |
| fixed | `MHAL_MHE_GetParam` | 0x8001000a tested the mode after group 0x21 (frame rates) had been read over it, so no mode was ever recognised. No other word of the block is touched by that read |
| fixed | `MHAL_MHE_EncodeOneFrame` | the exit path read ctx + 0x30 even when ctx was NULL |
| fixed | `MHAL_MHE_EncodeOneFrame` | with a command queue, a failed MheCtxEncFireAndReturn was logged, but the registers were still queued |
| open | `MHAL_MHE_EncodeOneFrame` | the wait for room in the command queue has no limit |
| open | `MHAL_MHE_EncodeOneFrame` | the results of the MheCtxActions calls are ignored. When a read fails, the words of arg it should have set are used as they are |
| fixed | `MHAL_MHE_EncodeFrameDone` | the exit path read ctx + 0x30 even when ctx was NULL |
| fixed | `MHAL_MHE_EncodeFrameDone` | MheCtxEncPostProc returns without filling the result block when the context is in the wrong state. The uninitialised words were then copied to frame |
| fixed | `_EncBuff_0004fcd6` | a frame rate below 1 was rounded to 0 and then used as a divisor. It comes from user space |
| fixed | `JpeOpsAcquire` | a failed buffer allocation was not reported. The buffer is the pool that the JPEG header markers are built in, so the first frame wrote through a NULL pointer |
| open | `AvcWritePrefix` | trailing bits are written directly after the three header extension bytes as well as at the end, so a 0x80 byte stands where H.264 starts prefix_nal_unit_rbsp. Players that do not know SVC skip this NAL unit, and dropping the byte would change every stream that has it |
| fixed | `lambda_rc_init_pic` | the QP was clipped as an unsigned number after subtracting ctx+0x54c (-12 to 12) or adding the s16 at pic+0x11a. A result below 0 became max_qp, the worst quality, where min_qp was asked for |
| fixed | `lambda_rc_update_model` | the estimate was clipped as a signed number. From QP 48 up, ten times lambda is 0x80000000 or more, so the upper bound was negative and always won: the model was pulled as if the picture had missed by a factor of ten. The MHE version of this code, _MsrcEncDone, clips it unsigned |
| fixed | `lambda_rc_enc_done` | the counts were used as a divisor without a check that they are not all zero. The QP chosen for the picture is used then |
| fixed | `_SetBsp_00052e1c` | the low four bits of the two address registers came from regs[] entries that were never initialised |
| open | `_IsrFunc_0005650c` | the last update reads 0xfd26562c, the low word of the slice bit count, but writes the result to 0xfd265608, the control register that selects the buffer. It was most likely meant to read 0xfd265608, whose mode and ready bits, as _SetBsp uses them, match the ones tested and cleared here. That is not certain enough to change: in mode 1 only 0x100, the ready bit of buffer 1, is cleared, and what bit 0x4000 does is not known |
| fixed | `_EncDone_00058b90` | byte 4 of the record, the frame type that venc_rc_records_show prints as I or P, was never set and held stack garbage. So did the padding bytes |
| fixed | `_EncDone_00058b90` | the middle part of the squared error sum was added as a signed number, so the sum was wrong when bit 15 of the register at 0x194 is set |
| open | `_EncDone_00058b90` | the record's "actual bits" uses rqct+0xe0 before the enc_done callback below refreshes it, so it is that of the picture before |
| fixed | `EncConfQpLut_0005a1b0` | when the search ended on bin 31, the interpolation read one entry past the cumulative table, which is the first weight, not yet written for k == 0 |
| fixed | `EncConfQpLut_0005a1b0` | forcing the weights to increase can push them above 0xff, so weights[] >> 4 can be 16, one entry past the divisor table. That is cum[0], which can be 0 and was then used as a divisor |
| fixed | `_EncConf_0005a530` | with ctx+0x6c zero, regs+0x1f8 is the divisor and was not checked for zero |
| fixed | `_SetBsp_0005d82c` | the low four bits of the two address registers came from regs[] entries that were never initialised |
| fixed | `_IsrFunc_00061d58` | "Bspthd" is status bit 0x10, but it was acknowledged with 0x20, the bit of "Rmiss", so it stayed pending |
| open | `_IsrFunc_00061d58` | the last update reads 0xfd26562c, the low word of the slice bit count, but writes the result to 0xfd265608, the control register that selects the buffer. See the MFE version of this function |
| fixed | `_EncConf_00062d2c` | where ctx+0xa14 is 2, ref_pic was read before it is checked for NULL. There is none for a P picture after an I picture that failed |
| fixed | `_EncDone_000648b8` | byte 4 of the record, the frame type that venc_rc_records_show prints as I or P, was never set and held stack garbage. So did the padding bytes |
| fixed | `_EncDone_000648b8` | the middle and high parts of the squared error sum were added as signed numbers, so the sum was wrong when bit 15 of the register at 0x194 or 0x198 is set |
| open | `_EncDone_000648b8` | the record's "actual bits" uses rqct+0xe0 before the enc_done callback below refreshes it, so it is that of the picture before |
| fixed | `EncConfPackLut_00065c48` | the QP sum was clamped as unsigned, so a negative one (QP 10 or 11 with an offset of -12) selected entry 57, not entry 0 |
| fixed | `EncConfQpLut_00065e50` | when the search ended on bin 31, the histogram interpolation read one entry past the cumulative table, which is the first output weight |
| fixed | `_EncConf_00066148` | with ctx+0x6c zero, regs+0x1f4 is the divisor and was not checked for zero |
| open | `_MsrcEncDone` | a zero divisor is logged, but the division still runs |
| fixed | `_MsrcSeqConf` | a gradient above INT_MAX at ctx+0x294 ran off the threshold row, and a frame rate below 0.5 rounded to 0 at ctx+0x2e4, which is then a divisor |
| fixed | `_MsrcEncConf` | the QP was clipped as an unsigned number after subtracting ctx+0x314 (-12 to 12) or adding the s16 at ctx+0x11a. A result below 0 became max_qp, the worst quality, where min_qp was asked for |
| fixed | `MDrvCmdqInit` | a negative result of DrvCmdqGetClk was taken as the clock in MHz. One of DrvCmdqGetIrqNum is not checked either, but then the interrupt request fails |
| open | `CmdqDumpCtxProcShow` | the register at 0x1e0 is printed twice, where the sequence suggests 0x1e8 for the second. A tag row is printed whole when its first tag is nonzero, so it can include zero tags after the last one |
| fixed | `CmdqStatProcShow` | total, the number of commands already dumped, was not reset between queues, so later queues could report an overwritten buffer too early |
| fixed | `CmdqStatProcWrite` | the index was not range checked. There are three records, so an index above 2 read outside the array and could pass an arbitrary ip to DrvCmdqStatClear, which clears 0xc0 bytes at that index |
| fixed | `MHAL_CMDQ_GetSysCmdqService` | a NULL result from MDrvCmdqInit was logged and then dereferenced, and the later failure paths did not undo MDrvCmdqInit, so the next call failed too |
| open | `pAE_CalSortYByPcent` | when pcent is less than one window, full is forced to 1 while the remainder stays pcent, so the weights add up to more than the divisor. It needs a grid of less than 1000 windows, and changing it would change the exposure of cameras that use one. An empty grid divides by zero |
| fixed | `pAE_FindClosestAV` | the best difference started as the first table value, not as its difference from av. Entry 0 was then taken when all of them were further away than that |
| open | `LumxBASE2Log` | the final rounding compares unsigned differences, and the entry below is normally not above arg0, so its difference wraps to a large value and it is not picked as the nearer one |
| open | `pAE_SetMinMaxAperture` | max is range-checked and reported but never used. The stored max comes from the exposure table and min |
| fixed | `pAE_SetManualExpo` | fn comes from user space and indexed the table with no range check, so it could read any kernel address. LumxBASE2Log, the reverse, returns at most 1000 |
| open | `pAE_DoDeBanding` | the "Input" pair prints the limits again, not the gains that exceeded them |
| fixed | `AE_ConversionExpoTbl` | the number of points was not bounded and the table index was not range checked. Both come from user space, so this could overwrite whatever follows apex. There is room for 16 points in either table. cus was read before it is tested for NULL |
| fixed | `pAE_SetPlainExpTbl` | a null tbl was dereferenced here, and it was not rejected when the word at address 0 is zero. The number of entries comes from user space and was not limited to the 16 that fit, so the loop read past tbl and AE_ConversionExpoTbl wrote past its table in ae. An empty table is still accepted, as the default IQ settings may have one |
| fixed | `pAE_SetPlainShortExpTbl` | a null tbl was dereferenced here, and it was not rejected when the word at address 0 is zero. The number of entries comes from user space and was not limited to the 16 that fit, so the loop read past tbl and AE_ConversionExpoTbl wrote past its table in ae. An empty table is still accepted, as the default IQ settings may have one |
| fixed | `AeInit` | the allocation was not checked, so a failure was a NULL write. NULL is returned instead, which the callers of the ISP API reject |
| open | `DoAe` | without the word at ae+0x11090, window 1 gets the column count at ae+0x87a8 for its rows too, not the row count at ae+0x87a9. Correcting it would change what the camera meters |
| fixed | `pAWB_GetParamFromCfg` | the first and last light were not limited to the ten there are, as pAWB_SetCTCalibParam does. pAWB_FindPeaks writes to arrays on the stack with them |
| open | `pAWB_Process` | a special region takes its R, G and B sums from the light with the same index, not from its own record. Correcting it would change the colours of cameras that use such a region |
| open | `DoAwb` | The state 2 log for an unknown mode prints the word at +0x570, not the one at +0x574 that was tested |
| open | `DoAwb` | Modes 7 and 9 log the TUNGSTEN string of mode 5 |
| fixed | `pIQ_Cali_LSC_EX_Apply` | Only one row array was released, and its index was the value a loop counter is left with: the group count, or 3 after the single group case. The group count is one entry past the end of groups, and so is 3 when the blob has three groups. The pointer released was then whatever follows the allocation, and all the row arrays leaked |
| fixed | `pIQ_Cali_LSC_EX_Apply` | No allocation was checked before use |
| fixed | `pIQ_Cali_LSC_EX_Apply` | The loops run over the group count of the blob, which was not checked against the three groups of the context, nor the table length against the 0x20 bytes that are read. DrvAlgo_IF_ApiSet compares both with the size of the blob |
| open | `pIQ_Cali_LSC_EX_Apply` | with one calibrated group, the three u16 at ctx+0x3f20 are written only for that group, while the tables and the ctx+0x407d value go to all three |
| fixed | `pIQ_Cali_ALSC_EX_Apply` | Only one row array was released, and its index was the value a loop counter is left with: the group count, or 3 after the single group case. The group count is one entry past the end of groups, and so is 3 when the blob has three groups. The pointer released was then whatever follows the allocation, and all the row arrays leaked |
| fixed | `pIQ_Cali_ALSC_EX_Apply` | No allocation was checked before use |
| fixed | `pIQ_Cali_ALSC_EX_Apply` | With two calibrated groups the loop runs over the group count of the blob, which was not checked against the three groups of the context |
| fixed | `pIQ_Cali_ALSC_EX_Apply` | The tables are read as 0x1fe bytes each, whatever the entry count is. Fewer entries are now refused. DrvAlgo_IF_ApiSet compares the group and entry counts with the size of the blob |
| fixed | `IqInit` | none of the three allocations was checked |
| fixed | `IQ_para_inter` | the result stayed 0 when x0 &lt;= x &lt;= x1 and no pass found the remainder below the step. That happened for every x when x1 - x0 &lt; 16 (step is 0), and near x1 when x1 - x0 is not a multiple of 16 |
| fixed | `DrvAlgo_IF_AWB_SetAttr` | the allocation was not checked |
| fixed | `DrvAlgo_IF_AWB_GetAttr` | the allocation was not checked |
| fixed | `DrvAlgo_IF_AWB_SetAttrEx` | the allocation was not checked |
| fixed | `DrvAlgo_IF_AWB_GetAttrEx` | the allocation was not checked |
| open | `DrvAlgo_IF_ApiSet` | id 0x1027 (R2Y) accepts 0x18 bytes but its message reports 0x1c as the correct size |
| open | `DrvAlgo_IF_ApiGet` | id 0x1027 (R2Y) accepts 0x18 bytes but its message reports 0x1c as the correct size |
| open | `IQ_API20_SET_ADJUV` | bytes 4 and 0 are set up in the first entry only |
| fixed | `IQ_API20_SET_WDR_LOC` | the table index was not checked. It comes from user space and there are 16 blocks, so a large one read past the end of ctx |
| open | `IQ_API20_SET_WDR_LOC` | the table copy stops after 255 values, so the u16s at +0x206 and +0x406 of the entry are never written. They keep the values of the IQ file, and writing them would change the picture |
| fixed | `IQ_API20_WDRCurveAdv_RecoveryToEasyModeCurve` | that index comes from user space and was not checked against the 16 tables there are, see IQ_API20_SET_WDR_LOC |
| open | `IQ_API20_WDRCurveAdv_TransformFcCurveToGammaDomain` | the +0x3d9c8 entry is looked up over the +0x3d3c8 and +0x3d5c8 tables while they are still being filled, so entries above i still hold their earlier contents |
| open | `IQ_CCM_SaturctionCalc` | The product is written back into the matrix it is computed from, so the second and third row use the finished rows above them, not the input |
| open | `IQ_CCM_SaturctionCalc` | The limit takes the largest diagonal element as unsigned, before the sign of the 13 bit value is applied. An all zero diagonal divides by 0, which gives 0. Both are part of the colours that the IQ files were tuned with |
| fixed | `IQ_Patch_NR3D_calc_motion_th_gain` | num (ctx+0x1fa), from the IQ file, was not limited to 12, so a larger value overran the tables |
| open | `IspRegSetHDR` | the sum starts at 0x400 and that seed stays in it when the sum is divided by the number of accepted samples |
| open | `Drv_CSISetLane` | this CSI 1 path writes the polarity through the 4-lane (CSI 0) block |
| fixed | `cleanup_module`, `camdriver_exit` | the ISP threads could not be stopped, and VIF, the scaler device and two kernel callbacks were left, so the kernel crashed after the module was removed |
| fixed | `isp_remove` | the interrupt stayed requested and the `isp0` link stayed |
| fixed | `mstar_ispmid_remove` | `isp_fe`, `ispmid_cusapi`, `ispmid0` and its link stayed |
| fixed | `csi_remove` | the device was destroyed by a device number it does not have, and one register bank stayed mapped |
| fixed | `mhal`, all registrations | what other modules register (the VPE allocators, the VIF callback, the sensor driver) stayed after they were removed, and a second registration was refused; the next call went into unloaded code |
| fixed | `rgn_exit`, `RgnSysfsDeInit` | nothing called it, so the region device stayed once overlays had been used, and the kernel crashed when they were used after the module was loaded again; its device number stayed taken too |

## mi_common

| Status | Location | Problem |
|---|---|---|
| fixed | `MI_DEVICE_Ioctl` | without an argument the handler got a NULL payload, which nearly all of them dereference. MI_RGN_DeInit() is the one library call that does this. Commands that carry data are refused, and the others get a zeroed payload, as only the number part of cmd is checked against the module's table |
| fixed | `MI_DEVICE_Ioctl` | a failed header copy was ignored and the partly zeroed header used |
| fixed | `MI_DEVICE_Ioctl` | the ERR_PTR from memdup_user() was not checked, and a length shorter than what the handler uses let it run past the buffer. The caller chooses both the length and the size in cmd, so neither can be trusted. The largest payload any module takes is 440 bytes (MI_AI_SetVqeAttr); give every handler at least 512 |
| fixed | `MI_DEVICE_Ioctl` | the buffer was not zeroed, so what the handler did not fill leaked kernel heap to userspace, and it had the caller's length, zero included (see above) |
| fixed | `MI_DEVICE_Ioctl` | a failed copy to userspace was ignored |
| fixed | `MI_DEVICE_Open` | with no match, mdev is derived from the list head, the word read below is not a callback, priv leaked and open returned 0 |
| fixed | `MI_DEVICE_Register` | the minor stayed allocated and the ERR_PTR was left in the caller's structure |
| fixed | `MI_SYS_Is_InsmodModule` | only strlen(name) bytes were compared, so "mi" matched "mi_sys" and a short stored name was read past its end |
| fixed | `debug_file_write` | count was not limited to the 256 bytes every module's destination has (only the terminator index was), and count == 0 cleared the byte before the buffer |
| open | `_MI_OS_ThreadWrapper` | the handle is freed here while the creator still holds it, so MI_OS_ThreadStop() must not be used on a thread that has returned. No module calls the MI_OS_Thread functions and they are not exported |
| fixed | `MI_OS_ThreadCreate` | failure is an ERR_PTR, which a NULL test misses |
| open | `MI_OS_ThreadCreate` | SCHED_NORMAL does not take these priorities, so this has no effect. Which policy was meant is not known |
| open | `MI_OS_MutexLock` | success is reported even when the lock was not taken. This and the other MI_OS wrappers are not exported and have no caller |
| open | `MI_OS_SemaphoreDown` | success is reported even when the wait was interrupted |
| open | `MI_OS_WaitCond` | success is reported even when the wait was interrupted |

## mi_sys

| Status | Location | Problem |
|---|---|---|
| fixed | `MI_SYS_IOCTL_ConfigPrivateMMAHeap` | the caller's heap name was the format string, so any '%' in it read, or with %n wrote, through stray kernel words. The name may also fill its 32 bytes without a NUL |
| fixed | `MI_SYS_IOCTL_FlushInvCache` | the range was not checked. Cache maintenance on an address that is not mapped faults, which is an oops in here. ctx[3] is the open file: calls from other modules have none and may pass kernel addresses |
| fixed | `MI_SYS_IOCTL_MmaAlloc` | the buffer name is a pointer chosen by the caller and was read as a kernel string, and the heap name was not terminated |
| fixed | `MI_SYS_IOCTL_GetFd` | for an unknown port the callee leaves fd alone, and the caller got the kernel address of the payload as its fd |
| fixed | `MI_SYS_IOCTL_ChnOutputPortGetBuf` | without a buffer the handle is not set, and the caller got a word of the kernel stack |
| fixed | `MI_SYS_IOCTL_ChnInputPortGetBuf` | without a buffer these stay unset, and 132 bytes of the kernel stack were copied to the caller |
| fixed | `MI_SYS_IOCTL_Mmap` | the slot started as a leftover register, which was returned as the address when MI_SYS_IMPL_Mmap() refused its arguments |
| fixed | `MI_SYS_IOCTL_GetBindbyDest` | the block started with the ctx and payload addresses and two leftover registers, which reach the caller on failure |
| fixed | `MI_SYS_IOCTL_Exit` | the first init reference belongs to init_module(). One MI_SYS_Exit() too many dropped it too, which tore down the heaps and slab caches under the modules that use them, and hit a BUG() if anything was still allocated |
| fixed | `read_yuv_file` | the address limit stayed raised |
| fixed | `write_yuv_file` | the address limit stayed raised, here and below. The calling task could then pass kernel addresses to any system call |
| fixed | `_MI_SYS_IMPL_ANON_MMap` | a failure was dropped, and the caller got an address with nothing, or only part of the buffer, behind it |
| fixed | `parse_miuprotect_file` | a read error passed, and 100 bytes left no NUL |
| fixed | `parse_miuprotect_file` | this moved buf, which is passed to kfree() |
| fixed | `_MI_SYS_IMPL_BindChannelPort` | a module without these hooks has ports that cannot be bound, but nothing keeps userspace from asking for it |
| fixed | `_MI_SYS_IMPL_BindChannelPort` | the input side's hook got the private word (+0x84) of the output side's module device. The later hook at +0x4c gets the input side's own |
| fixed | `_MI_SYS_IMPL_UserGetInputPortBuf` | the config comes from userspace, and mi_sys_buf_mgr_get_size() BUG()s on another type, an unknown pixel format and a size of 0, which sizes near the u16 and u32 limits round or wrap to |
| fixed | `MI_SYS_IMPL_GetChnPortFrameRate` | only the other branch tested for NULL |
| fixed | `_MI_SYS_IMPL_UnMmapUserVirAddr` | the user can have unmapped the buffer already, or another process can return it. Flushing an address that is not mapped is an oops |
| fixed | `MI_SYS_IMPL_SetChnMMAConf` | the user's name need not have a NUL |
| fixed | `MI_SYS_IMPL_GetChnMMAConf` | the length comes from userspace, and 0 put the NUL one byte before the buffer |
| fixed | `MI_SYS_IMPL_GetBindbyDest` | the port is the caller's, and an unknown or unbound one was a BUG() |
| fixed | `MI_SYS_IMPL_ChnOutputPortGetBuf` | the port comes from userspace. An unknown one failed above with ret set, then hit the BUG() below |
| fixed | `MI_SYS_IMPL_ChnInputPortGetBuf` | the buffer leaked, and with it one of the port's three slots, and \*handle was not set |
| open | `MI_SYS_IMPL_GetChnBufInfo` | the outer loop runs u32DevChnNum times but repeats the same work on the first pass (for the input ports) and the last pass (for the output ports) of the channel; it is kept as the binary has it. Any failed check is logged and BUG()s. Returns 0 |
| fixed | `MI_SYS_IMPL_MmaAlloc` | the size comes from userspace, and 0 was a BUG(). MI_SYS_ConfigPrivateMMAPool() also gets here with 0, when rounding its size up to a page wraps |
| fixed | `MI_SYS_IMPL_MmaAlloc_Timeout` | ret was not initialised, so a timeout of 0 returned whatever its register held, possibly 0 with no buffer |
| fixed | `MI_SYS_IMPL_MmaFree` | the address comes from userspace, and that of a buffer still in use was a BUG() |
| fixed | `_MI_SYS_IMPL_ConfigDevChnPrivateMMAHeap` | the module id comes from userspace and was used as an index unchecked. The tables have 28 entries |
| fixed | `_MI_SYS_IMPL_ConfigDevChnPrivateMMAHeap` | this unlinked the heap's list head instead of the entry, so every private heap was lost from the list and the others stayed linked to the entry freed below |
| fixed | `_MI_SYS_IMPL_ConfigChnPortBufPrivateMMAHeap` | the module id comes from userspace and was used as an index unchecked. The tables have 28 entries |
| fixed | `_MI_SYS_IMPL_ConfigChnPortBufPrivateMMAHeap` | the output port kept its pointer to the allocator freed here, and took its next buffer from it |
| fixed | `_MI_SYS_IMPL_ConfigChnPortBufPrivateMMAHeap` | this failure was reported as success |
| fixed | `_MI_SYS_IMPL_ConfigChnPortBufPrivateMMAHeap` | the channel and port come from userspace and were not checked, so this could write anywhere. The entry is still kept, as for a device that registers later |
| fixed | `MI_SYS_IMPL_MemsetPa` | these are the caller's own arguments, and a zero address or length was a BUG() |
| fixed | `MI_SYS_IMPL_MemcpyPa` | these are the caller's own arguments, and a zero address or length was a BUG() |
| fixed | `MI_SYS_IMPL_BufFillPa` | the half-height chroma plane (i == 1, format 11 only) was offset by the full y, so its fill landed too low, and past the end of the frame for y in the lower half |
| fixed | `MI_SYS_IMPL_BufFillPa` | an empty rectangle, or a chroma plane of less than one row, asked MI_SYS_IMPL_MmaAlloc() for 0 bytes: a BUG() |
| fixed | `MI_SYS_IMPL_BufFillPa` | the frame is the caller's, and one without an address or stride was a BUG() |
| fixed | `MI_SYS_IMPL_BufBlitPa` | the rect heights were never read, so the copy ran down to the end of the frame and overwrote what is below the rectangle |
| fixed | `MI_SYS_IMPL_BufBlitPa` | an empty rectangle was a BUG(). There is nothing to copy, as for one that starts outside its frame |
| fixed | `MI_SYS_IMPL_BufBlitPa` | the frames are the caller's, and one without an address or stride was a BUG() |
| fixed | `_MI_SYS_IMPL_DeInitOutputPort` | see MI_SYS_IMPL_GetFd(). By number, this could release another port's object and leave this port's behind, pointing at the memory freed after this |
| open | `mi_sys_internal_main_worker_thread` | the "has only %d devchns" warning gets one argument less than its format has conversions, and the ones it gets do not match the text |
| fixed | `mi_sys_internal_main_worker_thread` | a NULL task was read before the test for it |
| fixed | `mi_sys_user_mmap_close` | unmapping part of a buffer, or moving it with mremap(), was a BUG() here, or freed the record twice |
| fixed | `mi_sys_userdev_mmap` | the semaphore stayed locked, and the next map or unmap of any buffer hung |
| fixed | `mi_sys_buf_mgr_user_map` | the parameter block leaked |
| fixed | `mi_sys_buf_mgr_user_map` | the sg_table was freed twice, here and by mi_sys_userdev_release_file() after the fput() above. A process gets here by running out of address space |
| fixed | `mi_sys_buf_mgr_user_map` | another thread can unmap the buffer before this looks, which was a BUG(). The file owned the sg_table |
| fixed | `mi_sys_buf_mgr_user_unmap` | the record was read after the semaphore was released, when another thread can have freed it with munmap() |
| open | `_mi_sys_clear_padding` | the surface height is the number of padding rows, not the plane height |
| fixed | `_mi_sys_clear_padding` | height rows were mapped but aligned_height rows are written, and the mapping was not checked |
| fixed | `mi_sys_mma_allocator_on_release` | both walks shared one "next" cursor, so after the first heap this went on to a child node, or to the list head inside the heap, and read it as the next heap. With more than one heap, or two private heaps, releasing one of them followed garbage pointers |
| fixed | `mi_sys_alloc_chunk` | the owner's name was the format string |
| fixed | `mi_sys_SetMiuProtect` | blockId was not checked, and there are 4 slots |
| fixed | `mi_sys_SetMiuProtect` | without a node for the block, the entry of the MIU itself was taken for one, unlinked and freed |
| fixed | `miu_protect_write` | with too few words argv[6] was tested unset |
| fixed | `miu_protect_write` | the text was not terminated |
| fixed | `_MI_SYS_IMPL_Common_WriteProc` | many handlers, all of mi_rgn's among them, use their words without looking at argc, and a missing one was a stray pointer |
| fixed | `_MI_SYS_IMPL_Common_WriteProc` | more than 20 words overran argv |
| fixed | `_MI_SYS_IMPL_Common_WriteProc` | writing an empty line was a BUG() |
| fixed | `_MI_SYS_IMPL_Common_WriteProc` | the words leaked here |
| fixed | `_MI_SYS_IMPL_Common_WriteProc` | 31 is a byte count to the caller, which then wrote the rest of its text as another command |
| fixed | `mi_dump_buffer_delay_worker_write` | the text was not terminated |
| fixed | `_MI_SYS_IMPL_Allocator_WriteProc` | the text was not terminated, nor the path below |
| fixed | `_MI_SYS_IMPL_Allocator_WriteProc` | 31 is a byte count to the caller |
| fixed | `MI_SYS_LOG_IMPL_PrintLogToBuf` | the length of the untruncated text was used |
| fixed | `MI_SYS_LOG_IMPL_PrintLog` | the finished text was a format string again. It holds names that come from userspace: a heap name with a "%s" in it, which is not found and logged, was an oops |
| fixed | `MI_SYS_LOG_IMPL_ProcRead` | the table has 9 names, and a debug_level starting with a 9 took the path text behind it for a pointer |
| fixed | `MI_SYS_LOG_IMPL_ProcWrite` | 256 bytes or more left no NUL, and the copy below ran on into str, which it was writing, and past it |
| fixed | `MI_SYSCFG_SetMemory` | a word that is not a number stored a stack word |
| fixed | `MI_SYSCFG_SetMmap` | the count is whatever was written to memory_info, and the table has room for 100 entries |
| fixed | `MI_SYSCFG_SetMmap` | a name of 32 characters or more overran the stack buffer, and fields that were not given were stored uninitialised |
| fixed | `MI_COMMON_Poll` | see MI_COMMON_PollRelease(). The callback is gone once the object is released, and the fd then reports POLLERR |
| fixed | `_MI_SYS_IMPL_CommonInfo_WriteProc` | without a '\n' the parse ran past the copied text |
| fixed | `commonraw_proc_write` | the text had no room for a NUL, and MI_SYSCFG_SetMmap() reads it with sscanf() |
| fixed | `commonraw_proc_read` | MI_SYSCFG_ShowMmap() prints a line of up to 200 bytes whatever the count and returns the count, so a short read overran the buffer and a long one copied uninitialised kernel memory to the reader |
| fixed | `MI_COMMON_PollRelease` | the object was freed here even if its file was still open. A process that asked to close the fd but kept it, or a dup of it, then polled freed memory. The file now has a reference of its own |
| fixed | `MI_COMMON_GetPollNamedFd` | a failed anon_inode_getfile() returns an ERR_PTR, which the NULL test let through to fd_install(). The object held a pointer to its file and the file one to the object, neither with a reference: see MI_COMMON_PollRelease(), and here get_file() on a closed file. +0x2c counts who keeps the object in memory; the words from +0x30 belong to the caller |
| fixed | `_MI_SYS_Determine_InferenceRootPassWorker` | this incremented i, so it only compared with channel 0, and ran off the end of the device when no channel shares its root |
| fixed | `mi_sysmem_heap_alloc` | the pages are off the local list by now, so they and the scatterlist leaked |
| fixed | `cleanup_module` | the log thread, the work queue, the shrinker, the delayed work and the heaps were left, and the kernel crashed after the module was removed. The command queue buffers stay mapped: `mhal` keeps their address |
| fixed | `MI_SYS_IMPL_Exit` | the video heap was released before logging had given back its two buffers, which stops the kernel. A heap with memory still allocated is now left, with a warning |
| fixed | `_MI_SYS_IMPL_Drv_Proc_Exit` | `mi_bufqueue_status` was removed under another name and stayed, and `/proc/mi_modules`, which is `mi_common`'s, was removed |
| fixed | `_MI_SYS_IMPL_Proc_RemoveDev` | the file of a device was removed under the semaphore that a command written to it needs, and `MI_SYS_IMPL_UnRegisterDev` added the one of the device list: both waited for ever, and so did every later open and close of a device |
| fixed | `_MI_SYS_IMPL_Common_RegProc` | the device was set after the file was made: a read in that moment used the freed device that had the place before |

## mi_sensor

| Status | Location | Problem |
|---|---|---|
| fixed | `MI_DEVICE_GetDebugLevel` | the count wrapped when the device was opened 256 times |
| fixed | `MI_SNR_IMPL_CustFunction` | dir > 1 was logged as an error and 0xa01b2003 remembered as the return value, but the function carried on and executed the command anyway |
| fixed | `MI_SNR_IMPL_CustFunction` | Every path that returns 1 leaked the vmalloc buffer, and the vmalloc result was never checked for NULL. A size of 0 still passes NULL on, as there may be commands without data |
| fixed | `MI_SNR_GetCurRes` | the current index was not copied back to \*res_idx |

## mi_shadow

| Status | Location | Problem |
|---|---|---|
| fixed | `_MI_SHADOW_OnHelp` | each line of the dump was the format string |
| fixed | `MI_SHADOW_IMPL_SetChannelStatus`, `_MI_SHADOW_IMPL_GetPortBuf` | the channel number was not checked against the number of channels |

## mi_divp

| Status | Location | Problem |
|---|---|---|
| fixed | `mi_divp_CheckFrameID` | the channel id was not range checked |
| fixed | `mi_divp_StopOneChnl` | the channel id was not range checked |
| fixed | `mi_divp_ProcessOneChnl` | the channel id was not range checked. It is also stored before argv[2] has been validated, which is kept |
| fixed | `_MI_DIVP_CreateDevice` | setup also carried on without a mi_sys device, and registering the proc commands for it ended in BUG() |
| fixed | `MI_IMPL_DIVP_CreateChn` | chn was not range checked, and is used to write to the channel array. There are seven entries, but the mi_sys device has six channels |
| fixed | `MI_IMPL_DIVP_CreateChn` | every close of the device file tears the device down. Another process that still had it open could go on with the mi_sys device that was freed |
| fixed | `MI_IMPL_DIVP_StartChn` | a channel that was never created was started as well, and frames then reached the HAL without an instance |
| fixed | `MI_IMPL_DIVP_StopChn` | the channel id was not range checked here |

## mi_vif

| Status | Location | Problem |
|---|---|---|
| fixed | `_MI_VIF_DumpRegBank` | the result of ioremap() was not checked |
| fixed | `MI_VIF_IMPL_Init` | the count was a byte, which wraps when the device is opened 256 times. The next three bytes are unused |
| fixed | `MI_VIF_IMPL_SetDevAttr` | the HAL block was not cleared, only the words set below were initialised |
| fixed | `MI_VIF_IMPL_SetDevAttr` | the record got the start of the HAL block, whose layout differs from the caller's attributes: only words 0 to 2 line up, word 3 landed in word 5 and word 4 in word 10. The other words were uninitialised stack, which MI_VIF_IMPL_GetDevAttr() hands to userspace. It and _MI_VIF_OnDumpDevAttr() both read the record in the caller's layout |
| fixed | `MI_VIF_IMPL_SetDevAttr` | attributes the HAL refuses (interface or HDR mode) ended in BUG() |
| fixed | `MI_VIF_IMPL_SetChnPortAttr` | the pixel-format and bit-mode error returns left the channel mutex locked |
| fixed | `MI_VIF_IMPL_SetChnPortAttr` | a channel the HAL refuses ended in BUG(). It only takes 0 and 4 |
| fixed | `MI_VIF_IMPL_SetChnPortAttr` | devices 1 to 3 can be enabled, but only device 0 is created. The mutexes of the others are never initialised, and locking one is an oops. This function, MI_VIF_IMPL_EnableChnPort() and MI_VIF_IMPL_DisableChnPort() now test the created flag at +0x4 |
| fixed | `MI_VIF_IMPL_EnableChnPort` | a device that was never created was not noticed (see MI_VIF_IMPL_SetChnPortAttr()), and port 1 of channels 1 to 3 could be enabled although the HAL has no such channels, so that disabling it ended in BUG() |
| fixed | `MI_VIF_IMPL_DisableChnPort` | see MI_VIF_IMPL_SetChnPortAttr() |
| fixed | `MI_VIF_IMPL_DeInit` | MI_VIF_IMPL_Init() keeps the count raised when it cannot create the device, and closing the file then ended in BUG() |
| fixed | `MI_VIF_IMPL_DeInit` | port 1 was flushed according to the enable flag of port 0 (+0x18, not +0x98) |
| fixed | `MI_VIF_IMPL_Query` | the HAL looks the channel up in a table that only has entries for 0 and 1, and any other channel made it follow a NULL pointer |
| fixed | `MI_VIF_IMPL_SetDev2SnrPadMux` | a failed copy_from_user() was only logged, and the zero-filled entries were still stored and applied; count was not checked against the four devices, so a larger count wrote past the device records |
| fixed | `MI_VIF_IMPL_Query` | a refusal by the HAL ended in BUG() |

## mi_vpe

| Status | Location | Problem |
|---|---|---|
| fixed | `MI_VPE_GetChannelRegionLuma` | count \* 8 bytes were copied into the 48-byte buffer with no bound check, so a count above 6 overran the payload on the stack |
| fixed | `MI_VPE_IOCTL_Alloc_IspDataBuf` | 0 was returned whatever the impl did, so a failed allocation looked like a success with a NULL address |
| fixed | `_MI_VPE_DumpTaskFile` | the path was copied with strcpy() into the 32 bytes the record has for it, overwriting the fields after them, and the port was read from argv[4], the same word as the resolution-change flag |
| fixed | `_MI_ISP_EnqueueInputTask` | The command block built at the end takes the plane addresses (+0x28) and strides (+0x40) of a frame description that is the constant NULL, so a frame buffer (as opposed to realtime input) crashed the kernel. MHAL sets up the read DMA with them, and they are at these offsets in the frame data of the input buffer info (+0x20), so that is what is used now |
| fixed | `_MI_ISP_EnqueueInputTask` | The first warning read the buffer type through a NULL pointer when there was no input buffer |
| fixed | `_MI_VPE_CreateDevice` | when request_irq() failed, free_irq() was called for it, and again by MI_VPE_IMPL_DeInit() |
| fixed | `_MI_VPE_CheckPortCropInfo` | the height was clipped against the source width instead of its height, and a window that starts outside the source got a size that wrapped around. It is 0 now, which the caller takes as no crop |
| fixed | `_MI_SCL_EnqueueInputTask` | when MI_SYSCFG_GetMmapInfo finds no EMI region the error was logged but the info pointer (NULL) was still dereferenced for the second plane |
| fixed | `_MI_SCL_EnqueueInputTask` | the zoom sizes were tested with a bitwise AND, so a zoom was dropped when they had no bit in common, for example the full width and half the height |
| fixed | `_MI_SCL_EnqueueInputTask` | a failed mi_sys_Vmap() was not noticed in the debug buffer clearing |
| fixed | `_MI_VPE_CalcAfInfo` | the row base was advanced by 0x1b0 \* row in place, so from the third row on it pointed at the wrong row and then past the buffer; the low 32 bits of a sum were sign extended; and an empty window divided by zero |
| fixed | `_MI_SCL_DequeueOutputTask` | a failed mi_sys_Vmap() was not noticed in the two debug paths that map a buffer, and the metadata buffer was one byte short: MHAL writes 0x10c bytes of header and then the statistics |
| fixed | `MI_VPE_IMPL_CreateChannel` | the SCL instance leaked when the pixel format or the sensor id was rejected after it had been made, or the ISP create failed; and the metadata buffer was one byte short (see _MI_SCL_DequeueOutputTask()) |
| fixed | `MI_VPE_IMPL_DestroyChannel` | A channel destroyed while it was started, or with a port enabled, stayed enabled in mi_sys, whose worker then took the cleared semaphore of the record and crashed. It is stopped first now, as MI_VPE_IMPL_DeInit() does |
| fixed | `MI_VPE_IMPL_DestroyChannel` | The metadata buffer was freed again by the next call when the SCL instance could not be destroyed |
| fixed | `MI_VPE_IMPL_StartChannel` | an invalid or closed channel was logged as an error, but 0 was returned |
| fixed | `MI_VPE_IMPL_DeInit` | Of the 256 buckets of the ISP buffer table only the first was emptied, so the buffers of a process that did not free them were kept |
| fixed | `MI_VPE_IMPL_DeInit` | The walk read the next pointer of an entry after overwriting it with 0x10ac (the source line number) and freeing it |
| fixed | `MI_VPE_IMPL_DeInit` | A channel in run mode 1 is in neither of the two channel counts, and was left running when no other channel existed |
| fixed | `MI_VPE_IMPL_SetPortMode` | the pixel format was not checked. mi_sys hits a BUG() for one above 0x4b when it allocates the output buffer |
| fixed | `MI_VPE_IMPL_Alloc_IspDataBuf` | Every failure returned 0, and all but the last one leaked the entry |
| fixed | `MI_VPE_IMPL_Alloc_IspDataBuf` | mi_sys hits a BUG() for a size of 0 or above 1 MiB, its largest buffer |
| fixed | `MI_VPE_IMPL_Alloc_IspDataBuf` | A process that unmapped its buffer without freeing it could get the same address for the next one, which was a BUG() here. The old entry has lost its user mapping in that case, so it is released. The entry got a word at +0x18 for the mapped size, which mi_vpe_IspUserBuf_Size() reads |
| fixed | `MI_VPE_IMPL_Free_IspDataBuf` | after a match the entry was unlinked, poisoned and freed, and the loop then read its next pointer from the freed (poisoned) node instead of ending |
| fixed | `MI_VPE_IMPL_GetIspApiData` | the caller's length was not bounded by the 0x14000 bytes of the bounce buffer, nor by the size of a mapped buffer; the bounce buffer was not zeroed, so a failed read gave kernel heap to user space, and `MI_ISP_IQ_GetParaInitStatus`, where mhal writes one byte of four, never read as 1; and neither copy was checked |
| fixed | `MI_VPE_IMPL_SetIspApiData` | the caller's length was not bounded by the 0x14000 bytes of the bounce buffer, nor by the size of a mapped buffer, and the copy was not checked |

## mi_rgn

| Status | Location | Problem |
|---|---|---|
| fixed | `_MI_RGN_IMPL_DumpFrontBufToFile` | a long directory name overran the buffer |
| fixed | `_MI_RGN_IMPL_DumpRgnBufToFile` | this error path leaked the path buffer |
| fixed | `_MI_RGN_IMPL_DumpRgnBufToFile` | a long directory name overran the buffer |
| fixed | `MI_RGN_IMPL_SetBitMap` | an unknown pixel format from the application ended in BUG() |

## mi_venc

| Status | Location | Problem |
|---|---|---|
| fixed | `MI_VENC_GetH264InterPred` | the result was never copied back to the caller |
| fixed | `MI_VENC_GetH265InterPred` | the result was never copied back to the caller |
| fixed | `_MI_VENC_ParseNalu` | the last entry's length was only set for a slice, so it stayed undefined when no slice starts in the bytes searched or after eight NAL units. The last entry runs to the end of the pack |
| open | `mi_venc_get_stream_0001187c` | the ring pool request goes out with record[0] (ring pool handle) and record[13] (timeout) never written. The handler reads both, and libmi_venc.so sets both. Nothing in the module fills in the mapping at state + 0x48 and + 0x50 either, so getting a stream from inside the kernel cannot work, and no module tries. With the request cleared the handler refuses it instead of following a stray pointer |
| open | `MI_VENC_GetStream` | timeout_ms is range checked and then dropped. The helper never receives it, but cannot work anyway (see there) |
| fixed | `mi_venc_is_ring_pool` | the ring pool handles below are kernel pointers that come back from the caller, and mi_sys follows them after no more than a magic test that ends in BUG(). Only the pool of a channel is accepted |
| open | `MI_VENC_VAT_GetAntiTamperBytes` | the slot is kept in 16 bits but compared with the whole quotient. Once the boot time is past 65535 \* 900 s (late 1971) they never match, and the call count stays 0. The bytes go into the stream for a checker that is not known, so they are left as they are |
| fixed | `_MI_VENC_OnBindInputPort` | negative channels passed this signed test |
| fixed | `_MI_VENC_OnUnBindInputPort` | negative channels passed this signed test |
| fixed | `_MI_VENC_OnGetInputPortBindCapability` | negative channels passed this signed test |
| fixed | `_MI_VENC_NeedIndividualWorkThread` | the channel was compared as signed and only against the upper bound, so -1 (nothing bound) passed and the state was read 0x908 bytes before the first channel |
| fixed | `_MI_VENC_ProcFrameCnt` | up to 63 is accepted, but there are 16 channels |
| fixed | `_MI_VENC_ProcDumpOut` | the code went on after invalid input, including a failed parse, and a negative channel was not noticed. The path was copied without a length limit |
| fixed | `_MI_VENC_ProcDumpInBig` | the code went on after invalid input, including a failed parse, and a negative channel was not noticed. The path was copied without a length limit |
| fixed | `_MI_VENC_ProcDumpIn` | the code went on after invalid input, including a failed parse, and a negative channel was not noticed. The path was copied without a length limit |
| fixed | `_MI_VENC_ProcDropStream` | the helper can return without setting channel, and it lets 16 through, which is one too many |
| fixed | `_MI_VENC_ProcDumpDram` | A bad channel number was only reported. The code went on and indexed the channel array with it, and with an uninitialised value if sscanf() failed. A negative number was not even reported |
| fixed | `_MI_VENC_ProcDumpDram` | path was copied with strcpy() into 128 bytes, and the file name was built from it with sprintf() into another 128 bytes |
| fixed | `_MI_VENC_ProcessTaskDone` | a long dump path overran the buffer |
| fixed | `_MI_VENC_CreateDevice` | errors before mi_sys_RegisterDev() returned without destroying the MHAL device or freeing the irq. If mi_sys_RegisterDev() failed, the NULL handle was still unregistered, which is a BUG(), device[0] stayed 1 and the irq stayed requested |
| fixed | `VENC_IP_ISR` | only 0xa002201f from GetEngStatus is handled. After any other error the uninitialised status was used. It now counts as an unknown status |
| fixed | `VENC_IP_ISR` | the range check on u32ChnIdInJpegImi is signed, so the initial value -1 passed it and the code then wrote to the memory before the channel array |
| fixed | `MI_VENC_IMPL_CreateChn` | negative channels passed this signed test |
| fixed | `MI_VENC_IMPL_CreateChn` | an unknown rate control mode left both pointers NULL, and they were read anyway |
| fixed | `MI_VENC_IMPL_CreateChn` | mi_sys also reads a flag from this word |
| fixed | `MI_VENC_IMPL_CreateChn` | the device slot stayed taken, so failed attempts used up all slots |
| fixed | `MI_VENC_IMPL_StartRecvPicEx` | negative channels passed this signed test |
| fixed | `MI_VENC_IMPL_StartRecvPicEx` | MI_VENC_SetMaxStreamCnt() accepts 0, and starting the channel then ended in BUG() |
| fixed | `MI_VENC_IMPL_StartRecvPicEx` | the reference buffers leaked, as the next start allocates again |
| fixed | `MI_VENC_IMPL_StopRecvPic` | negative channels passed this signed test |
| fixed | `_MI_VENC_EnqueueInputTask` | a long dump path overran the buffer |
| fixed | `_MI_VENC_EnqueueInputTask` | once the channel was destroyed the frame went on to the encoder without it |
| fixed | `MI_VENC_IMPL_Query` | negative channels passed this signed test |
| fixed | `MI_VENC_IMPL_SetChnAttr` | negative channels passed this signed test |
| fixed | `MI_VENC_IMPL_GetChnAttr` | negative channels passed this signed test |
| fixed | `MI_VENC_IMPL_GetStream` | negative channels passed this signed test |
| fixed | `MI_VENC_IMPL_GetStream` | a failed copy was ignored, and the frame taken |
| fixed | `MI_VENC_IMPL_ReleaseStream` | negative channels passed this signed test |
| fixed | `MI_VENC_IMPL_InsertUserData` | the kmalloc failure path returned without releasing the channel semaphore |
| fixed | `MI_VENC_IMPL_InsertUserData` | a failed copy_from_user was ignored. The uncopied tail is zeroed, the full length was stored and 0 returned |
| fixed | `MI_VENC_IMPL_InsertUserData` | negative channels passed this signed test |
| fixed | `MI_VENC_IMPL_SetMaxStreamCnt` | negative channels passed this signed test |
| fixed | `MI_VENC_IMPL_GetMaxStreamCnt` | negative channels passed this signed test |
| fixed | `MI_VENC_IMPL_RequestIdr` | negative channels passed this signed test |
| fixed | `MI_VENC_IMPL_EnableIdr` | negative channels passed this signed test |
| fixed | `MI_VENC_IMPL_GetFd` | a process that exited, or closed the fd, without MI_VENC_CloseFd() left the number on the channel. Every later caller got it, although it is not open in that process or is some other file. The object is now dropped and a new fd made. While another running process has the fd open the result is 0xa0022012, like that of MI_SYS_IMPL_GetFd(); the ioctl fails then |
| fixed | `MI_VENC_IMPL_GetFd` | negative channels passed this signed test |
| fixed | `MI_VENC_IMPL_GetFd` | without a free fd there is no poll object |
| fixed | `MI_VENC_IMPL_CloseFd` | negative channels passed this signed test |
| fixed | `_MI_VENC_DestroyDevice` | the slot index was passed to MI_VENC_IMPL_CloseFd instead of the channel id. channels[slot] was read again to report a channel that could not be destroyed, but MI_VENC_IMPL_DestroyChn clears that slot before it can fail |
| fixed | `MI_VENC_IMPL_GetRingPoolHandle` | negative channels passed this signed test |
| fixed | `MI_VENC_IMPL_SetRoiCfg` | negative channels passed this signed test |
| fixed | `MI_VENC_IMPL_GetRoiCfg` | negative channels passed this signed test |
| fixed | `MI_VENC_IMPL_SetRoiBgFrameRate` | negative channels passed this signed test |
| fixed | `MI_VENC_IMPL_GetRoiBgFrameRate` | negative channels passed this signed test |
| fixed | `MI_VENC_IMPL_SetH264SliceSplit` | negative channels passed this signed test |
| fixed | `MI_VENC_IMPL_GetH264SliceSplit` | negative channels passed this signed test |
| fixed | `MI_VENC_IMPL_SetH264InterPred` | negative channels passed this signed test |
| fixed | `MI_VENC_IMPL_GetH264InterPred` | negative channels passed this signed test |
| fixed | `MI_VENC_IMPL_SetH264IntraPred` | negative channels passed this signed test |
| fixed | `MI_VENC_IMPL_GetH264IntraPred` | negative channels passed this signed test |
| fixed | `MI_VENC_IMPL_SetH264Trans` | negative channels passed this signed test |
| fixed | `MI_VENC_IMPL_GetH264Trans` | negative channels passed this signed test |
| fixed | `MI_VENC_IMPL_SetH264Entropy` | negative channels passed this signed test |
| fixed | `MI_VENC_IMPL_GetH264Entropy` | negative channels passed this signed test |
| fixed | `MI_VENC_IMPL_SetH264Dblk` | negative channels passed this signed test |
| fixed | `MI_VENC_IMPL_GetH264Dblk` | negative channels passed this signed test |
| fixed | `MI_VENC_IMPL_SetH264Vui` | negative channels passed this signed test |
| fixed | `MI_VENC_IMPL_GetH264Vui` | negative channels passed this signed test |
| fixed | `MI_VENC_IMPL_SetH265SliceSplit` | negative channels passed this signed test |
| fixed | `MI_VENC_IMPL_GetH265SliceSplit` | negative channels passed this signed test |
| fixed | `MI_VENC_IMPL_SetH265InterPred` | negative channels passed this signed test |
| fixed | `MI_VENC_IMPL_GetH265InterPred` | negative channels passed this signed test |
| fixed | `MI_VENC_IMPL_SetH265IntraPred` | negative channels passed this signed test |
| fixed | `MI_VENC_IMPL_GetH265IntraPred` | negative channels passed this signed test |
| fixed | `MI_VENC_IMPL_SetH265Trans` | negative channels passed this signed test |
| fixed | `MI_VENC_IMPL_GetH265Trans` | negative channels passed this signed test |
| fixed | `MI_VENC_IMPL_SetH265Dblk` | negative channels passed this signed test |
| fixed | `MI_VENC_IMPL_GetH265Dblk` | negative channels passed this signed test |
| fixed | `MI_VENC_IMPL_SetH265Vui` | negative channels passed this signed test |
| fixed | `MI_VENC_IMPL_GetH265Vui` | negative channels passed this signed test |
| fixed | `MI_VENC_IMPL_SetJpegParam` | negative channels passed this signed test |
| fixed | `MI_VENC_IMPL_SetJpegParam` | the semaphore was not released |
| fixed | `MI_VENC_IMPL_GetJpegParam` | negative channels passed this signed test |
| fixed | `MI_VENC_IMPL_SetRcParam` | negative channels passed this signed test |
| fixed | `MI_VENC_IMPL_SetRcParam` | both error paths returned without releasing the semaphore, and the next call for the channel never came back |
| fixed | `MI_VENC_IMPL_GetRcParam` | negative channels passed this signed test |
| fixed | `MI_VENC_IMPL_SetRefParam` | negative channels passed this signed test |
| fixed | `MI_VENC_IMPL_GetRefParam` | negative channels passed this signed test |
| fixed | `MI_VENC_IMPL_SetCrop` | negative channels passed this signed test |
| fixed | `MI_VENC_IMPL_SetCrop` | the semaphore was not released |
| fixed | `MI_VENC_IMPL_GetCrop` | negative channels passed this signed test |
| fixed | `MI_VENC_IMPL_SetFrameLostStrategy` | negative channels passed this signed test |
| fixed | `MI_VENC_IMPL_GetFrameLostStrategy` | negative channels passed this signed test |
| fixed | `MI_VENC_IMPL_SetSuperFrameCfg` | negative channels passed this signed test |
| fixed | `MI_VENC_IMPL_GetSuperFrameCfg` | negative channels passed this signed test |
| fixed | `MI_VENC_IMPL_SetRcPriority` | negative channels passed this signed test |
| fixed | `MI_VENC_IMPL_GetRcPriority` | negative channels passed this signed test |
| fixed | `MI_VENC_IMPL_GetChnDevid` | the channel was not checked at all |
| fixed | `MI_VENC_IMPL_SetMaxStreamCnt` | only the function for other modules refused counts below 2 |

## mi_ai

| Status | Location | Problem |
|---|---|---|
| fixed | `MI_AI_GetFrame` | with AED enabled and a sample rate or bit width it does not know, the block size is 0 and the AED loop never ended |
| fixed | `_MI_AI_ProcDumpPcm` | a path longer than the buffer overran the stack |
| fixed | `MI_AI_IMPL_Disable`, `DisableChn`, `SetExtAecChn`, `MuteChn` | device and channel numbers from the application were not checked, so a wrong one read or wrote outside the device table |

## mi_ao

| Status | Location | Problem |
|---|---|---|
| fixed | `_MI_AO_ProcDumpPcm` | a path longer than the buffer overran the stack |
| fixed | `MI_AO_IMPL_SendFrame` | a frame larger than the buffer overran it, and the device was read before its number was checked |
| fixed | `MI_AO_IMPL_Disable`, `UpdateQueueStatus` | device and channel numbers were not checked |

## Libraries

All fixed. The kernel modules do not need these libraries, and the fixed
modules run with SigmaStar's libraries too.

| Library | Location | Problem |
|---|---|---|
| libmi_ai | `MI_AI_EnableChn`, `EnableReSmp`, `EnableVqe`, `EnableAenc`, `EnableAed` | a setup step that fails after the kernel accepted the call leaves the channel or the feature enabled; it is disabled again |
| libmi_ai | `MI_AI_GetFrame` | frame times overflow 32 bits; with several channels not every one is muted; a buffer is kept after a detector error |
| libmi_ai | `MI_AI_ReleaseFrame` | the buffer handle stays set after the buffer is returned |
| libmi_ai | `MI_AI_SaveFile` | the dump path overflows the file name buffers, and the wrong channels are opened |
| libmi_ai | `_MI_AI_CloseDumpFile` | closed files stay recorded as open and are closed or written again |
| libmi_ai | `_MI_AI_VqeInit`, `_MI_AI_AECInit` | an endless loop on failure; an error is returned |
| libmi_ai | `_MI_AI_SendToChnOutputPort`, `...ForQueueMode` | an empty or oversized queue gives a stale length or an overflow |
| libmi_ai | `_MI_AI_OpenDumpFile` | wrong word in an error message |
| libmi_ao | `MI_AO_EnableChn`, `EnableReSmp`, `EnableVqe`, `EnableAdec` | a failed setup leaves the channel or the feature enabled |
| libmi_ao | `MI_AO_ResumeChn` | a mutex is unlocked that is not held |
| libmi_ao | `_MI_AO_VqeInit` | an endless loop on failure; an error is returned |
| libmi_ao | `_MI_AO_CloseDumpFile` | closed files stay recorded as open |
| libmi_ao | `_MI_AO_OpenDumpFile` | the message names the capture variable instead of the playback one |
| libmi_iqserver | `thread_cmd_handle`, `MI_IQSERVER_GetApi`, `SetApi`, `UploadFile`, `DownloadFile`, `ProcessCmd` | lengths and counts from the network are not checked and overflow buffers |
| libmi_iqserver | `thread_listen_handle`, `thread_connect_handle`, `MI_IQSERVER_Open` | a failed thread creation is ignored and rejected connections leak |
| libmi_iqserver | `MI_IQSERVER_GetIspOutput`, `GetSensorRawData`, `...ByWDMA6`, `GetJpeg`, `GetCameraMode`, `pAllocDmaBuffer` | uninitialised or missing buffers are used, a DMA buffer leaks, and an unaligned raw width is sized too small |
| libmi_iqserver | `MI_IQSERVER_GetApi` | the reply to an AWB statistics request carries the two block counts in place of the last 8 bytes of the data |
| libmi_iqserver | `MI_IQSERVER_SetDataPath` | a long or NULL path overflows |
| libmi_iqserver | `mst_Sock_Connect`, `mst_NoBlock_Recv`, `mst_NoBlock_Send` | an address list leaks, a receive can exceed the buffer, and a closed socket kills the process with SIGPIPE |
| libmi_iqserver | `IQSERVER_load_xml_data` | failures return success and leak the file |
| libmi_isp | `MI_ISP_API_EXCUTE_CMD`, `CmdLoadBinFile`, `call_MI_ISP_API_CmdLoadBinFile` | parameter counts and record lengths from the tuning file are not checked |
| libmi_isp | `MI_ISP_API_CmdLoadCaliData` | errors are not reported and a failed allocation is used |
| libmi_isp | `MI_ISP_AWB_GetHWStats` | a failed call returns 0, and the SDK's struct is 8 bytes short of the 34568 the driver writes; `include/infinity6` adds the two block counts |
| libmi_isp | `MI_ISP_IQ_SetEffect`, `GetEffect` | 64 bytes, the size of the type, are sent where `mhal` takes only 88, so both calls always fail. The library now sends 88 from a buffer of its own and copies 64 from and to the caller |
| libmi_rgn | `MI_RGN_UpdateCanvas` | the region handle is not range checked |
| libmi_sensor | `MI_SNR_GetCurRes` | the result is written when the call failed |
| libmi_sys | `MI_SYS_Mmap`, `GetReg`, `GetFd`, `ChnInputPortGetBuf`, `ChnOutputPortGetBuf`, `GetChnOutputPortDepth`, `GetChnMMAConf` | uninitialised values are sent or returned, or results are used after a failed call |
| libmi_sys | `MI_SYS_SetChnMMAConf`, `ConfigPrivateMMAPool` | a long heap name overflows or is left unterminated |
| libmi_sys | `MI_SYS_Set_Vdec_UseVbPool_Flag` | the ioctl number says the kernel returns data; it takes it |
| libmi_sys | `read_yuv_file`, `write_yuv_file`, `is_in_yuv_file_end` | the chroma plane is read and written at full height, and the end of the file is not detected |
| libmi_sys | `_MI_PRINT_GetDebugLevel` | an uninitialised level is returned |
| libmi_venc | `MI_VENC_CreateChn`, `DestroyChn`, `StartRecvPic`, `GetStream` | the channel number is not range checked |
| libmi_venc | `MI_VENC_ReleaseStream` | the stream pointer is used before it is checked |
| libmi_venc | `MI_VENC_GetH264InterPred`, `GetH265InterPred` | the result is never copied to the caller |
| libmi_venc | `_MI_VENC_ParseNalu` | the length of the last NAL unit is left unset |
| libmi_vif | `MI_VIF_Query` | the ioctl number lacks the read direction, so no result comes back |
| libmi_vpe | `MI_VPE_GetChannelRegionLuma` | more than six regions overflow the request |
| libmi_vpe | `MI_VPE_Free_IspDataBuf` | one byte of the buffer's address is sent. Needs `mi_vpe.ko` from this repository: with SigmaStar's, sending the whole address leads into a use after free in the driver |
| libmi_rgn | `MI_RGN_Destroy`, `MI_RGN_DeInit` | the canvas stayed mapped, and a new region with the same handle got the old address |
