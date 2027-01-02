# Iford: SigmaStar bugs in the user-space libraries

Found while the libraries were rebuilt from source and compared with SigmaStar's in QEMU.

## Kept

Ours behaves as SigmaStar's library does.

| Library | Function | What happens |
|---|---|---|
| all | `CheckDevNum`, device names | a failed check ends the program with an assertion; device names are built in 64 bytes without a limit |
| sys | several getters | results are copied out even after an error |
| sys | `ChnInputPortPutBufPa` and relatives | the caller's `MI_SYS_BufInfo_t` is converted in place |
| sys | port-pool names | cut at 32 bytes |
| vif | `DestroyDevGroup` | the driver's error is not returned |
| scl | `DestroyDevice` | the driver's error is not returned |
| sensor | `CustFunction` | the cache is not flushed before the answer is copied back |
| ai, ao | `GetI2SConfig` | sends the request that sets the configuration |
| ao | `SetMute` | checks the full device number with the SoC bits; negative numbers pass |
| ao | `Write` | the retry interval overflows in 32 bits and may become a division by zero |
| ao | `GetTimestamp` | ignores the error of `GetCurPts` |
| ai | `EnableChnGroup` | reports success without a file handle |
| ai | `InfGetFd` | drops the SoC bits of the device number |
| ai | `DisableChnGroup` | leaks buffers that were not released |
| venc | `FreeCustomMap` | the result is an error when nothing was allocated |
| venc | `ReleaseStream` | releases `u32PackCount` records without stopping at the end of the frame |
| venc | `AllocCustomMap` | the first buffer stays mapped when a later one fails; errors printed at info level |
| venc | `DestroyDev` | returns the poll error after everything was freed |
| venc | `GetStream` | passes uninitialised stack bytes to the driver |
| shadow | `DisableInputPort` | waits without end on a busy port |
| shadow | thread name | set with the address of the handle; names are longer than the 15 characters allowed |
| shadow | `UnRegisterDev` | passes 32 bytes from an object of 8 bytes |
| ipu | `CreateDevice`, tensors | the text for a wrong output tensor always says "input" |
| ipu | dual-OS `Invoke2` | the temporary buffer leaks; the shared array is flushed before the sizes are written into it |
| ipu | reset, `DestroyCHN` | reset runs without the device lock; the channel lock is taken before any device was created |
| isp | `CreateDevice` | the driver's error is ignored |
| isp | `EnableUserspace3A`, `DisableUserspace3A` | return `MI_ERR_ISP_BUSY` after they worked; the result is that of the last wait only |
| isp | `CreateChannel` | returns the bare number 0x160 when the 3A cannot be enabled |
| isp | `CreateChannel`, `DestroyChannel` | pass device 0 instead of the device given to the 3A |
| isp | `ApiReset` | hides the error of the setter |
| isp | `Free_IQDataBuf` | sends 16 bytes from an object of 8 bytes |
| cus3a | AWB result | says its size is 62 instead of 24 |
| cus3a | infrared histogram | the buffer is given to the algorithm uninitialised |
| cus3a | `RegInterface` with a NULL init | still counts as initialised |
| iqserver | `LoadIQXml` | a missing or unreadable file counts as success without data, and `DownloadFile` then reports success |
| iqserver | listening socket | leaks when TCP_NODELAY fails; the thread goes on with socket -1 after a failed listen |
| iqserver | UART | a failed open is reported as success |
| iqserver | raw capture with HDR | with 16-bit pixels the data is not copied into the answer |
| iqserver | `GetJpeg` | returns the result of the unbind, so timeouts are hidden |
| iqserver | `CheckBuffSize` | any call changes the size of the USB buffer |
| iqserver | `WriteTo_File` | a first piece of up to 16 bytes is lost; write errors are ignored; a broken connection returns a partial count |
| iqserver | `mst_UartRead` | reads with a size of 0 or less |
| ispalgo | `AE_InitParameters` | the default `ConvergeSpeedEX` curve has 16 values but a point count of 0 |
| ispalgo | `pAWB_MixDaylightGain` | the value mixed from two lights is thrown away |
| ispalgo | `StrategyEx` | more than 16 nodes read past the table |
| ispalgo | `pAE_SetTarget` | takes more than 16 points |
| ispalgo | `CheckSpecialCaseRatio` | divides by zero with 0 statistics blocks |
| ispalgo | getters for the very short exposure and `StabilizerEx` | fill in nothing |
| ispalgo | WDR curves | allocations are not checked |
| ispalgo | `AF_CheckScene_WaitFDStable` | writes right and bottom of the exposure window into left and top |
| ispalgo | AF search thresholds | wrap when the gain is above twice the low-light threshold |
| ispalgo | AF, face window for the exposure | a window of zeros is used as it is |
| ispalgo | `Check_Shading_Performance` | prints the vertical line number and horizontal values for every line |
| ive | `Csc` | always returns success: a refused picture type, an odd size and a failed engine all look like a finished conversion |
| ive | `CannyHysEdge` | takes the magnitudes of the row above for each row and leaves the second row out, so that row keeps the blurred picture and all edges lie one row too low |
| ive | `Resize` | ignores `eResizeMethod`: AREA gives the bilinear result |
| ive | `Ccl` | ignores `eCclMode` and always joins 8 neighbours |
| ive | input flush | flushes the first plane three times and never the second and third |
| ive | wait for the engine | tests the events asked for instead of those returned; an old `errno` of EINTR counts as a failure; a timeout with a successful reset counts as success |
| ive | leaving an operation | also runs after a refused call, so the call ends another thread's "busy" mark; with a handle above 255 it writes outside the table |
| ive | `Destroy` | stops half way at the first error |
| ive | `CreateEx` | calls `Destroy` with the lock held when the padding mode is refused, which never returns |
| ive | `Create_Handle`, `CreateEx` | an error gives 0x80, which is also the first valid handle of `CreateEx` |
| ive | `BGBlur` | returns success without doing anything when its buffer cannot be allocated; goes on with an unfinished mask when dilate or erode fails; places the second mask by the width instead of the row length, so the two overlap when rows have gaps |
| ive | choice of the engine | a picture with the physical address 0 is given to the engine |
| ive | check functions | a bad handle is reported as an illegal parameter |
| dummy | `MI_DUMMY_SetMiuProtect` | returns 31 when no name is given |
| vdf | handles | the handle is cut to its low bits when it is given back, so a wrong one can hit another channel |
| fbc_decode | decoder | ignores extra bits of a block that is cut short |
| SRC_LINUX | `Init` | 24 kHz to 48 kHz passes the check, but the buffers have no room for it |
| AGC_LINUX | `Init` | 32 and 64 points are accepted by the check and then always refused; `Config` after that crashes with SigmaStar's library |
| VG_LINUX | `MI_VG_Run` | the share of a background picture is cut to 16 bits: a pixel that never moves has share 1, which counts as 0, so training ends after about 31 pictures and not after 15 |
| SED_LINUX | `IaaSed_LoadData` | leaves the flag of the caller unset for a block below the VAD threshold |
| SED_LINUX | `IaaSed_SetConfig` | a wrong event threshold is reported after half of the configuration is already changed |
| SED_LINUX | `IAA_ROBUST_MODE` | the average is divided by one frame too few on the frame at which the window is first full |
| SED_LINUX | `IaaSed_Init` | an error after `MI_IPU_CreateDevice` or `MI_IPU_CreateCHN` leaves the device and the channel open |
| SED_LINUX | model input | samples are sent although the model has another input size: only a message, then the old input is run |
| ss_mbx | all calls | descriptor 0 counts as "not initialised" |
| ldc | `ldc_split_process` | the mask loop tests `j % step` twice in place of j and k |
| ldc | `resize_bilinear` | after a failed allocation the error is set and the code goes on to the frees |
| ldc | debug prints of the lens matrix | fixed-point whole numbers printed through a float conversion |
| ldc | `mi_eptz_config_set/parse` | a parse error, a missing folder entry or a failed stitch set-up is overwritten by the result of the later alignment step |
| ldc | `eptz_get_buffer_ptr`, `st_stitch_get_buffer_ptr` | error 521 is overwritten by 512 at once |
| ldc | `eptz_lib_map_gen/bin_gen` | error "bin not ready" overwritten by the result of the time log |
| ldc | `ldc_bin_gen`, bin set-up of the second generation | the working buffer leaks on an error |
| ldc | `MI_LDC_GetIMUDriftPara` | all three accelerometer drifts are the x offset |
| ldc | `MI_LDC_TryGenLdcBin` | copies 4 bytes of the displacement block, not the whole block |
| ldc | `MI_LDC_GetChnCustomAttr` | returns success and fills nothing |
| ldc | `_LDC_EPTZ_InitEnv`, `LDC_EPTZ_FreeBins`, custom attributes | working buffer or list leaks on a wrong bind type or with 0 bins; an X map buffer gets an empty name |
| ldc | `LdcParaConfig` | 0 for a region mode that does not exist |
| ldc | `_LDC_EPTZ_GenBinsByCfg` | a busy view leaves the index and the array out of step |
| ldc | `MI_EIS_CALCULATE_SHUTTER` | compares the low 32 bits of the frame time with a 64-bit start time: after about 71 minutes always "over"; the message prints the start time twice; one state for all channels |
| ldc | `eis_base_dyshutter` | the ring size field is never set, a window that wraps is skipped; the first half takes the x drift from the y gyro |
| ldc | `calculate_dist` | products of two Q14 numbers are used as Q14 |
| ldc | rolling-shutter output set-up | `scale_w` is used for y |
| ldc | calib.cal, r^6 term | k5 is used where k6 belongs |
| ldc | `emap_boundary_rotate` | swaps 16 of the 32 bits |
| ldc | pixel size 90 (0.90 um) | refused, 0.9f is below 0.9 |
| ldc | mode 17 without calibration | writes an uninitialised point into the map; the API does not reach it |
| ldc | `find_vertical` | the last tile of a row is missing when the table width - 1 is no multiple of the step; columns are skipped with a step above 1 |
| ldc | stride check | one stride of 0 beside a valid one passes |
| sstaralgo_cls | run | the best score is not cleared for a class without a hit |
| sstaralgo_hseg, hgr, hpose, fr | sort by score | n/2 passes only: the lower half may be out of order |
| sstaralgo_hgr | `Update_track` | notes the nearest old track in place of the new one: a new track starts with a miss, can be matched twice, an unrelated one is protected |
| sstaralgo_hgr | track numbers | start again at 10000 |
| sstaralgo_hgr, hpose, ovseg, ovcls, det | size query of a model | a failure is ignored, the size before it is used |
| sstaralgo_hpose | messages | the person model says "facePersionDetect", body and face poses "CFaceDetect"/"CHumanPoseEstimate" |
| sstaralgo_det | tracker settings | lost when made while the tracker is off |
| sstaralgo_det | tracker | the marks (moved, checked, confirmed) of the n shown tracks go back to the first n tracks of the list; one further behind loses its mark at the next picture |
| sstaralgo_det | strict mode with "sypd"/"syphf" models | looks for labels 1 and 2 although they became -1 and -2: a standing person shows only after it moves |
| sstaralgo_det | `stable_box` | the common area of boxes that do not touch wraps to a random overlap |
| sstaralgo_det | `ALGO_DET_ReleaseHandle` | does nothing, `ALGO_DET_DeinitHandle` frees the handle |
| sstaralgo_det, cls | threshold NaN | accepted |
| sstaralgo_ovcls | threshold, language 1 | the threshold is never used; texts in language 1 are ignored with result 0 |
| sstaralgo_fr | `ALGO_FR_Init` while initialised | error message, result 0 |
| sstaralgo_fr | cos net | a failed load and a failed run are ignored, the scores stay as they were |
| sstaralgo_fr | `ALGO_FR_Attr` | an error of the attribute net is hidden when the emotion net then works |
| sstaralgo_fr | removed tracks | trimmed with `erase(begin() + i)` for a growing i: every second one stays, past the end the newest ones go |
| sstaralgo_fr | lost tracks that ended | stay one more round and can be matched again |
| sstaralgo_fr | tracker | takes the picture size of its first call for good; track numbers are counted over all handles |
| sstaralgo_fr | age model with one output value | the mean is that of the output before (first output: whatever was in the register, 0 in ours) |
| sstaralgo_fr | `ALGO_FR_Align`, NV12 | outside the picture 0/0/0 becomes green |
| sstaralgo_fr | compare functions | no check that the library is initialised |
| SSL_4MIC_LINUX, SSL_2MIC_LINUX | `IaaSsl_Run` | the exact place of the peak is scaled by a random factor from 0.7 to 0.89 (`rand`), so equal input gives slightly different directions |
| SSL_4MIC_LINUX, SSL_2MIC_LINUX | `IaaSsl_Run`, `IaaSsl_Cal_Params` | a `Run` that is refused blocks `IaaSsl_Set_Shape` and `IaaSsl_Cal_Params` until the next `Init` |
| BF_2MIC_LINUX, BF_4MIC_LINUX | `IaaBf_SetConfig`, `IaaBf_SetMode`, `IaaBf_SetShape` | a refused value also undoes the step, so later calls return 0x10000311 until a valid one |
| MIX_LINUX | `IaaMix_GetConfig` | the step size is computed back from its power of two and rounded down: 3 reads as 2, 6 as 5 |
| MIX_LINUX | `IaaMix_Run`, mode 1 | after a clipped frame the gain of the limiter is set without the gain it had before, counts only from the next frame on, and never recovers (its step is rounded to a whole number, always 0); ifliegen's newer library does it right |
| MIX_LINUX | `IaaMix_Run`, mode 0 | the limiter also forgets the gain it had before |
| MIX_LINUX | `IaaMix_Init` | takes every sample rate, unlike its message |
| VAD100_LINUX | `IaaVad_SetConfig` called again | leaks the detector and the buffers of the call before |
| VAD100_LINUX | `IaaVad_Run` | below an energy of 10 the caller's flag is not written |
| SSL100_LINUX | `IaaSsl_SetConfig` | `interval` is checked but not used: always 4 |
| SSL100_LINUX | `IaaSsl_SetConfig` | a wrong track speed returns the code of a wrong interval (0x20000409, not 0x20000410) |
| SSL100_LINUX | voice check in `IaaSsl_Run` | the sum of squares is compared with the threshold in dB (0 or below), so all but digital silence counts as voice; the level in dB is worked out and dropped |
| SSL100_LINUX | silent spectrum bins | 0/0 gives NaN; the direction then falls back to 0 |
| BF100_LINUX | `IaaBf_Init` | the caller's work buffer is not used, the handle comes from the heap (and only `bfInit` is checked for NULL, with the text for the buffer) |
| BF100_LINUX | `IaaBf_Run` | the checks for saturation and silence look at the first 128 samples of the interleaved input only, so at a part of a frame |
| BF100_LINUX | layouts 2 and 3 | accepted by `IaaBf_SetConfig`, then every frame prints "Wrong microphone array geometry!" and the output is silence; `IaaBf_GetConfig` prints an algorithm name as layout |
| BF100_LINUX | algorithm 2 (normal) | a noise smoothing factor per bin is worked out and not used; the fixed 0.85 is applied. Left out, no effect |
| SE_LINUX | `IaaSe_SetConfig` | the checks of the channel count and of the voice threshold can never be true. Left out, no effect |
| SE_LINUX | `IaaSe_Run` with two channels | the check for silence reads 128 of the 256 samples: a frame that starts silent is passed through untouched |
| SE_LINUX | noise type | only printed |
| SE_LINUX | noise estimator | a branch wants frame 121, the counter stops at 100 |
| SE_LINUX | speech gain | exactly 5 falls between the two cases and gives 1; the exponential integral above about 3 stops after the first step of its fraction (0.0046 for 0.0038 at 4) |
| SE_LINUX | `IaaSe_setCallbackFunc` | in the public header, not in the library |
| VC_LINUX | `IaaVc_SetConfig` | NaN passes both range checks |
| VC_LINUX | `IaaVc_SetConfig` | the messages are shifted: a wrong speed prints "Invalid Pitch Factor", a wrong pitch "Invalid Channel Number". The codes are right |
| VC_LINUX | `IaaVc_Run` | returns up to 2048 samples into the caller's buffer for 512 given; the public header does not say so |
| VC_LINUX | `IaaVc_setCallbackFunc` | in the public header, not in the library |
| libmi_sed | `MI_SED_GetRect` | no check for a null pointer: crash |
| libmi_sed | `MI_SED_StartDetector` | when MI_VDF_Run fails the port stays bound; when the sub window fails the result is that of the unbind, 0 on success |
| libgdl | `MI_GDL_MapPtzCenter2Wac` | features are searched in each quarter of the image alone: nothing within 5 pixels of the middle lines is found |
| libgdl | all four functions | after an error the output gets what was on the stack |
| libgdl | `MI_GDL_MapWac2Ptz` | atan of a quotient, not atan2: directions beyond 90 degrees come out turned by 180 |
| libgdl | `MI_GDL_MapPtz2Wac` | debug text says cos(phi), the value is sin(phi) |
| libsigma3a | whole library (glibc set) | an object built for infinity6e: AeInitParam_t, AeInput_t, AeOutput_t and the AWB structures have other sizes and field places in iford's libispalgo, the CUS3A interface structures in iford's header too. It cannot work on iford |
| libsigma3a | `SigmaAwbInit`, `SigmaAwbRun` | no check for a null pointer, the other calls have one |
| libmi_divp, vpe, gfx, gyro, hdmi, jpd, mipitx, panel, vdec | whole library (glibc set) | objects of 2020 to 2022 for older chips. The ioctl argument has no chip number (panel has one), iford's kernel modules want one, and iford has no kernel module for any of them: the open fails. They count open devices in the shared table up to 36 (panel 41), iford's own libraries up to 46: opening one with more devices open ends in an assert (divp, vpe and gyro do not use the table) |
| libmi_gyro, mipitx, panel, gfx | most calls | no check for a null pointer: crash |
| libmi_vpe | `MI_VPE_CreateChannel`, `MI_VPE_DestroyChannel` | call MI_ISP_EnableUserspace3A(chn, attr) and MI_ISP_DisableUserspace3A(chn); in iford's libmi_isp the arguments are (dev, chn) |
| libmi_gfx | calls with a fence | bytes the caller did not set go to the kernel |
| libmi_panel | `MI_PANEL_GetTotalNum` | hands an unset number to the kernel |
| libmi_vdec | `MI_VDEC_SendStream` | a full frame that the kernel refuses is sent again every 30 ms without end |
| libmi_vdec | `MI_VDEC_GetUserData` | one buffer for all channels |
| libmi_jpd | `MI_JPD_GetStreamBuf` | pu8TailVirtAddr is not set |
| libmi_hdmi | `_MI_HDMI_ScreenSupportTimming` | for a format the screen lacks the last timing is asked again; the result of the last ioctl alone decides about success |
| libmi_hdmi | `_MI_HDMI_ParseBlock0DtdTiming` | a monitor name of 13 characters has no end mark, the debug text runs on into the stack; year and week are swapped in another text; the checksum is printed, not checked |
| libmi_hdmi | `MI_HDMI_GetSinkInfo` | asks screen 0 whether it is connected, whatever screen is given; `MI_HDMI_Init` and `MI_HDMI_InitDev` crash on a null pointer |
| libKWS_LINUX | `IaaKws_SetConfig`, `IaaKws_ResetConfig` | a threshold or duration that is not a number passes the range checks |
| libKWS_LINUX | `kws_ipu_init` | the device attributes are not cleared, only the buffer size is set |
| libKWS_LINUX | `kws_infer` | a keyword is looked for only when speech ends within the first two chunks: longer phrases are never reported |
| libKWS_LINUX | log softmax | the largest value starts at 0, not at the smallest number: harmless for the result, the sum is only less exact when all values are negative |
| libKWS_LINUX | determinization | memory limit of 5000 bytes: with unclear speech the lattice is pruned harder than upstream does |

## Worth fixing

Kept as well, but these crash, hang or give wrong results for good.

| Library | Function | What happens, and how it is reached |
|---|---|---|
| ispalgo | `pAE_SetLumaWgtParam` | never returns when a point count above 255 is given |
| ispalgo | AWB special cases | a case number above 4 reads past the four cases; above 255 the loop never ends |
| ispalgo | `pAE_CalLumY` | a window grid of more than 32 rows reads past the 32x32 weight table; more than 32 columns use the weights of the next row |
| shadow | `DisableInputPort` | hangs when a buffer of the port is never returned |
| ive | leaving an operation with a handle above 255 | writes outside the table of handles |
| fb | `MI_FB_*` with a pointer argument | crash with NULL |
| SED_LINUX | `IaaSed_GetScore` | copies one value more than it reports (0 after the last event). With the usual two events it writes 3 values, so the caller's `float[SED_MAX_EVENT_NUM]` overflows |
| SED_LINUX | `IaaSed_SetConfig` | does not clear the running sum of the scores: after a second call in `IAA_ROBUST_MODE` the averages stay too high for good |
| SED_LINUX | `IaaSed_Init` | gives a handle back when the model cannot be loaded; `IaaSed_Run` and `IaaSed_Free` then crash |
| ldc | `eis_algo_calc_initial_offset` | a phase offset above 256 samples reads outside the ring |
| ldc | EIS with zero quaternions, focal length 0, distance 0, calibration without samples | division by zero (SIGFPE) |
| ldc | zoom calibration | focal length outside the lens list, exactly one step, or pixel size 0: reads past the array, crash |
| ldc | `mi_eis_runtime_init` | uses the handle after a failed set-up (rotation 3, lens list in the wrong order): crash |
| ldc | stitch mode | not usable: the fixed-point tables are never filled, the bin generation reads a pointer that was never set; its buffer size is too small |
| ldc | mode 9 with `ldc_eis_split=1` | the working buffer is too small for small pictures (heap overflow); `ldc_bin_gen` crashes; grid height 0 never ends |
| ldc | `MI_LDC_GetRegionBorderMappedPointCnt/Points` | NULL channel used after a failed second query |
| ldc | IMU calls on a channel without DIS | NULL pointer |
| ldc | `LDC_GENBIN_LibInit` and others | allocations not checked |
| sstaralgo_* | `MI_IPU_Invoke` | a failure destroys the channel (mostly the device too; not in ours for ovcls) but the handle stays in use; every later call fails |
| sstaralgo_* | set-up that fails half-way | channels and device stay open |
| sstaralgo_hseg | queue full | empty entries are added and nobody is woken; buffers leak with width 0 |
| sstaralgo_hgr | `Update_track` without any overlap | reads 8 bytes before the track array |
| sstaralgo_det | NULL handle | crash in Run, SetTracker*, GetInputAttr, SetStableBox |
| sstaralgo_fr | `ALGO_FR_Init` after one that failed behind the feature net | refused for good ("had load_model"); a failed size query asks for a device buffer of 4 GB |
| BF100_LINUX | algorithm 2 (normal) | the blocking step takes the transfer function of the microphone before the wanted one, so speech leaks into the noise reference |
| VC_LINUX | `IaaVc_SetConfig` called again | leaks the stream of the call before |
| libmi_sed | whole library (glibc set) | built with headers before iford's: MI_SYS_BufInfo_t is 264 bytes, today 624, so MI_SYS_ChnOutputPortGetBuf writes past the buffer on the worker's stack (motion detection); the VDF, VENC and mutex types differ in size too. MI_VENC_SetSmartDetInfo is not in iford's libmi_venc: the library cannot be loaded with all symbols bound (build with iford's headers) |
| libmi_sed | `_MI_SED_BindYUVtoVDF` | `num & (den << 16)` for `num | (den << 16)`: the frame rate given to MI_SYS_BindChnPort is 0 |
| libmi_sed | `MI_SED_DestroyChn` | joins the worker while it holds the channel lock, the motion worker takes the same lock: can wait for ever |
| libmi_sed | `MI_SED_AttachToVencChn` | channel 0 to 7 of the target list is set to -1 only in the first init: after a channel is destroyed (or its creation failed) its list is 0, so it drives encoder channel 0 and the list is full |
| libgdl | `MI_GDL_MapPtzCenter2Wac` | the stride of both images is not used: an image with padding is read shifted |
| libmi_vpe | `MI_VPE_CreateChannel` | starts the user-space 3A also when the kernel refused the channel |
| libmi_vpe | `MI_VPE_GetChannelRegionLuma` | the number of regions is not checked: more than 4 write over the stack |
| libmi_vpe | `MI_VPE_LDCSetViewConfig` | a failed Alloc_IspDataBuf is ignored: memcpy to a null pointer |
| libmi_gfx | `MI_GFX_BitBlit` | built with an older header: MI_GFX_Opt_t has 84 bytes, 88 in iford's header, and the colour numbers differ (build with iford's header) |
| libmi_vdec | all channel calls | the channel number is not checked: 33 and more write behind the framing table |
| libmi_vdec | `MI_VDEC_CreateChn` | the codec of the framing data is stored only when its buffer is first allocated: a channel made again with another codec keeps the old one. The buffer is never freed |
| libmi_vdec | `_MI_VDEC_ForceToPanic` | endless loop on purpose when the 512 KB buffer is full or no frame is found: a bad stream stops the program |
| libmi_vdec | `get_next_frame_start_position` | reads past the end of very short data; of H.265 only IDR_W_RADL and TRAIL_R count as slices, other streams are not split |
| libmi_jpd | `MI_JPD_DestroyChn` | the mutex is destroyed also when the kernel refuses; the mapped address is not cleared, a second call unmaps it again |
| libmi_hdmi | `_MI_HDMI_ParseEdidBlock1` | detailed timings of the extension are read 128 bytes too far (block 2 instead of block 1), and their count is (256 - offset) / 18: up to 13 descriptors of zeros or of another block. The timings of the extension are never found |
| libmi_hdmi | `_MI_HDMI_ParseEdidBlock1` | the position in the data blocks is 8 bits wide: a block that crosses the end of the EDID wraps to its start and can loop without end (seen in the test). A screen with a wrong EDID can hang the caller |
| libmi_hdmi | `_MI_HDMI_PraseEdid` | block 1 is parsed also when the EDID says there is none: for a DVI screen the call returns an error (the fields of block 0 are filled) |
| libmi_hdmi | `_MI_HDMI_ParseAudioDataBlock` | else-if chain: of the sample rates of one audio format only the lowest is reported; the PCM channel count is the raw value, one too small |
| libmi_hdmi | `_MI_HDMI_ParseVendorSpecDataBlock` | the interlaced audio latency is written over the interlaced video latency; bytes 9 to 11 are read without a look at the length |
| libmi_hdmi | format tables | formats without a MI timing are stored as abVideoFmtSupported[E_MI_HDMI_TIMING_MAX], which is the next field, bSupportYCbCr444 (47 timings in this build, 64 in iford's header) |
| libmi_hdmi | `mi_hdmi_process` | when the first MI_HDMI_GetAttr fails the first state is whatever was on the stack. DeInit does not wait for the thread: DeInit and Init within 500 ms leave two threads |
| libKWS_LINUX | `IaaKws_SetConfig` | a second call on the same handle makes new sound activity, FFT, filter bank, decoder and network objects and loses the old ones |
| libKWS_LINUX | `IaaKws_SetConfig` | a damaged graph file ends the process (CHECK), a damaged dictionary crashes at the first result; for files that are missing ours returns -1 |
| libKWS_LINUX | `IaaKws_ResetConfig` | the new mode and threshold of the sound activity detection do not reach its object, they work only after a new `IaaKws_SetConfig` |
| libKWS_LINUX | `IaaKws_Free` | without `IaaKws_SetConfig` before it the pointers are not set: crash |
| libKWS_LINUX | `ProcessBlank` (WeNet) | `std::locale("")` throws when LANG or LC_ALL names a locale the C library lacks (musl knows only C): the process ends at the first result. Upstream code, the same in SigmaStar's; until then start the program without LANG |

## Fixed

The shared sources already avoid these crashes and wrong results; the fixes are active on iford too.

| Library | Function | What happened |
|---|---|---|
| ive | `Sobel`, `MagAndAng`, `Sad`, `Lbp`, `Matrix_Transform`, `BAT` | an output that the mode does not use crashed when it was NULL and the engine was used |
| sstaralgo_cls | run | the result was read after its buffer was given back |
| libKWS_LINUX | `IaaKws_SetConfig` | graph and dictionary were read once per process: a second handle with other files used the first ones |
| vdf, sed, libMD_LINUX | linking | the libraries they call were not named in the file, so they did not load alone |
| sys | `SetChnMMAConf` | a long name ran over its buffer |
| sys | `Init`, `Exit` | the lock of the device handle was created and destroyed while in use |
| ai, ao | device table | published before it was filled; 0 devices gave an empty table; a failed allocation crashed |
| ai | `SetGain`, `SetMute`, `GetGain` | more than 16 values ran over the array; the count came from the driver unchecked |
| ai | `Release`, `Disable`, `Read` | crashed on a list that was never set up; `Read` went on after a failed request and divided by zero |
| ipu | `CreateCHN` | crashed after a failed allocation; model size, tensor counts, dimensions and offsets were not checked; a short model file was taken |
| ipu | `PutInputTensors2`, `PutOutputTensors2`, `DupCHN`, tensor sync | counts and channel numbers were not checked |
| isp | `GENERAL_Set/GetIspApiData`, `RegisterIspApiAgent` | table index not checked |
| isp | `ApiExecuteCmd` | more than 6 parameters ran over the stack |
| isp | `LoadBinFile`, `LoadCaliData` | endless loop on a wrong key; lengths and file size not checked; the file stayed open after a failed allocation |
| isp | `LoadPortZoomTable` | freed its buffer twice when the mapping failed |
| cus3a | all entry points | device and channel not checked; algorithms released or initialised without their own lock; statistics buffers leaked when a later step failed; a failed allocation crashed |
| iqserver | UART | the shell on the serial port was stopped while the server used the port, and never went on |
| iqserver | `SetIQDataPath`, chip name | text ran over 32 bytes |
| iqserver | `GetJpeg` | more than 2 packs ran over the stack; the channel stayed bound when `GetFd` failed |
| iqserver | raw, ISP and SCL captures | NULL address or size 0 was taken; a raw count of 0 crashed |
| iqserver | `SetApi`, `GetApi`, custom commands | parameter counts, offsets, lengths and answer size not checked |
| iqserver | `PutVpe` | a frame size of 0 divided by zero |
| iqserver | USB | negative length, use before open, short commands and answers past the buffer |
| ispalgo | AWB `FWST` width, run period, `GetBlendValue` | a value of 0 divided by zero |
| ispalgo | `isEffectStatisEnough`, `WDRCurve16To12` | read past their tables |
| ispalgo | HDR ratio setters, exposure tables | point counts of 0 or above 16 divided by zero or ran over the table |
| ispalgo | `AE_InitParameters` | two allocations were not checked |
| ispalgo | `pAE_SetNthWin`, `pAE_CalHistogram`, `AECalHistEntropy` | 0 columns, rows, bins or a ratio of 0 divided by zero |
| ispalgo | `pAF_SetAccWeight` | more than 16 columns or rows ran over the array |
| ispalgo | `AF_Acc_UpdateOneValue`, `AF_Acc_CheckUnstable`, `AF_CalcAccRatio` | weights or sharpness of 0 divided by zero |
| ispalgo | `Get_Color_Ratio`, `Calc_STDEV_Power`, `Check_Shading_Performance` | an all-zero picture divided by zero |
| ispalgo | `GetPlainVeryShortExpTbl`, F-number getters | returned uninitialised bytes |
| venc | `GetStream`, `DestroyChn` | a channel destroyed while another thread waited for its stream: the record was freed with its lock and the thread crashed; ours ends the wait with MI_ERR_VENC_UNEXIST |
| venc | `DestroyChn` | freed the channel record even when the driver answered "busy", so the call could not be repeated |
| venc | `FreeCustomMap` | destroyed the lock of a channel in use |
| ive | `AllocateBuffer`, `AllocateImage` | a name of more than 31 characters ran over the stack |
| ive | `Integ`, `LineFilterHor`, `LkOpticalFlow`, `EqualizeHist`, `Gmm`, `CannyHysEdge`, `CannyEdge` | the CPU versions ignored the row length |
| ive | `Filter`, `Sobel`, `MagAndAng`, `Csc`, `Lbp` | the CPU versions used the row length of another picture |
| ive | `MedianFilter`, `Filter` | packed colour was filtered for a third of the picture only |
| ive | `CannyEdge` | ran over its list; ours returns "no memory" |
| ive | `LkOpticalFlow`, `Shift_Detector`, `Gmm`, `Resize` | read or wrote outside very small or unequal pictures; ours refuses them |
| ive | `And`, `Or`, `Xor`, `Hist`, `Integ`, `OrdStatFilter`, `Image_Dot` | the priority given to the engine was uninitialised; ours is the default |
| APC_LINUX | `IaaApc_SetAgcReadFromJson`, `IaaAgc_SetAgcReadFromJson` | wrote `compressionRatioArrayMidOutput` into the array of `MidInput` and left the array for `MidOutput` unset; ours fills both |
| APC_LINUX | `IaaApc_FilterDesignReadFromJson`, `IaaEq_FilterDesignReadFromJson` | switched all filters off before each filter of the list, so only the last one stayed on; more than ten filters wrote past the table |
| APC_LINUX | the readers of JSON files | parsed the caller's old buffer and closed an unset file number when the file could not be opened; a list for a single value wrote past it; leaked the parsed text on errors |
| APC_LINUX | `IaaEq_*` | crashed with a buffer that was never initialised; `IaaApc_EnableAutoSmooth` and the filter design crashed without a buffer for that part |
| SSL_2MIC_LINUX, SSL_4MIC_LINUX | `bf_mode` 1 | the delay is one sample off and ends at the first entries of its cost table for most sounds; ours finds the shift with the smallest difference |
| SSL_4MIC_LINUX | `IaaSsl_Set_ArbitraryShape` | with a microphone left of the first one the largest delay is stored negative, so every sound is refused; a line of microphones that is not parallel to the x axis is measured by its x part only, a vertical one divides by zero. Ours measures the distance |
| SSL_4MIC_LINUX, SSL_2MIC_LINUX | `IaaSsl_ApplyDigitalGain` | wrapped on overflow; ours stops at the largest value |
| SSL_4MIC_LINUX, SSL_2MIC_LINUX | `IaaSsl_Reset_Mapping` | crashed with a NULL handle |
| BF_2MIC_LINUX, BF_4MIC_LINUX | `IaaBf_Run`, mode 3 | a bin without any cross power gives NaN in the smoothed coherence; from then on the output is silent until the next `IaaBf_Reset`. Reached with a clipped signal; ours has a floor under the root |
| BF_2MIC_LINUX, BF_4MIC_LINUX | `IaaBf_Run` | the output wrapped on overflow; ours stops at the largest value |
| BF_2MIC_LINUX, BF_4MIC_LINUX | `IaaBf_SetMode` | mode 4 is refused but still takes effect in `IaaBf_Run`; ours keeps the mode before |
| BF_2MIC_LINUX, BF_4MIC_LINUX | `IaaBf_GetAPIVersion` | crashed with NULL |
| BF_2MIC_LINUX, BF_4MIC_LINUX | loading | needs an executable stack; ours does not |
| MIX_LINUX | `IaaMix_GetConfig` | crashed with NULL |
| MIX_LINUX | dump files | written and closed while not open |
| EQ_LINUX | all functions | the same code as the equalizer inside APC_LINUX, with the same faults: `IaaEq_FilterApply` had no effect, `user_mode` 0 kept the table of an earlier user mode, crash with NULL configurations or a buffer that was never initialised |
| dummy | `MI_DUMMY_*` | crashed with NULL; the name of the private heap was copied without an end |
| vdisp | `MI_VDISP_*` with a pointer argument | crashed with NULL |
| vdf | `MI_VDF_Init` | leaked its dump buffer when the device could not be registered |
| vdf | dump of pictures | after a partial write the whole buffer was written again |
| fbc_decode | decoder | crashed with NULL; wrote past the end of a row when the width is not a multiple of 8. SigmaStar's library also needs libstdc++ without naming it |
| ANR_LINUX | `Config` with `farfieldDelta1` to `3` | 129 values were written into arrays of 128 |
| ANR_LINUX | `Run` | the output wrapped on overflow; ours stops at the largest value |
| ANR_LINUX | JSON file | unchecked open |
| AEC_LINUX | second far-end channel | was ignored, and the average with two microphones mixed old samples in twice |
| AEC_LINUX | echo suppression at 32 and 48 kHz | the smoothing factor was whatever the caller left in a register. Ours uses the 16 kHz value |
| AEC_LINUX | `Reset` | ignored the sample rate |
| AED_LINUX | `GetResult`, `RunLsd`, `Run`, `SetSampleRate`, detector, noise reduction | the AED_LINUX rows of [infinity6c-library-bugs.md](infinity6c-library-bugs.md) all apply: blocked before the first `Run`, one state for all handles, writes past its buffer at 48 kHz, ends the process on a wrong point number, leaks, leaves out the 4 kHz band |
| MD_LINUX | `Preproc`, `CCL`, `Init`, learning rate, object limit | as in [infinity6c-library-bugs.md](infinity6c-library-bugs.md). Light switch detection is refused on iford |
| OD_LINUX | `Run`, `Init`, `ExcludeSceneChange`, sensitivity 1 to 4, 1x1 grid, `M` of 128 or more | as in [infinity6c-library-bugs.md](infinity6c-library-bugs.md) |
| VG_LINUX | `Run` | one of ten large objects was dropped; tables could overflow |
| VG_LINUX | check for a polygon that crosses itself | ignored the last edge and refused some simple polygons |
| VG_LINUX | `Uninit` before the training ends | leaked |
| SED_LINUX | `IaaSed_Run` in `IAA_ROBUST_MODE` | crashed after a refused `IaaSed_SetConfig` that followed more runs than the window has |
| SED_LINUX | class after the second | was compared with the bytes behind the two thresholds, a pointer read as a number. Ours takes 0 |
| VAD100_LINUX | `IaaVad_SetConfig` in mode 1 | the flag that selects a symmetric window is never set: the window depends on what the stack held before. Ours takes 0 (periodic window) |
| libgdl | `MI_GDL_GenWac2PtzMatrix` | the two mallocs are not checked; ours needs none |
| libgdl | SigmaStar's shared library | linked with -Ofast: loading it switches the calling thread to flush-to-zero arithmetic. Ours does not |
| iqserver | raw capture with HDR, single picture and stream | the first buffer stayed mapped when the second could not be allocated |
| ldc | `MI_LDC_AllocLdcImplBuf`, `MI_LDC_DupMmaBuf`, `MI_LDC_AllocMmaBuf` | after a failed mapping the address in the caller's record was unmapped: that of an older buffer, or one that was never set; after a failed cache flush `MI_LDC_DupMmaBuf` left the address of the freed buffer in the record |
| sstaralgo_hseg, sstaralgo_fr | model path | a shorter path after a longer one kept the end of the old one, so the wrong file was opened; a failed allocation crashed |
| libKWS_LINUX | `IaaKws_Init` | the handle was lost when the parameter was a null pointer; more than 100 keywords wrote behind the threshold table, ours returns NULL |
| libKWS_LINUX | `IaaKws_SetConfig` | a failed start of the network was reported as 0 and left its channel and device open, `IaaKws_Run` and `IaaKws_Free` then crashed; ours returns -1 and both calls are safe |
| libKWS_LINUX | model file | number and sizes of the tensors were not checked against the fixed ones, another model was read and written past its buffers; `IaaKws_SetConfig` returns -1 |
| libKWS_LINUX | `kws_ipu_run` | after a failed run of the network the old output was decoded again and could report a keyword; ours drops the phrase and goes on with the next one |
| ldc | `MI_LDC_SetChnDISAttr` | a failure looped for ever with the channel lock held (unsigned index `>= 0`); ours undoes the views and returns the error |
| ldc | calibration files | the counts and sizes in them were not checked: a damaged or cut-off file was read past its end and written past the curve tables. Ours refuses such a file |
| ldc | calib.cal | the count in the file header was the read length into a 1152-byte stack buffer |
| ldc | configuration files | a path of 512 characters wrote its end one byte behind the name; a `path_name` in the JSON that is no string crashed; the parsed JSON leaked on errors |
| ldc | `_MI_LDC_QueryChannelShareData`, `MI_LDC_CreateChannel` | a failure freed the channel but left the pointer: use after free |
| ldc | `_LDC_DISALGO_GYRO_Register` | a failure freed the gyro device but left the pointer: later freed twice |
| ldc | `LDC_EPTZ_LdcParaConfig` with an empty output | freed a pointer before it was set |
| sstaralgo_cls, ovseg, ovcls | `getIniKeyString` | a value longer than 256 bytes overflowed the buffer; the value kept its line end, so the dump folder was found only when the entry was the last line of the file |
| sstaralgo_cls | set-up | a failed description left the channel open |
| sstaralgo_ovseg | `RunDet` | room for one box only on the stack, now for 100 |
| sstaralgo_hgr | `ALGO_HGR_HandPoseRecognition` | a failed pose model was ignored and the caller's uninitialised pointer used; ours returns 3 |
| sstaralgo_det | `MI_IPU_GetOutputTensors` | a failure was ignored: NULL tensors, crash |
| sstaralgo_det | output format that is not supported | number printed with %s: crash |
| sstaralgo_det | failed device or model load | the lock stayed taken, the next call hung; a failed mmap was compared with NULL; a model file that was cut off was read past its end |
| sstaralgo_ovcls | text database | one from a file set the size of the image database, so its texts were never found; adding to a full one moved by the size of the image database: heap overflow when that is larger |
| sstaralgo_ovcls | long texts | more than 50 tokens overflowed the heap, a label or prompt of 256 bytes or more the result string; both are cut |
| sstaralgo_ovcls | database file | a size that is no multiple of 4096 overflowed the matrix, a label file shorter than the database was read past its end (the missing labels are empty in ours); the file was not closed after a read error |
| sstaralgo_ovcls | missing label file, failed MMA/mmap/device | ended the whole program; ours returns 11 or 4 |
| sstaralgo_ovcls | search in an empty database, failed run | crash; ours returns 5 |
| sstaralgo_fr | `ALGO_FR_Attr` after a failed run of the attribute net | read the results through a pointer that was never set |
| sstaralgo_fr | `ALGO_FR_BatchFeatureCompare` after `...CompareV2` | V2 left the caller's buffers as the tensors of the net and the next plain compare wrote into them, also when they were freed |
| SSL100_LINUX | `IaaSsl_SetConfig` with `sslResolution` 0 | was accepted, `IaaSsl_Run` then never ended; ours returns the code of a wrong resolution |
| SSL100_LINUX, BF100_LINUX | `IaaSsl_Init`, `IaaBf_Init` | `micNum` was not checked: a number above the limit wrote past the coordinates; ours returns NULL |
| SSL100_LINUX, BF100_LINUX, SE_LINUX | `SetConfig` | a second call leaked the objects of the first |
| BF100_LINUX | `IaaBf_Free` | the dump file (`ALGO_BF_DUMP_PATH`) was never closed |
| SE_LINUX | `IaaSe_GetConfig` with noise type 3 | read past the three names it prints |
| SE_LINUX | `IaaSe_Free` without `IaaSe_SetConfig` | freed pointers that were never set |
| libgdl | `MI_GDL_MapPtzCenter2Wac` | went on with an image of width or height 0; ours returns the code of a wrong parameter |
| libKWS_LINUX | `IaaKws_SetConfig` | a model that cannot be read or a device that cannot be made threw std::runtime_error through the C interface and ended a C program; ours returns -1 |
