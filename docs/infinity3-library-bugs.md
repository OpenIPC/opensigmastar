# Infinity3: bugs found in SigmaStar's user-space libraries

Found while rebuilding the libraries of the 2017-11-29 SDK from source
(`userspace/infinity3`). The ones marked **Fixed** are corrected in our
libraries; the others behave as in SigmaStar's. "Worth fixing" lists what a normal
program can run into: crashes, writes outside a buffer, deadlocks and settings
that go to the wrong place. "Others" need a rare failure or a wrong argument, or
do little harm.

## Base, ISP, camera and OpenMAX libraries

### Worth fixing

| Library | Function | What happens |
|---------|----------|--------------|
| CamUtil | `SyncQueueGetItemCount` | **Fixed.** never gives the mutex back; the next call on the queue waits for ever |
| ISP, CamUtil, OMX_BELA, iqserver | threads | **Fixed.** use the default stack size, which is 128 KB with musl, too little for the picture tuning and the tuning server. Ours have at least 512 KB |
| CamUtil | `SyncQueueReadDone` | waits up to 1.5 s for an event when the queue was full, instead of signalling the writer |
| CamUtil | `cameraParseDebugInfo` | the copy into a value on the stack takes the length from the data |
| CamUtil | `WriteFileByMMAP` | the size check uses the value of a pointer and the file grows only once, so a larger write ends behind the mapping |
| CamUtil | `cfg_setfield` | writes one uninitialised byte for each backslash; frees only one of two buffers when an allocation fails |
| CamUtil | `cfg_getfieldstr` | `{x}` with one token keeps the closing bracket; the row and column limits are off by one |
| CamUtil | `isp_clock_ctl` | prints a file descriptor with `%s`: crash when `/dev/isp` is missing |
| CamUtil | `get_isp_cfg_path`, `filemgr_get_file_path_name` | **Fixed.** `ISP_CFG_PATH` is copied into 64 bytes without a limit, directory and file name are joined without one. Ours uses `/data/cfg` when the variable is longer than 63 characters |
| CamUtil | `unmz`, `unmzToMem` | **Fixed.** a tuning file that cannot be unpacked counts as unpacked: the camera gets settings from uninitialised memory |
| ISP_procfs | `checkProcfsDir` | `sprintf` into 32 bytes |
| ISP_procfs | update of the IQ block | the block is cleared with the size of the AWB block, 20 bytes |
| CamSensor | `camsensor_probe` | returns with the mutex held when memory runs out |
| CamSensor | IQ file name | crash when the name in the configuration has no dot |
| CamSensor | `LDC_TABLE_*` | the paths are stored only when they are empty: the test is inverted |
| CamSensor | `GetSensorCap` | copies 8 bytes from the wrong place: the length goes to the version and the version to the capability |
| ISP | `CBProxy`, idle callback | the thread of the idle callback is stored in the slot of the frame end callback, so the proxy calls the other callback (NULL: crash) and the thread of the frame end callback is lost |
| ISP | `GeneralISRCleanupHandler` | unregisters with the address of the callback's slot instead of the callback: nothing is ever unregistered |
| ISP | `pHal_AE_SetISPDigitalGain` | the limit is applied to the stored value, the hardware gets the unlimited one |
| ISP | `pHal_InitHandle` | writes through a NULL or -1 pointer when the mapping failed |
| ISP | second MLoad buffer | begins behind the end of the allocated memory |
| ISP | `RawProcessPath` | starts the write DMA where the read DMA is meant |
| ISP | `RegCallback` | keeps the callback and counts it although its thread was not created |
| ISP | `thpool_destroy` | frees the pool while its detached threads still use it |
| ISP_hal | `ISP_GetSenHsyncPol` | reads the polarity of VSYNC |
| ISP_hal | `ISP_SenDataPrecision` | ignores its argument, the result is always 2 |
| ISP_hal | `ISP_AF_GetStats` | copies from address 1 or 0: always crashes |
| ISP_hal | `ISP_SetCCMCfg` | writes through a NULL pointer without a device |
| ISP_hal | `ISP_HISTO_*`, `ISP_AWB_SetWin`, `ISP_AE_SetWin` | division by zero for small pictures |
| ISP_hal | `isp_i2c_release`, `isp_external_i2c_release` | read the handle after it was freed |
| ISP_hal | `isp_i2c_init` | crash when the second allocation fails; `isp_external_i2c_init` frees an uninitialised pointer when the first one fails |
| ISP_hal | `mstar_i2c_tx`, `mstar_i2c_array_tx` | return success after a time-out |
| ISP_hal | `WriteRegs_GEV2` | reads past `LastSrc[1]` for more than one column; an unknown bank uses an uninitialised pointer |
| ISP_hal | `mstar_i2c_array_rw2` | unlocks a mutex that it did not lock |
| OMX_BELA | `base_port_SendBufferFunction` | **Fixed.** returns with `flush_mutex` held when the port of a non-supplier is being flushed or disabled, or its queue is full: the next caller waits for ever |
| OMX_BELA | `base_port_AllocateTunnelDmemBuffer` | returns success when there is no DMA memory |
| OMX_BELA | `base_port_AllocateDmemBuffer` | pointers to freed headers stay in `pInternalBufferStorage` after a failure |
| OMX_BELA | `UpdateSendBufferTS`, `UpdateReturnBufferTS` | write to entry -1 when the time stamp is not found (only with `mstar.OMX.debug.ts` set), and outside the tables for ports 0 and 4 |
| OMX_BELA | `SetControlFramerate`, `FramerateNeedToSkip` | the number of boxes is not limited to 150: a high rate writes behind the array; `AddNewFrame` divides by it, also when it is 0 |
| OMX_BELA | `OMX_Procfs_CreateSubDeviceAndAttribute` | makes entries for four encoders of each kind, the shared structure has three: the fourth H.264 encoder shows and changes the first H.265 encoder's, the fourth H.265 encoder the camera's |
| OMX_BELA | `OMX_GOP_GetFBforPort` | waits for a buffer with the mutex held that `OMX_GOP_SetFBforPort` needs to give one back |
| OMX_BELA | `OMX_GOP_PanDisplay` | crashes while printing the message for a NULL buffer |
| OMX_BELA | `_OMX_Alloc_DMEM` | copies the name into 16 bytes without a limit |
| OMX_BELA | `_OMX_DirectMem_Init` | returns success when `/dev/msys` cannot be opened |
| OMX_BELA | `OMX_GetHandle` | leaks the component and its procfs slot when the constructor has no resources. **Fixed** for the H.264, H.265 and JPEG encoders, whose constructors free their own data |
| OMX_BELA | buffer management of a filter | returning kept buffers changes the wrong counter; the thread ends when a kept buffer cannot be queued |
| OMX_IJPE_ENC_HW | `create_baseline`, `create_app_n` | results ignored: a NULL pointer is written when memory runs out |
| OMX_IJPE_ENC_HW | encode | after a time-out it reads the result anyway; the output size is not initialised when the ioctl fails |
| OMX_IJPE_ENC_HW | state | a full output buffer leaves the encoder busy until it is disabled |
| OMX_IJPE_ENC_HW | packed 4:2:2 | with a DMA layout the size is taken from the chroma size |
| OMX_ASPL | `MessageHandler` | disabling all ports uses entry -1 of two arrays |
| OMX_ASPL | buffers | `pBufQueue` is NULL until the PCM format is set: crash; an input buffer is kept for ever when no output port is enabled |
| OMX_ALSA | sink and source `SetParameter` | the settings shared by all instances change before the values are checked |
| OMX_ALSA | port enable | the PCM device is opened again without closing it; it stays open when it is not ready |
| OMX_ALSA | volume | negative values are accepted |
| OMX_IJPE | `image_Constructor`, `video_Constructor` | **Fixed.** when the base constructor fails they call the destructor, which uses the private data that is already freed; after later failures the instance counter goes below zero and every new instance is refused |
| OMX_IJPE | `Quality2Scaling`, `EstimateJpegSize` | **Fixed.** division by zero for quality 0; the encoder takes only 1 to 100 now |
| OMX_IJPE | new sequence | a wrong port or a size that is too large returns success |
| OMX_VVHE, OMX_VMFE | `SetConfig`, `GetConfig` ROI | **Fixed.** the index is used before it is checked: reads behind the table |
| OMX_VVHE, OMX_VMFE | `SetParameter` port definition | the port number is not checked |
| OMX_VVHE, OMX_VMFE | rate control skipping | `DisableRCSkip` is always TRUE, so the code never runs |
| OMX_VVHE, OMX_VMFE | ROI after a size change | scaled with the old size, which can be 0 |
| OMX_VVHE, OMX_VMFE | `Destructor` | **Fixed.** after a failed start it closes descriptor 0 when the device was never opened, crashes when the ports were not allocated, and lowers a counter that was not raised |
| OMX_VVHE, OMX_VMFE | error messages | show the error of an earlier call, mostly "Success" |
| OMX_VVHE | output port | says AVC as its compression format |
| OMX_VSPL | `Constructor` | a failure keeps the instance and its number: after four failures there is no splitter any more |
| OMX_VSPL | callback | division by `nFmrateDen` without a check; a buffer that is not known reads behind the address table |
| OMX_VSPL | overlay | one state for all instances: stopping it in one ends it in all |
| OMX_VSPL | flush, return | crash when an empty buffer slot is met |
| OMX_VSPL | scaling | failed ioctls are only printed, the frame counts as done; the output buffer keeps its old length |
| OMX_ACODEC | decoder | the output pointer still shows the old buffer after it was enlarged: use after free with sample format conversion |
| OMX_ACODEC | decoder | without a decoded frame the previous one is used again |
| OMX_ACODEC | encoder | copies the packet size even when no packet came, and more than the 2 KB buffer takes; the size of the input buffer does not follow the input |
| OMX_ACODEC | `LibDeInit` | frees the input buffer depending on the present sample format, not the one it was allocated for |
| OMX_VSRC | procfs | five ports are cleared and shown, the shared structure has four: the fifth writes behind it |
| OMX_VSRC | `Constructor` | the one instance counts as used after some failures, so the camera cannot be opened again; memory and devices leak |
| OMX_VSRC | `SetConfig` palette | goes on into "invert colour" with whatever stands in that field |
| OMX_VSRC | `OMX_GOP_UpdateSCLConfig` | the second scaler's first line is the column of the crop window |
| OMX_VSRC | `SetConfig`, `GetConfig` | port numbers are not checked, for several indexes |
| OMX_VSRC | poll thread | uses the loop counter for the next port, so the ports between are skipped in this round |
| OMX_VSRC | enabling all ports | the second scaler gets the width as its height |
| OMX_VSRC | flush or disable of all ports | unlocks the last port once for each port instead of every port |
| OMX_VSRC | sensor resolution | writes 16 bits into the 32-bit frame rate |
| OMX_VSRC | `videosrc_do_activate_SCLDMA` | the device is looked up by port number instead of the port's device |
| OMX_VSRC | copy to a port | the last bytes of a line can go behind the picture's width |
| camera | `IspPollDeinit`, `cameraOpenEX` | **Fixed.** the epoll descriptor stays open: one more after each restart of the camera. A failed open keeps both descriptors and the list of events |
| CamAlgo | `cus_3a_algo_stop` | **Fixed.** crash when opening the camera fails before the algorithms were started: the list of commands does not exist yet, and after an earlier run the ISP handle is an old one |
| OMX_VSRC | enabling a port | **Fixed.** buffers that came before the port was ready are never looked at: when all of them did, the DMA never starts and the stream has no picture. Seen in QEMU |
| OMX_VSRC | poll thread | **Fixed.** waits without limit for a picture outside the running state. When the sensor gives none, closing the camera waits for ever |
| OMX_ALSA | port disable, sink and source | **Fixed.** closes the sound device before the port is flushed, while the buffer thread may still use it: use after free |
| camera | `libcamera_ReleaseDBGBuffer` | **Fixed.** `cameraOpenEX` frees the settings buffer, and destroys its lock, while the 3A thread uses them. musl can unmap the buffer at once: crash at the start, seen in QEMU. Ours clears the buffer and keeps it for the next start |
| OMX_BELA | `compMessageHandlerFunction` | **Fixed.** a new message thread names itself with the thread number its creator stores. With musl the thread can run before the number is stored: `pthread_setname_np` gets 0 and the program crashes. Seen once in QEMU while a camera with three channels started, with SigmaStar's libraries; ours now uses `pthread_self()` |
| camera | `cameraOpenEX` | **Fixed.** returns with the open/close mutex held when `camsensor_probe` or the ioctl 0x490d fails (the latter as success): the next open or close waits for ever; the sensor handle is used before its NULL check, the ISP handle without one |
| camera | `cameraSaveEX` | returns with the mutex held when the ISP is not open |
| camera | `PowerMgrWakeupProc` | unlocks a mutex it never locked |
| camera | `MS_CAM_GetSensorID` | leaves everything open when no sensor is found |
| camera | `cameraSaveISPRaw`, `cameraSaveSensorRaw` | results of `open` and `mmap` not checked; `cameraSaveISPRaw` leaves the picture mapped except for one source |
| camera | `MS_CAM_SetMotionStat` | the number of values is not checked: more than 25 are written past the ring buffer |
| camera | `filename_get_ext`, module paths | **Fixed.** `strcpy` into 16 bytes, paths into 64 bytes |
| camera | `SetIQParaInter`, `GetIQParaInter` | pass the address of the pointer instead of the pointer |
| camera | `SetAEWindowBlockNumber` | the index is not checked |
| camera | `get_version_info` | copies the memory of the pointer to the version text instead of the text, and as many bytes as the text has |
| camera, calibration | `GetGainLinearityTbl` | a 17th gain is written past the table and overwrites the count, which is then used as an index |
| camera, calibration | `remove_num` | goes from 0 to 0xffffffff: a print loop that does not end |
| camera, calibration | `GetISO100` | wrong values for LV or F number: returns with automatic exposure paused and calibration mode on; division by zero for a target of 0 |
| camera, calibration | `Set_ALSC_v2`, `CalculateSDC` | error returns leak picture buffers; the results of all `calloc` in `CalculateSDC` are unchecked |
| camera, calibration | `CalculateSDC` | exposure and gain are not restored |
| camera, calibration | `GetRawAdaptiveThreshold` | the search for white has no lower limit and leaves the table |
| camera, calibration | `TESTPIN` | parameters are copied into 16 x 32 bytes without a limit on number or length; end of input crashes it |

### Others

| Library | Function | What happens |
|---------|----------|--------------|
| all ISP libraries | `get_version_info` | copies the bytes of the pointer, not the string, and reads past it |
| at | `__write_to_log_init` | leaks the system log's descriptor when the main one cannot be opened |
| at | `android_log_format_free`, `android_openEventTagMap`, `android_closeEventTagMap` | **Fixed.** lose the tags of the filters, the descriptor and the table of the map |
| at | `createLogState` | **Fixed.** looks for a free place behind its table of 16 when all are in use (an error of Android's source) |
| CamUtil | `MutexAcquire` | always returns TRUE |
| CamUtil | `filemgr_*` | `filemgr_init` returns no value, `filemgr_del_file` never frees, `filemgr_set_file` uses the name as a format and does not end a long name (**Fixed**) |
| CamUtil | `cfg_open`, `uninit_gpio`, `IspIoctl`, `MsIoMapInit` | go on with a file that was not opened |
| CamUtil | `MsIoMapInit` | unlocks twice; counts a user although it failed. `MsIoMapGetRiuBase` does not check the bank |
| CamUtil | `getBufferData` | the index is rows * columns instead of the position |
| CamUtil | `ispcfg_flush` | a hexadecimal 8-bit array prints 32 bits behind its name; a 16-bit array takes its length from 32-bit words |
| ISP_procfs | `ms_proc_new_device` | does not check the name; the handle is not initialised when the device exists already |
| CamSensor | `cus_camsensor_probe` | goes on without a configuration |
| CamSensor | `DumpDBGBuffer` | prints a double with `%d` |
| ISP | `Set_csi_vc0_hs_mode` | combines with the old register value |
| ISP | `ISRAE` | the test for a repeated frame compares a value with itself |
| ISP | `Check3ATrigger` | divides by `RunLength` without a check |
| ISP | `isp_hal_release` | always returns success |
| ISP | `Set_SR_MCLK_FROM_SCL` | sends uninitialised timing for a speed it does not know |
| ISP | `RawProcess`, `ContRawProcess` | ignore the chip select |
| ISP | `CMDQUEUE` | only prints the commands |
| ISP | locks and threads | `MutexMLoadDone` is never destroyed, `thpool_init` leaks after a failure |
| ISP_hal | `ISP_GetIQEnable` | gives the first white balance gain's switch for the second |
| ISP_hal | `ISP_EIS_Config`, `ISP_AWB_SetWin`, `ISP_AWB_SourceSelection`, `ISP_AE_SetSubWinCfg`, `ISP_TESTPIN` | return no value |
| ISP_hal | `ISP_IQEnable`, `ISP_ClearAEAWBStats`, `ISP_BypassISP`, `ISP_Suspend`, `ISP_Resume` and others | empty |
| ISP_hal | `ISP_HISTO_GetWins` | returns the size less one |
| ISP_hal | `ISP_TESTPIN` | crash on an empty line; no limit for the number of options |
| ISP_hal | `isp_probe` | does not check the device; `isp_release` takes descriptor 0 as closed |
| ISP_hal | I2C | leaks 64 bytes in each `WriteI2C` and `ReadI2C`; the time-out is a fixed number of polls, minutes long |
| OMX_BELA | `OMX_GOP_GetFScreenInfo` | ignores its argument |
| OMX_BELA | `OMX_GOP_Init` | leaks after a failure |
| OMX_BELA | loader | uses results before checking them for NULL; `OMX_SetupTunnel` and `OMX_FreeHandle` leak a small structure |
| OMX_BELA | `OMX_Procfs_SetOmxComp` | compares only the beginning of the name |
| OMX_BELA | register file | a line of exactly the maximum length writes one byte too many (also in Bellagio) |
| OMX_BELA | `get_encoder_output` | large buffers can take memory ranges of another encoder |
| OMX_BELA | `SendCommand` | leaks the message for a bad port or command |
| OMX_IJPE_MEM_MGR | allocation | after a failure the header stays in the port's table; prints a pointer after freeing it |
| OMX_IJPE_ENC_HW | markers | lost or leaked after some failures |
| OMX_ASPL | input length | right only when the buffer's offset began at 0 |
| OMX_ASPL | instances | more than four are refused |
| OMX_ALSA | constructors | leak after a failure; the mixer and its controls are not checked |
| OMX_ALSA | source | the first 15 buffers are silenced; muting by the user uses the same counter |
| OMX_IJPE | FIFO | the message for a failed wait says "can't post semaphore" |
| OMX_IJPE | procfs | shows the address offset as offset and alignment too |
| OMX_IJPE | `SetConfig` frame rate | a wrong port still changes the settings and returns an error |
| OMX_VVHE, OMX_VMFE | several indexes | change the settings although the port is wrong and the call returns an error |
| OMX_VVHE, OMX_VMFE | frame rate | numerator and denominator above 32767 are refused |
| OMX_VVHE, OMX_VMFE | rate control limits | values out of range are replaced without a word; a minimum above the maximum returns success and skips the rest |
| OMX_VMFE | debug message | **Fixed.** reads four bytes before the end of an empty output buffer |
| OMX_VSPL | `SetParameter`, `GetParameter` | return success for a wrong header |
| OMX_VSPL | "image_shrink" name | the code that sets its ports up can never run |
| OMX_VSPL | `AllocateBuffer`, `AllocateTunnelBuffer` | leak after a failure |
| OMX_VSPL | performance log | the last port is never measured |
| OMX_ACODEC | constructors | leak after a failure and keep the instance counted |
| OMX_ACODEC | AMR-WB | is recognised and then refused |
| OMX_VSRC | `SetParameter` sensor mode, debug information size | a correct call returns "undefined" |
| OMX_VSRC | names with `_shrink` | match the plain names first, so their code can never run |
| OMX_VSRC | picture ports | only the first one gets its default size |
| OMX_VSRC | `omx_camera_get_stat` | asks for five values and always returns "undefined" at the third |
| OMX_VSRC | errors of the DMA ioctls | only the low half of the time stamp is cleared |
| OMX_VSRC | `create_timer` | the event structure is not initialised |
| OMX_VSRC | colour, memory type | results of the conversions are not checked |
| camera | `MS_CAM_ISP_SetExposureAttr` | an unknown scene value sets an undefined scene (ours: none) |
| camera | `SetWBAttrEx` | one value of the light level is not initialised |
| camera | statistics rings | frame numbers are cut to 8 bits |
| camera | `cameraSave*`, `cameraProcessRaw` | rotation and mirror of the area are not initialised (ours: 0) |
| camera | `IspProcfs_UpdatePerFrame` | the ioctl result is not checked, uninitialised values go to `/proc` |
| camera | `AlgoMgr_GetAEWin`, `GetAE_WDRRatio` | result not initialised, or not returned |
| camera | `cameraSyncMode` | always returns 6 |
| camera | clock message | prints the index of the ISP clock as MHz |
| camera, calibration | many functions of type int | have no return value (ours: 0) |
| camera, calibration | `pCalib_SetIQMode` | only reads the state of the IQ blocks |
| camera, calibration | `GetMinSaturationGain`, `AwbWhitePointWindow` | messages name the wrong colour |
| camera, calibration | `CalculateSDC` | uses the "done" flag of the gain calibration; the averaged sum has 16 bits; the check prints SUCCESS after a mismatch too |
| camera, calibration | first and last row of the raw to RGB conversion | copy-paste errors in the neighbours; a picture of one line never ends |
| camera, calibration | FPN table, ALSC gain table | index can leave the table for odd input |
| camera, calibration | interval tables | without a final 0 the 17th entry is read |
| camera, calibration | `ShutterLinearity` | the curve is not initialised after 64 points |
| camera, calibration | `LoadRaw` | reads a fixed length of 0x2ee000 bytes |
| camera, calibration | debug properties | all read the same name, `iq.debug.r0` |
| camera, calibration | OBC in the IQ API | values are updated only while the API is off |
| camera, calibration | bracketing test | leaves automatic exposure in fast mode with a compensation |
| camera, calibration | text files of the mixer table | get the name of the last saved raw picture and overwrite it, or an undefined name |

## libCamAlgo: picture tuning

### Worth fixing

| Library | Function | What happens |
|---------|----------|--------------|
| CamAlgo | `set_cfgdata` | **Fixed.** builds the item in 8192 bytes on the stack; the gamma sets (GAMA_C2A_ISP, GAMA_C2A_SC) and ALSC need more, so reading the settings back from the hardware (`pIQ_ParamGetSwitch`) overwrites the stack and crashes |
| CamAlgo | `IQ_Set_ALSC_CFG` | **Fixed.** gives 100 KB of data by value to two empty functions. Opening the camera and the first picture then need more than 150 KB of stack, and a thread of musl has 128 KB: crash |
| CamAlgo | `set_cfgdata` | the rows of 16 and 32 bit tables are written with gaps (the row length is multiplied by the element size twice), so only the first of the 16 gain steps ends up at its place |
| CamAlgo | `iq_handle_init` | **Fixed.** returns with the mutex held when a callback cannot be registered or memory runs out; the next open or close waits for ever |
| CamAlgo | `PrintWDR_table_log` | **Fixed.** writes one byte behind its text buffer |
| CamAlgo | `pIQ_SetParamToCfg` | leaves out RGBIR and MCNR and swaps HDR16to12 and DECOMP, so every block after ANTICT is stored in the row of another one and `pIQ_GetParamFromCfg` reads back a different assignment |
| CamAlgo | `pIQ_GetParamFromCfg` | never sets the entry of MXNR |
| CamAlgo | `iq_auto_sync` | while the WDR curve is not stable all motion dependent registers are written in every frame |
| CamAlgo | `IQ_API20_SET_GAMA_C2A_SC` | the red and blue curves of the application are ignored, green is used for all three; without a curve of the application the red table of the IQ file is used for all three |
| CamAlgo | `IQ_API20_SET_OBC` | the gain of the second green channel is calculated from the first one |
| CamAlgo | `IQ_API20_SET_HSV` | in manual mode without a CCM setting hue, saturation and the SAT strength are ignored; in automatic mode all 16 gain steps get the SAT value of the current one |
| CamAlgo | `IQ_API20_SET_HSV2` | all 16 gain steps get the `GlobalSat` of the current one |
| CamAlgo | `IQ_API20_SET_CCM`, `IQ_API20_SET_CCM2` | each set gets only one of the 16 temperature thresholds, and `pIQ_IQParaInit_API20` reads all of them from the first set |
| CamAlgo | `IQ_API20_SET_YCUVM10` | bypass switches the block on |
| CamAlgo | `IQ_API20_SET_TwoDPK` | in manual mode the band switches and the luma settings are not written |
| CamAlgo | `IQ_Get_IHC_CFG` | the ICC part is written over the IHC part instead of the second structure |
| CamAlgo | `PAR_MAPHAL_FCC` | writes the distance for Cb twice and the one for Cr never, and takes only the first of 17 points |
| CamAlgo | `IQ_Set_LSC_CFG` | temperature and block number are swapped in the call that interpolates |
| CamAlgo | `IQ_CCMSaturctionCalc` | the second matrix product is written into its own source |
| CamAlgo | `IQ_DOINTER_ICC` | the 16 bit case falls through into the next one |
| CamAlgo | `IQ_DOINTER_LCE` | never looks at its interpolation switches |
| CamAlgo | `DRC_Calc_MixCurve` | the end points go into the curve of the local WDR instead of the result |
| CamAlgo | `get_version_info` | copies the pointer to the text and what lies behind it, not the text |

### Others

| Library | Function | What happens |
|---------|----------|--------------|
| CamAlgo | `LowPassDLCCurve` | **Fixed.** reads one element behind the curve; made for 16 points, the result is not used |
| CamAlgo | `msDlcHandler_*`, average | **Fixed.** division by zero for an empty part of the histogram (the hardware gives 0, so do we) |
| CamAlgo | `IQ_API20_SET_OBC` | **Fixed.** division by zero for the offset 0xfff (gives 0) |
| CamAlgo | `pIQ_IQParaInit_API20` | **Fixed.** copies 16 WDR_LOC sets from a single one and reads far behind it; put right by the loop after it |
| CamAlgo | `pIQ_IQParaInit_API20` | the NR3D tables differ from those of `IQ_API20_SET_MCNR`, so strengths that were set are not found again; when nothing is found the value of the gain step before is used; the CR threshold is not converted back |
| CamAlgo | `pIQ_ISOIndexGet` | reads one row behind the IR table when the IR value is above all 16 thresholds, and with a forced index above 16 |
| CamAlgo | `IQ_ALSC_Index_Check` | has no return value; ours returns 0 |
| CamAlgo | `IQ_Get_LSC_CFG`, `IQ_Get_ALSC_CFG` | loop over 16 steps of 3 temperatures and read behind the sets |
| CamAlgo | `IQ_Get_LookUp` | takes the ALSC set by temperature, the others by block number |
| CamAlgo | `IQ_Set_FPN_CFG` | a part of a table is not initialised |
| CamAlgo | `IQ_UVCMSaturctionCalc` | uses only the first of its values |
| CamAlgo | `pIQ_SetApiMode` | **Fixed.** the message has one argument less than its format |
| CamAlgo | `pIQ_LogOutParamInIQHandle` | DPC, BDNR and DM are compared and never printed; the results of `memcmp` are added up and may cancel out; the marks stay set when nothing has changed |
| CamAlgo | `IQ_API20_SET_BDNR`, `IQ_API20_SET_HDR16to12` | the debug output compares with the number of DPC |
| CamAlgo | `IQ_API20_SET_FPN` | the debug output is switched on by the number of BSNR |
| CamAlgo | `GetLeftRightMinSlop` | endless loop for the separation 255, which no caller passes; the result is not used |
| CamAlgo | `msDlcHandler_EnhanceContrast` | sets only 16 of 64 points, one place too early, when the average is 0 or 255 |
| CamAlgo | `DRC_GetHistContrastResult` | `calloc` is not checked |
| CamAlgo | DRC curve output | the index in the message is off by one |
| CamAlgo | `ExtendData` | uses the width for the number of rows |
| CamAlgo | `pAE_CalLumY` | neighbouring windows overlap |
| CamAlgo | `TableSmooth` | works in place, so the result of one point goes into the next; the 16 bit sum may wrap |
| CamAlgo | `NLM_RegionGain_Autodownload` | bytes 3 to 15 of the last entry are not cleared |

## libCamAlgo: exposure, white balance and focus

### Worth fixing
| Library | Function | What happens |
|---|---|---|
| libCamAlgo | AF_FillFValue | **Fixed.** The average focus value was always 0, so automatic focus could not work. |
| libCamAlgo | AF_FindPolyMax | **Fixed.** The peak between the samples was never calculated: it wanted a positive determinant, which is always negative here, and tested for the wrong sign of the curve. |
| libCamAlgo | _AF_KeepInRange | **Fixed.** The position has no sign: a step below 0 sent the lens to the far end, again and again. |
| libCamAlgo | AF_QuitelyMoveToTarget | **Fixed.** Could stop beyond the target, and in continuous mode stored the values of the way under the old position. |
| libCamAlgo | AF_CheckClimbStatus, AF_PassMinMaxThd, do_C_AF | **Fixed.** Limits overflowed 32 bits with large focus values. |
| libCamAlgo | do_C_AF | When the sharpness changes by 12 to 20 %, only a narrow range is searched; the focus can stay beside the new peak. |
| libCamAlgo | af_handle_init | **Fixed.** Returned with the mutex still locked when the handle existed already or there was no memory; the next call waited for ever. |
| libCamAlgo | AF_FillFValue | **Fixed.** Wrote history entry [motor position] without a check; the history has 1024 entries, motor positions above that overwrote the focus state. |
| libCamAlgo | AF_GetCoeff | **Fixed.** Read the history before its start or after its end for positions above 1023. |
| libCamAlgo | pVIP_IQ_HIST_Cfg | **Fixed.** Printed a line number with %s: crash when the address ioctl fails. |
| libCamAlgo | pSYS_IQ_Get_SensorTemp | **Fixed.** Printed a device number with %s: crash when the system device is not open. |
| libCamAlgo | pVIP_IQ_LDC_Cfg | Ignores the file names of the caller; leaks the mappings on one error path; a second call unmaps with a length that was never set; the LDC type is never set. |
| libCamAlgo | pVIP_IQ_LDC_TblReadFile | The result of fread is not checked and the file may be larger than the buffer. |
| libCamAlgo | pVIP_IQ_IBC_Cfg | The two chroma weight limits (u8weightcminlimit, u8weightcmaxlimit) are not passed on. |
| libCamAlgo | pVIP_IQ_YEE_Cfg | Divides by the scaler width and height less one: a size of 0 or 1 is a division by zero (gives 0 on this CPU). |
| libCamAlgo | xioctl | When the queue of 128 settings is full a setting is dropped without a message. The queue keeps pointers to static buffers that the next call overwrites. |
| libCamAlgo | pAE_SetNthWin | **Fixed.** 32 edges are stored for each direction. With 32 or more blocks the edges of one direction overwrite the other's and the weighted brightness; the next frame reads far outside of the statistics and crashes. |
| libCamAlgo | pAE_SetNthWin | **Fixed.** The block width is rounded up at times, so the last block can begin behind the window (for example 28 blocks over the default window, a size the tuning file may set). Its width becomes negative and pAE_CalLumY crashes. For the height the block count is only wrong. |
| libCamAlgo | ae_handle_init | **Fixed.** The second open and the three error returns leave the open/close mutex locked: the next open or close waits for ever. |
| libCamAlgo | ae_handle_release | **Fixed.** Every close destroys the "calculation done" mutex and condition, also while others still use the handle. |
| libCamAlgo | pAE_CalSmoothExpo | **Fixed.** A convergence ratio above 1024 or the infrared limit gives a luminance above 511, the end of the logarithm table: random exposure or a crash. |
| libCamAlgo | pAE_SetPlainExpTbl | **Fixed.** More than 16 points overrun the handle, a table without points is taken over and the point before the first is used, and the pointer is read before the NULL check. |
| libCamAlgo | pAE_SetPlainExpTbl, pAE_SetMinMaxShutterUS | **Fixed.** With 16 points and a floating frame rate a 17th is written behind a table on the stack. The copy in the handle still puts it into MaxBV, as in SigmaStar's. |
| libCamAlgo | pAE_ApplyGainShutterVE | **Fixed.** The debug switch test 100, and numbers without a test, write gains and shutter that were never set. |
| libCamAlgo | pAE_StateMachine | **Fixed.** The search for the highest histogram bin never ends when all histograms are empty. |
| libCamAlgo | UNInterp | **Fixed.** The number of points comes from the tuning file unchecked; above 8 it read behind the table, up to a crash (the 7 crashes of 53 fuzz runs). |
| libCamAlgo | pAE_GetParamFromCfg | **Fixed.** When the tuning file has no exposure table, a table of random stack contents was handed on. |
| libCamAlgo | pAE_CalApexSV2 | **Fixed.** In ISO priority the change of the aperture was added to the shutter, so the exposure changed by up to one stop. The later chips have the same bug. |
| libCamAlgo | pAE_GetToneBalanceTarget | The point count of the target table is used for the percent table of the bright tone. |
| libCamAlgo | pAE_GetSceneTarget | Turning on backlight or center overexposure handling only turns the tone balance off; their own targets are not used. |
| libCamAlgo | pAE_SetMinMaxAperture | The largest aperture of the caller is ignored. |
| libCamAlgo | awb_handle_init | **Fixed.** When the callback cannot be registered it returned with the open/close mutex locked: the next open or close waits for ever. The result of the allocation was not checked. |
| libCamAlgo | pAWB_SetCtWeight, pAWB_GetCtWeight | **Fixed.** For a colour temperature below the last entry of the curve row 10 of the 10 rows was used: Set wrote behind the weight table. The last row is used now. |
| libCamAlgo | pAWB_SaveStatisToFile | **Fixed.** An empty file name wrote one byte before the string. (The last character is always cut as a line end, so a name followed by another parameter loses its last letter; kept.) |
| libCamAlgo | pAWB_TESTPIN | **Fixed.** Looped for ever at the end of the input; an empty line, long words and more than 16 words used NULL or wrote outside of the parameter table; "set user awb attr" set everything except the speed from random stack contents. |
| libCamAlgo | pAWB_GetWpWeight, pAWB_SetWpWeight | **Fixed.** The error message printed the function name with %d; Get said "Set". |
| libCamAlgo | pAWB_Process (user light gain) | The blue gain takes green from the user light with the number of the first normal light instead of the chosen user light: a wrong blue gain, read outside of the table, when a customer white area is in use. |
| libCamAlgo | pAWB_SetCalibGlobalAttr | The shift from the given gains was never calculated, so the global calibration has no effect. **Fixed, but off by default** (property `awb.calib.global`, see [infinity3.md](infinity3.md)). |
| libCamAlgo | pAWB_SetLightAreaScale | Scales areas that are scaled already, so each call widens them again; it can also not be set back. |
| libCamAlgo | pAWB_SetCtHighLow | Outside of the colour temperature curve the limits become 800 and 0 (no limit). |
| libCamAlgo | awb_handle_init | A second open replaces the handle of the first and leaks it. |

### Others
| Library | Function | What happens |
|---|---|---|
| libCamAlgo | pAF_SetWinCfg | Copies the auto, landscape, portrait and sunset sizes; the mode, the weights and the night size are ignored. |
| libCamAlgo | pAF_GetState, pAF_ChangeAE, pAF_ChangeMotor, pAF_GetFValue, pAF_GetWin, pAF_SetWin, af_handle_release | Do nothing. |
| libCamAlgo | pAF_InitHandle | The three window tables are used without a check of the allocation. |
| libCamAlgo | AF_PassMinMaxThd | Prints and compares with a limit that is not set for unknown states, and divides by the largest value, which is 0 as the average is (gives 0 on this CPU). |
| libCamAlgo | do_S_AF | State S_AF_CLIMB_P2 is never entered. |
| libCamAlgo | pAF_TESTPIN | "range" also runs "enable" (missing break); an unknown word repeats the last command. |
| libCamAlgo | cus_*_handle_init, ProcAE | Results of IspSysMalloc are not checked. |
| libCamAlgo | ProcAE, ProcAWB, ProcAF | The Size fields of the structures for the customer algorithm are never set. |
| libCamAlgo | cus_ae_handle_init | The sensor name is copied into 32 bytes without a limit. |
| libCamAlgo | _AWB_SetAllGain | Reports a gain that is out of range but sets it. |
| libCamAlgo | drv_scl.c | DrvSclSrcLineCntGet, DrvJpdtoIcpFirstRowError and DrvJpdToIcpValidGet have no return statement; most functions are empty. |
| libCamAlgo | pVIP_IQ_HIST_Get | Has no return value; the result of the histogram ioctl is not checked. |
| libCamAlgo | pVIP_IQ_Open_Device | Returns 0 for an unknown device. |
| libCamAlgo | pVIP_IQ_WriteVIPRegs | A register type outside the list would loop for ever. |
| libCamAlgo | IQ_APIPrint_BDNR | Prints only the diagonal of the noise tables, eight gains of the luma table, and no closing brace. |
| libCamAlgo | IQ_APIPrint_GMA_EFT | The automatic part prints the manual curve. |
| libCamAlgo | IQ_APIPrint_GMA, _GMA_EFT, _YUVGMA | Divide by the table scale without a check for 0 (gives 0 on this CPU). |
| libCamAlgo | IQ_Print_IQINFO | Leaves out one gain step. |
| libCamAlgo | IQ_Print_IHCICC_ALL | Chooses between 8 and 16 bit values by the wrong type. |
| libCamAlgo | IQ_Print_IPInfo | No name for ACLUT and unknown numbers. |
| libCamAlgo | IQ_APIPrint_COLORTRANS | Prints no automatic values. |
| libCamAlgo | IQ_Print_HalShift, IQ_PPShow_1, _2, _3 | No return statement. |
| libCamAlgo | pAE_StateMachine | The first frame stores APEX values in u4PrevSensorGain and u4PrevSensorUSec, which hold a gain and a time. |
| libCamAlgo | pAE_CheckLongShutter | The debug log prints the values for up and down swapped. |
| libCamAlgo | pAE_CalHistogram | A bin that ends exactly at the skipped share is counted, not skipped. |
| libCamAlgo | pAE_SetPlainExpTbl | Changes the table of the caller. |
| libCamAlgo | pAE_ConvExpoTbl | **Fixed.** Read the table before its NULL check. |
| libCamAlgo | pAE_DoCDF, pAE_CalIRAvgIRTopIRIdx, pAE_CalPcentOfEVX | No return statement. |
| libCamAlgo | pAE_CalPcentOfEVX, pAE_FindWDRDarkTonePeak, pAE_GetWDRDarkToneHistStd | Never called. |
| libCamAlgo | pAE_ShowLUT, pAE_TESTPIN | Do nothing. |
| libCamAlgo | pAE_ProcessCMD, pAE_ChangeSensor, pAE_CALLBACK, pAE_CalLumY, object windows | These pointers of the handle are never set. |
| libCamAlgo | pAWB_isConverged | The lower limit wraps around for a gain smaller than the threshold: never stable. |
| libCamAlgo | pAWB_Process | Without a second light the weight behind the light table is read (it is the count of a special colour); the second set of brightness weights is read but not used. |
| libCamAlgo | pAWB_SetCtLimit, pAWB_Process | The error log prints the low red limit twice; "HBg%d" lacks the "=". |
| libCamAlgo | pAWB_GetPreferBRatio, pAWB_SetPreferBRatio | The error log says "Prefer R". |
| libCamAlgo | pAWB_StateMachineCB (preset gains) | Horizon and incandescent are logged as tungsten. |
| libCamAlgo | pAWB_GetCTStatistics | The width is limited to 64: with a horizontal step of 1 only the left half is returned. |
| libCamAlgo | pAWB_TESTPIN | "save param to cfg file" does nothing; "test light weight", "test global calibration" and "test area scale" overwrite the settings. |
| libCamAlgo | pAWB_SetWin_Test, pAWB_SetDebugInfoByItem | No return statement (0 now). |
| libCamAlgo | pAWB_SetCalibrationData, pAWB_GetDebugInfo, pAWB_StateMachine | Do nothing. |

## libOMX_AVQE_A

### Worth fixing

| Part | Function | What happens |
|------|----------|--------------|
| Component | `SrcProcess` | **Fixed.** `UpdateIntOutBuf` stores the write position of the ring buffer without the wrap; when the played sound has another sampling rate than the recording, the resampled sound is then written behind the 32000-byte buffer (heap damage, crash seen in a run) |
| Component | `SetParameter`, AEC reference format | **Fixed.** crash when the /proc entry could not be created and both sampling rates are the same |
| Component | `InitMmapedProcDeviceData`, `SetConfig` equalizer | **Fixed.** each value goes through `char tmp[5]` and `strcat` into a field of 1054 bytes: values from 1000 on overflow the first, more than three digits on average the second. Values that do not fit are now left out of the /proc text |
| Component | `SyncPos`, `UpdateIntOutBuf` | count with 16 kHz: at 8 kHz the played sound is shifted by the wrong amount after a gap |
| Component | `SetConfig` noise reduction, gain control | the switch takes effect before the level is checked: a refused call still switches it on or off |
| APC | `IaaApc_GetSpeechProb` | returns the probability 0.01 to 0.999 as `int`, so always 0; voice detection mode 3 never reports speech |
| APC | `IaaApc_Run`, voice detection by spectrum | the frame count of the noise estimate starts at 0: division by zero, the noise becomes infinite or not a number and stays so |
| APC | `IaaApc_Run`, voice detection modes 1 to 3 | the samples are not processed at all: no noise reduction or equalizer |
| APC | `IaaApc_Run`, voice detection by level | reads 512 samples: beyond the end of a mono frame |
| APC | `IaaApc_SetNrCostDownLevel` | **Fixed.** a negative level gives more than 257 bins: writes behind the arrays |
| APC | `IaaApc_SetNrSmoothLevel` | **Fixed.** a level above 128 reads outside the gain array; now taken as 128 |
| APC, AGC | set target level | **Fixed.** outside of -80 to 0 dB the table is searched without end; now limited to that range |
| WNR | `IaaWnr_*` before `IaaWnr_Init` | **Fixed.** crash; now -1 |
| SRC | `IaaSrc_Init` | **Fixed.** an unsupported pair of sampling rates clears a huge range and crashes; now NULL |
| SRC | `IaaSrc_Run` | the result is not limited to 16 bits: loud sound wraps around |

### Others

| Part | Function | What happens |
|------|----------|--------------|
| Component | `Constructor` | **Fixed.** a path of exactly 35 characters in `AVQE_DBG_PATH` is written one byte behind the array |
| Component | `BufferMgmtCallback` | **Fixed.** with `mstar.omx.avqe.dbg.enable` set, crash when a dump file could not be opened |
| Component | `SetParameter`, AEC reference format | **Fixed.** the result of the second `malloc` is not checked |
| Component | `SetParameter`, AEC reference format | a refused sampling rate has already changed the parameters of the resampler |
| Component | `SrcProcess` | at the end of the ring buffer the length of the second copy comes from the rounded frame size, not from what the resampler returned: up to 513 bytes of old stack contents go into the free part, or the last byte is missing |
| Component | `BufferMgmtCallback` | the answers of the tunnelled component are used without checking the result |
| APC | `IaaApc_Init` | **Fixed.** other channel counts than 1 and 2 work outside the arrays; now -1 |
| APC | `IaaApc_SetVadThreshold` | ignores its argument, only clears the history |
| APC | `IaaApc_SetNrMode` | a wrong mode is reported, but stored, and the result is 0 |
| APC | voice detection by level | takes the samples as mono with two channels too |
| APC | noise suppression | the slope of the prior is chosen by comparing the threshold with the previous indicator instead of the feature (also in the libraries of later chips); gains above the "cost down" bin stay as they were |
| AGC | `IaaAgc_Init` | **Fixed.** other channel counts than 1 to 4 overflow the buffers; now -1 |
| AGC | `IaaAgc_SetInputLenInMs` | **Fixed.** 0 or more than 16 leads to a division by zero; now ignored |
| AGC | `IaaAgc_Run` | with 3 and 4 channels only the first two are changed, and the level is measured with the wrong distance between the samples |
| AGC | table of levels | below -35 dB the values are not rounded correctly |
| SRC | `IaaSrc_Run` | **Fixed.** frames of more than 1032 samples overflow the working buffer; now -1 |
| SRC | `IaaSrc_Run` | limits the caller's input to +-27000 in place |
| SRC | `IaaSrc_GetBufferSize` | returns 0xffffe1a0 for an unknown mode |
| WNR | `IaaWnr_Run` | other frame sizes than 256: wrong place in the overlap; the gain of the equalizer loses its fraction; the highest bin of the high pass is taken from the filter's coefficients |
| WNR | chip check | always passes |
| AEC | `IaaAec_Init` | `point_number` is ignored, always 256 |
| AEC | `IaaAec_Reset` | **Fixed.** a failed allocation is not reported |
| AEC | key functions | print characters that are not printable; `IaaAec_VerifyKey` leaves the decoded text in a static buffer |
| AEC | sorting in the suppression | the scan stops at index 23 |
| All | /proc/mstar entry | results of the calls that add the attributes are ignored |

## libMTE_LINUX

MVE = vision engine (`MI_MVE_*`), MD = motion detection, OD = tamper detection.

### Worth fixing

| Library | Function | What happens |
|---------|----------|--------------|
| MTE | the library | **Fixed.** uses `exp`, `log`, `sqrt`, `ceilf` and others but does not name libm as needed: it loads only in a program that links libm itself |
| MVE | `MI_MVE_Otsu` | the threshold is 0 for every picture without a black pixel |
| MVE | `MI_MVE_LKOpticalFlow` | from the second call on `pstSrcPre` is not used: the previous current picture is taken instead |
| MVE | `MI_MVE_LKOpticalFlow` | **Fixed.** the tracker's state is global for all handles, and the last picture lies in the shared work buffer: any other call between two flow calls destroys it, a grown buffer leaves pointers to freed memory |
| MVE | `MI_MVE_LK_Optical_Flow_SelectGoodFeatures` | **Fixed.** a context and a list are lost with every call |
| MVE | `MI_MVE_LK_Optical_Flow_SelectGoodFeatures`, `MI_MVE_LKOpticalFlow` | **Fixed.** lists and the feature map have the size of the first call of the process: more points or a larger picture later write outside the heap block |
| MVE | `MI_MVE_LKOpticalFlow` | **Fixed.** another pyramid level or picture size than before ends the program with `exit(1)`, reads outside, or gives wrong coordinates |
| MVE | `MI_MVE_LKOpticalFlow` | the limit for the smallest eigenvalue has no effect: `(int)(value / 255.0f)` is 0 or 1 |
| MVE | `MI_MVE_ANN_MLP_LoadModel` | always answers with an error although the model is loaded: the block count of `fread` is compared with the size in bytes |
| MVE | `MI_MVE_ANN_MLP_LoadModel` | **Fixed.** crash when the file does not exist; the file stays open after an error |
| MVE | `MI_MVE_ANN_MLP_Predict` | **Fixed.** a layer count above 8, or a layer wider than `u16MaxCount`, reads and writes outside |
| MVE | `MI_MVE_GMM` | **Fixed.** the state is global for all handles, and the addresses of the first frame are used for ever |
| MVE | `MI_MVE_GMM` | **Fixed.** the size of the model memory is not checked; an RGB source with a gray background writes outside; the buffer of sort keys is too small |
| MVE | `MI_MVE_GMM` | changed settings are ignored until the size or the type of the picture changes; the largest and smallest variance are swapped in the structure of the caller; the model memory is not cleared |
| MVE | `MI_MVE_LineFilterHor`, `MI_MVE_LineFilterVer` | **Fixed.** arrays on the stack overflow for pictures wider than about 1918 or higher than about 1198 |
| MVE | `MI_MVE_CCL` | **Fixed.** endless loop with `u16Step` 0 and more than 255 regions |
| MVE | `MI_MVE_CannyHysEdge` | **Fixed.** the check of the stack compares bytes with entries: writes outside |
| MVE | `MI_MVE_CannyHysEdge` | the result is one line too low |
| MVE | `MI_MVE_Integ`, `MI_MVE_CSC` | **Fixed.** the work buffer has the size given to `MI_MVE_Init`, not that of the picture: a larger picture writes outside |
| MVE | `MI_MVE_FilterAndCSC` | **Fixed.** the work buffer is too small for packed pictures |
| MVE | `MI_MVE_FilterAndCSC` | the plain C version ignores a failure of the filter and converts what is in the buffer; a packed RGB source is filtered as if its width was in bytes, the rest is uninitialised (ours: 0) |
| MVE | `MI_MVE_Filter` | the plain C version writes old memory as chroma when the source has one plane and the result is YUV (ours refuses) |
| MVE | `MI_MVE_SAD` | **Fixed.** blocks of 4x4 with a picture 4 pixels wide: wrong sums and a write in front of the line; the size of the second result is taken from the first; crash without the second result |
| MVE | several NEON functions | **Fixed.** pictures narrower than a vector are read, and some written, in front of the line; tiny pictures give an access outside when the border is made |
| MVE | `MI_MVE_Uninit` | **Fixed.** frees uninitialised pointers when the tracker was never used; crashes when the entry under `/proc/mstar` could not be mapped |
| MVE | `MI_MVE_Init` | **Fixed.** file descriptors stay open after a failure |
| MVE | `MI_MVE_AllocateImage`, `MI_MVE_AllocateBuffer` | **Fixed.** the result of `mmap` is not checked; crash without a name |
| MVE | `MI_MVE_AllocateImage`, `MI_MVE_AllocateBuffer` | the same name twice gives the same memory twice, and freeing one breaks the other. The tamper detection uses fixed names, so two of its handles share their pictures |
| MVE | all functions with hardware | after a timeout the handle stays busy for ever |
| MVE | `MI_MVE_EqualizeHist`, `Otsu`, `NormGrad`, `CCL`, `LineFilterHor`, `CannyHysEdge`, `GMM`, `LBP`, `Sobel`, `CSC` | the line strides are ignored in part or in whole |
| MVE | `MVE_CCBLOB_S` | the SDK's header has a member `testlabel` that the library does not know: a program built with it reads all regions from the wrong place. Our header has no such member |
| MD | `MI_MD_SetDetectWindow` | **Fixed.** a second call takes new memory behind the old and fails when there is none left; the next `MI_MD_Run` then crashes. Ours starts again at the beginning |
| MD | `MI_MD_SetDetectWindow`, `MI_MD_SetRegionInfo` | **Fixed.** a window that ends outside the picture is accepted and read (ours: error) |
| MD | `MI_MD_SetRegionInfo` | **Fixed.** the default settings of all regions but the first come from uninitialised memory: without `MI_MD_SetWindowParamsIn` nothing is detected there |
| MD | `MI_MD_SetRegionInfo` | answers 0 even when the regions could not be set up |
| MD | `MI_MD_SetRegionInfo` | **Fixed.** the memory of the regions is never freed; crash without a handle |
| MD | `MI_MD_ComputeImageSAD` | **Fixed.** always uses the picture of the first call; later pictures are ignored |
| MD | `MI_MD_ComputeImageSAD` | **Fixed.** the handle of the vision engine is never freed; its pictures keep the size of the first window |
| MD | `MI_MD_Init` | **Fixed.** after a failure the freed handle is kept: every later call says "Can not be initialized twice" |
| MD | `MI_MD_Uninit` | **Fixed.** the window stays valid: `MI_MD_Run` after a new `MI_MD_Init` uses freed memory |
| MD | `MI_MD_Run` | with cells of a width that is a multiple of 8 another version of the model runs, with other results |
| OD | `MI_OD_Run` | with one window (`OD_WINDOW_1X1`) learning starts again with every picture (2/3 of 1 is 0), so there is never a stable background |
| OD | `MI_OD_Run` | **Fixed.** the counter has 7 bits: with a duration of 64 to 127 the alarm goes off and on while the camera stays covered, above 127 there is never an alarm |
| OD | `MI_OD_SetAttr` | **Fixed.** takes a learning period of 0 (or a multiple of 65536) and then never learns a background. Ours: `MI_OD_RET_INVALID_PARAMETER` outside 1 to 65535 |
| OD | all | **Fixed.** the state is global: every call works on the handle that was made last |
| OD | `MI_OD_Init` | **Fixed.** ends the program when the window setting is wrong or the vision engine cannot be opened |
| OD | `MI_OD_Init` | **Fixed.** the vision engine stays open after a failure |

### Others

| Library | Function | What happens |
|---------|----------|--------------|
| MVE | `MI_MVE_Init` | a file descriptor 0 counts as a failure; when the entry under `/proc/mstar` cannot be made, it goes on |
| MVE | `MI_MVE_Init` | when the chip is not known all calls say "MVE handle is NULL" |
| MVE | `MI_MVE_AllocateImage` | failures of all planes but the last are ignored for physical memory |
| MVE | driver errors | an unknown error of the driver is printed as `(null)` |
| MVE | most functions | pointers are not checked; some failures are not recorded in `/proc` |
| MVE | YUV 4:2:2 | the border uses `(h - 1) * width` for the chroma |
| MVE | `MI_MVE_Sobel` | the plain C version ignores the stride of the source and uses that of the horizontal result for the vertical one |
| MVE | `MI_MVE_LBP` | a wrong mode records another code than it returns |
| MVE | `MI_MVE_16BitTo8Bit` | the factor is truncated; a denominator of 0 is not refused |
| MVE | `MI_MVE_Thresh_U16`, `MI_MVE_Thresh_S16` | "original" values keep the high byte in one and the low byte in the other |
| MVE | `MI_MVE_Acc` | the result goes to the source |
| MVE | `MI_MVE_Add` | only the high bytes of the weights are used in NEON |
| MVE | `MI_MVE_Filter` | NEON or plain C is chosen by the sum of the mask, NEON refuses by the sum of the positive values |
| MVE | `MI_MVE_CSC` | the stride of the first plane is used for all; the order of the chroma is not that of the names |
| MVE | `MI_MVE_EqualizeHist` | **Fixed.** 0/0 for a picture with a single level (ours: 0) |
| MVE | `MI_MVE_NormGrad` | needs both pictures even when only one is asked for |
| MVE | `MI_MVE_NoiseRemoveHor`, `MI_MVE_NoiseRemoveVer` | pixels of value 1 become white; `Ver` neither checks the handle nor counts the call |
| MVE | `MI_MVE_RadonHor`, `MI_MVE_RadonVer` | **Fixed.** memory is lost, and cleared through NULL when there is none |
| MVE | `MI_MVE_RadonHor`, `MI_MVE_RadonVer` | the angle is checked but not used; sums wrap in one and stop at the maximum in the other |
| MVE | `MI_MVE_CCL` | a single corner pixel joins the last region; pixels at the edge ignore neighbours on the edge; errors are not recorded |
| MVE | `MI_MVE_CannyHysEdge` | returns 0x10000104 but records 0x10000105 for a wrong format; `CannyEdge` says nothing when the stack is full |
| MVE | `MI_MVE_LKOpticalFlow` | more than 32 levels: the work buffer is freed and the error is not recorded; the status is only 0 or -1; strides and types are ignored |
| MVE | `MI_MVE_LKOpticalFlow` | **Fixed.** the size of the result and point lists is not checked (ours: when a size is given); pictures smaller than the filter write outside |
| MVE | `MI_MVE_ANN_CreateTable` | knows only the sigmoid; prints every element |
| MVE | `MI_MVE_ANN_MLP_Predict` | the upper limit uses only the low byte of `s32TabInUpper` |
| MVE | `MI_MVE_ANN_MLP_UnloadModel` | frees the structure of the caller too |
| MD | `MI_MD_GetWindowParamsIn` | the sensitivity comes back rounded; the window is not checked |
| MD | `MI_MD_GetYMean` | **Fixed.** division by 0 before `MI_MD_Init` |
| MD | `MI_MD_SetTime` | the wrong unit is not noticed: the mean is kept in 16 bits |
| MD | `MI_MD_SetRegionInfo` | the message speaks of x when y is wrong; memory requests are logged as errors |
| MD | `MI_MD_Uninit` | **Fixed.** crash when the entry under `/proc/mstar` could not be mapped (OD the same) |
| OD | `MI_OD_Run` | the left and right edge are cleared in the background instead of the new edges; errors of the vision engine are ignored |
| OD | `MI_OD_Run` | the squares are summed from 32-bit products, which wrap for more than 66051 pixels of the highest value |
| OD | `MI_OD_SetWindowEnable` | a wrong cell is not reported |
| OD | `MI_OD_SetAttr` | **Fixed.** the handle is ignored; crash before the first `MI_OD_Init` (ours: `MI_OD_RET_INVALID_HANDLE` without a handle) |
| MD, OD | chip check | **Fixed.** `/dev/mem` stays open when `/dev/msys` cannot be opened |

## libmi_isp and iqserver

"Network" in the third column: anyone who can reach TCP port 9876 can cause it.
iqserver listens on all interfaces and asks for no password; that is SigmaStar's
design and is kept. Whoever reaches the port can change the picture settings, read
pictures and any file, and create files. Start it only on a trusted network.

### Worth fixing

| Library | Function | What happens |
|---------|----------|--------------|
| MI_ISP | `isp_load_bin_file` | **Fixed.** trusts every size in the file: reads behind the mapping for a short or damaged file, loops for ever for a negative command length, unmaps `MAP_FAILED` |
| MI_ISP | `excute_isp_cmd` | **Fixed.** more than six parameters write behind an array on the stack, a missing parameter is a NULL pointer, the offsets are not checked |
| MI_ISP | `isp_load_bin_file` | **Fixed.** a file or a command with another key is skipped and the result is success; the error of a command is lost when a later one succeeds |
| MI_ISP | `isp_load_bin_file` | **Fixed.** a command that is cut short takes its parameters from the next one |
| MI_ISP | `get_version_info` | **Fixed.** copies the bytes of the pointer variable instead of the text; writes in front of the buffer for length 0 |
| MI_ISP | `MI_ISP_SetFlicker` | the mode of the caller is overwritten: always automatic |
| MI_ISP | `ISP_Wraper_*` for sensor info, sensor reset, AE library switch, YUV histogram | **Fixed.** call the function without a check, or check the pointer of another one: crash when libcamera does not have it |
| MI_ISP | `MI_ISP_GetExposureStgyProp`, `MI_ISP_GetNR3DBayer` | **Fixed.** NULL pointers of the caller are not checked |
| MI_ISP | `MI_ISP_SetByPassMode`, `MI_ISP_GetByPassMode` | **Fixed.** Network (through iqserver): the number of the function is not checked, libCamAlgo writes the mode to that place behind a table: a write anywhere in memory |
| iqserver | `SetApi`, `GetApi`, `DownloadFile`, `UploadFile` | **Fixed.** Network: more than six parameters write addresses behind an array on the stack; the offsets are not checked, so the server reads (and crashes) outside the request |
| iqserver | `DownloadFile` | **Fixed.** Network: crash when the request has no parameter, and when the file cannot be opened or is empty: the size is then uninitialised |
| iqserver | `IQSERVER_load_calibration_data`, `IQSERVER_load_xml_data` | **Fixed.** return success when the file cannot be opened or mapped, and lose the descriptor |
| iqserver | `SetApi` (apply, ALSC and DPC with existing data), `IQSERVER_load_all_calibration_data` | **Fixed.** Network: a calibration file of any length goes to the library, which reads and writes a table of fixed size: a short uploaded file damages the heap |
| iqserver | `SetCfg`, `GetCfg`, file and I2C requests | **Fixed.** Network: a request of 2 to 7 bytes is read beyond its end |
| iqserver | length of a request | **Fixed.** Network: a client can ask for up to 2 GB of memory. Ours takes up to 1 MB |
| iqserver | `IQSERVER_save_calibration_data`, calibration data base | **Fixed.** Network: the client names the file, and any file of the camera is overwritten. Ours writes only new or empty files, calibration files and data bases, and only data with a right checksum. The file is checked and written through one descriptor, and a symbolic link is refused |
| iqserver | connections | Network: one client at a time; a client that stays connected keeps others out |
| iqserver | `IQSERVER_save_calibration_data` | **Fixed.** Network: the path of the request is used as a format string; loops for ever when the disk is full |
| iqserver | `IQSERVER_set_calibration_db_path`, `IQSERVER_get_calibration_db_path` | **Fixed.** Network: crash without the shared memory; a path without an end is copied over what follows |
| iqserver | `IQSERVER_read_calibration_db`, `IQSERVER_read_user_calibration_db`, `IQSERVER_write_calibration_db` | **Fixed.** paths in the file without an end are used as they are |
| iqserver | `GetJpegPictureData`, `GetOtherPictureData` | **Fixed.** when the picture is larger than the buffer, the buffer of the caller is freed and a new one used only inside: the caller sends freed memory and frees it again. Ours answers with an error |
| iqserver | `GetConfigData` | **Fixed.** Network: the driver writes its answer into the request, which may be shorter; the length of the answer is not checked against the buffer |
| iqserver | `GetApi`, calibration data | **Fixed.** Network: only AE is handled; for any other item, or without a file, it sends and frees uninitialised pointers. Ours answers without data, as SigmaStar's does when the memory happens to be 0 |
| iqserver | `GetApi`, bypass state | **Fixed.** Network: the place of the parameter comes from the parameter count without a check |
| iqserver | `GetApi`, sensor information | **Fixed.** crash when `/proc/cpuinfo` is missing or has no `Hardware` line; the names are read into 32 bytes without a limit |
| iqserver | `SetApi`, AWB calibration | **Fixed.** the result of the size question is ignored; without a calibration file the pointer is NULL |
| iqserver | `SetApi`, calibration | **Fixed.** the memory for the result is not checked |
| iqserver | `SetApi`, bypass; calibration data | **Fixed.** Network: the second parameter is used without a check; a short request gives a negative size |
| iqserver | `GetDmemName` | **Fixed.** names longer than 63 characters are written behind their 64 bytes, more than 64 names behind the table |
| iqserver | `mst_NoBlock_Send` | **Fixed.** Network: a client that closes early ends the whole server with SIGPIPE |
| iqserver | `thread_cmd_handle` | gives the socket settings one argument too many: the send time-out becomes 1 ms, the send buffer 3000 bytes, and 8192 is lost |
| iqserver | `SetApi`, sensor frame rate | sets only the target rate; the rest of the structure is uninitialised |
| iqserver | `ParseAndHandleCmd` | the command to upload a file is never handled: `UploadFile` is not called by anything |
| iqserver client | `IPC_read` | **Fixed.** takes the length from the server for a buffer of 32000 bytes |
| iqserver client | `IPC_ISP_SetCaliData` | **Fixed.** a file larger than about 32000 bytes is copied behind the buffer. Ours sends it in two parts |
| iqserver client | `IPC_ISP_GetCaliData` | **Fixed.** crash when the server answers with an error; loses the receive buffer |
| iqserver client | `calibration_test`, `save_calibration_data` | **Fixed.** paths of the command line are used as format strings and copied without a limit; loops for ever when the disk is full; crash without the path |
| iqserver client | all requests | **Fixed.** crash when the server is not running: the result of the connection is ignored |

### Binary interface

`MI_ISP_SetExposureAttr` and `IPC_ISP_SetExposureAttr` take a structure of 4688
bytes by value that the SDK header marks `aligned(8)`. GCC 4.8, SigmaStar's
compiler, starts it at register r2, newer ones (seen with 13) at r1. A program built
with a newer compiler and the SDK header therefore gives SigmaStar's library
every field one word too far: a mode set by it is not the one that was meant.
Our header has an empty 8-byte member, so that all compilers do what
SigmaStar's library expects; programs must be built with it. The library itself
keeps SigmaStar's interface.

### Others

| Library | Function | What happens |
|---------|----------|--------------|
| MI_ISP | `_mi_callapi` | ignores the result of the extended sharpness |
| MI_ISP | version check | compares uninitialised versions when libcamera is missing |
| MI_ISP | `ISP_Wraper_*` for YUV histogram and RGBIR | the message names another function |
| MI_ISP | `MI_ISP_GetWhiteBalanceAttr` | the type is uninitialised for an unknown value of the driver |
| iqserver | `IQSERVER_load_calibration_data` | **Fixed.** for an unknown item it opens an uninitialised path |
| iqserver | `EnableOpMode` | the reserved field of the JPEG parameters is uninitialised |
| iqserver | `SetDmemAtti` | tests `open` against 0 instead of a negative value |
| iqserver | `GetCameraMode` | sets one byte of the four that it sends; returns success with nothing set when the request is too short |
| iqserver | `GetApi`, sensor information | returns success without a result code when `/proc/cpuinfo` is empty or too long |
| iqserver | `SetApi`, AWB calibration | prints "calibration succ" before the calibration |
| iqserver | `SetApi`, AE calibration | the result buffer is not cleared, the other calibrations clear it |
| iqserver | `MiSetVencChnAtrribute` | the message names another function |
| iqserver | `DownloadFile` | the message names `I3_ISP_API.xml`, the file is `I3_isp_api.xml` |
| iqserver | `mst_Select` | **Fixed.** a descriptor of 1024 or more is written outside the set |
| iqserver | `mst_Sock_Connect` | **Fixed.** loses the address list when the connection fails |
| iqserver | `thread_listen_handle` | **Fixed.** after a failed `select` the closed socket is used again, for ever |
| iqserver | `thread_connect_handle` | the socket is not closed when `select` times out |
| iqserver client | `IPC_ISP_Init` | **Fixed.** loses the socket on errors |
| iqserver client | `IPC_write` | the message says "reading" |

## libmi

### Worth fixing

| Library | Function | What happens |
|---------|----------|--------------|
| mi (audio) | `MI_AO_SetChnAttr` | **Fixed.** initialises the input side instead of the output side; crash when it is the first audio call |
| mi (audio) | `MI_AO_DisableReSmp` | reads the sample rate from the input context: wrong rate. **Fixed:** it crashed without an input context |
| mi (audio) | `MI_AI_SetChnAttr` | **Fixed.** writes behind the table for a channel out of range |
| mi (audio) | `MI_AI_ReleaseFrame` | **Fixed.** for a channel out of range it unlocks a mutex outside the table |
| mi (audio) | `MI_AI_Disable` | lowers the call counter before it checks the device: a wrong device number unbalances it |
| mi (audio) | `MI_AI_EnableChn` | the channel stays marked as used when its pipe cannot be made |
| mi (audio) | buffers of a filter's input port | **Fixed.** endless loop from the second buffer on (encoder in user mode) |
| mi (audio) | `MI_AENC_SendFrame` | **Fixed.** the test of the channel is inverted: it works only for channels that do not exist |
| mi (audio) | `MI_AENC_SendFrame` | **Fixed.** allocates a new OpenMAX buffer for every frame and never frees it; uses the filter of the channel before; nothing opens the ports of an encoder in user mode. Ours copies the frame into buffers of the channel and waits up to 1 s for a free one |
| mi (audio) | `MI_AENC_CreateChn`, `MI_ADEC_CreateChn` | **Fixed.** crash before the audio device was set up, for an unknown type, and with `bEnable` FALSE |
| mi (audio) | codec context | **Fixed.** `MI_AI_Disable` frees the context the codec part keeps using |
| mi (audio) | `MI_ADEC_GetFrame` | reads a list that nothing fills, so it never gives a frame. **Fixed:** it crashed, now an error |
| mi (audio) | `MI_AI_SetVqeAttr` | ignores the type of the wind noise reduction |
| mi (audio) | user mode, decoder | the buffers of port 0 are freed twice, those of port 1 never |
| mi (VI) | channel to component lookup | **Fixed.** reads before its table for channel -1, which `MI_SYS_UnBind` of an encoder that is not bound asks for |
| mi (VI) | channel to component lookup | a channel without an own path gets the one of the channel before it, silently |
| mi (VI) | `MI_VI_GetFrame` | **Fixed.** crash on a channel without a frame queue (tunnel mode) |
| mi (VI) | `MI_VI_GetFrameTimeOut` | **Fixed.** keeps the mutex of the channel while it waits. When all buffers are with the program, `MI_VI_ReleaseFrame` in another thread waits for the same mutex, so no frame can come; `MI_VI_DisableChn` waits too |
| mi (VI) | `MI_VI_EnableChn` | **Fixed.** keeps both mutexes after an error in the first initialisation: the next call waits for ever |
| mi (VI) | `MI_VI_EnableChn` | **Fixed.** crash for a channel without a component |
| mi (VI) | `MI_VI_ReleaseFrame` | **Fixed.** returns success after an error |
| mi (VI) | `MI_VI_GetFrameTimeOutEx` | **Fixed.** keeps the frame when the extra information cannot be read |
| mi (VI) | `MI_ISP_SetExclusionRect` | uses the index of the digital zoom and ignores a position of 0,0 |
| mi (VI) | first initialisation | `strcat` behind a property into 92 bytes for the path of libyuvmon.so |
| mi (VENC) | `MI_VENC_InsertUserData` | **Fixed.** writes behind its buffer: the bytes that escaping adds are not counted; the size in the message is that of the data before escaping |
| mi (VENC) | `MI_VENC_StartRecvPic`, `MI_VENC_SetFrameRate` | **Fixed.** the source frame rate is an uninitialised value when the sensor's cannot be read (no sensor, user mode) |
| mi (VENC) | `MI_VENC_SendFrame` | **Fixed.** crash when the input buffers could not be allocated |
| mi (VENC) | `MI_VENC_GetStreamTimeOut` | **Fixed.** a picture taken while the channel is being stopped is lost, and the stop waits a second for its buffer |
| mi (VENC) | encoder settings | an uninitialised flag for the timing information goes to the encoder. **Fixed:** always off |
| mi (VENC) | `MI_VENC_SetResolution` | a failure in the middle leaves the channel with errors ignored |
| mi (VENC) | `MI_VENC_SetJpegParam` | **Fixed.** takes a quality of 0, by which the encoder then divides |
| mi (OSD) | `MI_OSD_UpdateTextWidget` | **Fixed.** `strcpy` of any length over the old text; crash for a NULL text |
| mi (OSD) | `MI_OSD_CreateYuvWidget`, `Update…` | the size of the buffer is not compared with width x height: reads behind it |
| mi (OSD) | `MI_OSD_UpdateYuvWidget` | **Fixed.** `fchmod(fileno(NULL))` and 32 bytes for a file name in the debug dump |
| mi (OSD) | text over the right edge | **Fixed.** the part that does not fit is written into the next line, at the bottom behind the picture |
| mi (OSD) | rectangle of 0 or 1 pixel, right line in YUYV | **Fixed.** writes in the line above the picture; 4 bytes behind the end |
| mi (OSD) | `MI_OSD_SetAlphaConfig`, `MI_OSD_UpdateCanvas` | "not supported" gives back two mutexes although only one was taken |
| mi (OSD) | errors of the overlay hardware | the mutexes stay taken in most error paths: the next call waits for ever |
| mi (OSD) | `MI_OSD_UpdateCanvas` | **Fixed.** clears memory at an uninitialised address when the frame buffer cannot be read |
| mi (OSD) | `MI_OSD_Create*` | **Fixed.** crash before `MI_SYS_Init` was called |
| mi (OSD) | `MI_BmpReadFromMem` | **Fixed.** writes behind the picture for 1 and 4 bit bitmaps whose width is not a multiple of 8 or 2, table of colours too small, leak for compressed files |
| mi (OSD) | `MI_Bmp2RGB4444` | green is not masked for RGB565 and ARGB1555: red gets into blue |
| mi (OSD) | `MI_Font_Strlen` | **Fixed.** runs through memory for a text whose last byte is 0x80 or higher. The count is 8 bits: a text of 256 characters has length 0 |
| mi (OSD) | fonts | **Fixed.** crash when a font file cannot be opened, compressed data leaked |
| mi (procfs) | frame rate text | **Fixed.** `sprintf` into 10 bytes; division by zero in the bit rate for two equal time stamps |
| mi (procfs) | `CMD_VI_RESET`, `CMD_AO_SET_Mode` | the first is not handled; the second has the number of the input's command |
| mi (procfs) | `MI_Procfs_VI_SetAttr` | writes to the wrong place of the shared page (nothing calls it) |
| mi (OMX) | `OmxPortSetBufferCount` and buffer allocation | **Fixed.** when a buffer cannot be allocated the one before it is entered in the list again; it is freed only once now, SigmaStar's frees it twice |
| mi (OMX) | `OmxComponentCreate` | **Fixed.** uses port 1 of a component with fewer ports; destroying a component whose creation failed crashes |
| mi (OMX) | `OmxPortAllocBuffer`, `OmxPortUseBuffer` | **Fixed.** return with the mutex held when the port already has a queue |
| mi (OMX) | loading of libOMX_Core | **Fixed.** checks the pointer of `GetContentPipe` instead of the two after it |
| mi (bind) | `MI_SYS_Bind` | **Fixed.** after a failure the encoder stays out of its first state and half of the tunnel stays set up: every later bind of the channel fails |

### Others

| Library | Function | What happens |
|---------|----------|--------------|
| mi | most `MI_VI_*`, `MI_ISP_*`, `MI_AI_*`, `MI_AO_*`, `MI_SYS_Bind` | **Fixed.** crash before the device is set up or after a component failed; now an error |
| mi | `MI_VI_SetChnAttr`, `MI_VENC_SetFrameRate`, `MI_VENC_SetResolution`, `MI_OSD_Create*Ex`, `MI_VI_GetFrameDepth`, `MI_OSD_UpdateRectWidget` | **Fixed.** use a NULL argument before the check |
| mi | messages | many lack an argument or name another function ("OMX_SetConfig" for a read, "OmxPortGetDomain", "MI_VENC_Stop" as start); `MI_ADEC_*` always print channel 0; `MI_VM_Bind` prints an uninitialised state. The arguments are there in ours, the names are SigmaStar's |
| mi | `MI_OS_GetMemoryAvailable` | no check of the file |
| mi | `MI_SYS_ResetToUboot` | leaks a file descriptor |
| mi | property functions | open libat.so again without a check |
| mi | `mi_queue_init` | leaks memory after a failed allocation; `mi_queue_deinit` **Fixed** for a queue that was not made |
| mi (audio) | `MI_AENC_ReleaseStream` | **Fixed.** unlocks a mutex it never locked |
| mi (audio) | `MI_AO_SendFrame` | looks at the stop flag of the decoder for a short frame |
| mi (audio) | output of a splitter | index up to 4 in a table of 4 counters |
| mi (audio) | `MI_AI_GetVqeAttr`, volumes, several reads | hand uninitialised structures to the component |
| mi (audio) | waits for the components | have no limit |
| mi (audio) | debug output | the audio queue is not freed after an allocation error; the ADPCM settings are printed before they are read (**Fixed**) |
| mi (VENC) | anti-tamper bytes | are uninitialised data when the chip number cannot be read |
| mi (VENC) | start after an error | the channel stays in the state "initialising" |
| mi (VENC) | `MI_VENC_InsertUserData` | leaks when the second allocation fails |
| mi (VENC) | JPEG channels | **Fixed.** the message about an empty queue depends on an uninitialised frame rate |
| mi (VENC) | JPEG | the message about a new sequence is controlled by the bit of another module |
| mi (OSD) | lines in YUYV | the last pixels are left out when the width is not a multiple of 16 |
| mi (OSD) | outline colour of a bitmap | the average starts in the middle of a line |
| mi (OSD) | `MI_OSD_Create*` | leak the widget after an error |
| mi (OSD) | log of a rectangle | width and height are swapped |
| mi (OSD) | update of a bitmap widget | the widget is marked with an undefined kind of drawing |
| mi (OMX) | `OmxComponentFillBuffer` | unlocks the flush mutex twice |
| mi (OMX) | `OmxComponentWaitCmdDone` | reports every error of a component as a timeout |
| mi (OMX) | `OmxPortGetBufferCount` and other counts | return the error code as a number |
| mi (OMX) | `OmxPortSetBuffer` | division by the width in a message, 0 for an unset port |
| mi (OMX) | allocations | none is checked. **Fixed** for the lists and queues of a port |
| mi (bind) | `MI_VM_UnBind` | goes on after errors |
| mi (procfs) | device list | clears only the first part of its structure; the length of a command's data is not checked; **Fixed:** a device was leaked when its name is too long |
