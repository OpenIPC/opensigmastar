# Infinity6c: bugs found in SigmaStar's user-space libraries

Found while rebuilding the libraries of 2024-06-18 from source
(`userspace/infinity6c`). Exports, structures and ioctls are unchanged. The
fixes ran in qemu-bench or were compared with SigmaStar's code in an emulator;
[infinity6c.md](infinity6c.md#on-a-camera) says what ran on a camera. The bugs of the kernel module are in
[infinity6c-vendor-bugs.md](infinity6c-vendor-bugs.md).

"Kept" lists what is still there. In most cases nothing says what the right
result is, or the driver or a public structure sets the limit. In the others a
fix would change what a correct program sees today.

## Fixed

| Library | Function | What happened |
|---------|----------|---------------|
| sys | every call before `MI_SYS_Init` | waited forever for a lock that was not created yet |
| sys | `MI_SYS_Init`, `MI_SYS_Exit` | created and destroyed the lock while other threads or libraries could be using it |
| sys | `MI_SYS_SetChnMMAConf` | the heap name was copied without a limit |
| sys | `MI_SYS_ConfigPrivateMMAPool` | accepted output port 32, one too many |
| shadow | thread start | the address of the thread handle was passed instead of the handle, so the name was never set |
| shadow | exit call | gave a length of 24 bytes for a 4-byte object |
| shadow | `MI_SHADOW_DisableInputPort` | waited without end on a busy port; ours returns `MI_ERR_SHADOW_BUSY` after 1000 tries |
| venc | `MI_VENC_FreeCustomMap` | destroyed the lock of a channel still in use; the next custom map call failed |
| venc | `MI_VENC_AllocCustomMap` | when the second buffer could not be mapped, the first stayed mapped and the next call reported success |
| venc | `MI_VENC_FreeCustomMap` | returned "undefined" when nothing was allocated; ours returns success |
| vdec | `MI_VDEC_GetUserData` | gave all channels one buffer; ours has one for each channel and refuses channels outside 0 to 32 |
| venc, isp, scl, ldc, vdec | destroying a device | reported success when the driver refused and no device was left |
| ai, ao | `GetI2SConfig` | sent the set command, so it never returned the settings and could change them |
| ai | `SetGain`, `SetMute` | more than 8 values overflowed the stack |
| ai | `Read` | false "buffer lost" warnings; a division by zero and a lost buffer when the buffer information call failed |
| ai | `EnableChnGroup` | reported success without a file descriptor for the channel, so every `Read` failed |
| ai | `DisableChnGroup` | buffers that were read but not released stayed with the kernel until the process ended; with all of them held, `Read` got no more data after the next `EnableChnGroup`. Tested in QEMU only |
| ai | `DisableChnGroup`, dump files | leaked list entries and files, closed files that were not open |
| ai | `Read` | held the channel lock while waiting, so `ReleaseData` and `DisableChnGroup` waited too, maybe for ever. In ours `DisableChnGroup` ends the wait and `Read` returns `MI_AI_ERR_NOT_ENABLED` |
| ai | `EnableChnGroup` | a second call lost the buffers held |
| ai, ao | first call | cleared only part of its data, overflowed the heap when the chip reports no device, and was not safe from two threads |
| ao | `Write` | divided by zero for an unknown format or rate; the wait time overflowed above 4294 bytes |
| ao | `SetMute` | always failed on a second SoC |
| ao | `GetTimestamp` | ignored a failed clock call |
| ao | `Close` | unmapped the buffer while `Write` in another thread still copied, which crashed |
| cam_os | `CamOsThreadCreate` | returned a handle when the thread could not be created |
| cam_os | `CamOsPrintString` | used the text as a format |
| cam_os | timers, delayed work | did nothing; ours run on one thread that starts with the first timer |
| cam_os | work queue | had no lock, so two threads could take one slot; a cancelled work could stop the queue |
| cam_os | `CamOsWorkQueueCreate` | reported success when its thread could not start or memory ran out |
| cam_os | `CamOsTsemTimedDown`, `CamOsTsemDown` | a signal ended the wait, which also stopped the thread of a work queue for good |
| cam_os | `CamOsMemFlush`, `CamOsMemInvalidate` | did nothing; ours call `MI_SYS_FlushInvCache` when the program uses `libmi_sys` |
| cam_os | `CamOsMemVirtToPhys` | did nothing; ours reads `/proc/self/pagemap`, which needs root, and returns 0 when it cannot |
| cam_os | `CamOsMutexTryLock` | returned a general error for a taken mutex instead of `CAM_OS_RESOURCE_BUSY` |
| cam_fs | `CamFsOpen` | reported success when the file could not be opened |
| ipu | `CreateCHN` | a model with more than 60 tensors or 10 dimensions overflowed the heap |
| ipu | `CreateCHN` | tensor tables and names outside the model file were read |
| ipu | private buffers | a failed allocation was used and released twice |
| ipu | `PutInputTensors2`, `PutOutputTensors2` | the batch number was not checked |
| ipu | default memory reader | the offset was added to the wrong side of the copy |
| ipu | loading a model | accepted a file that ends early |
| ipu | `CreateDevice` | went on after a driver error |
| ipu | `CreateCHNWithUserMem` | left the model mapped when a device was not open; not possible on this chip, which has one device |
| vdf | `GetChnAttr` | kept both locks when the algorithm library failed, so the next call hung |
| vdf | `SetChnAttr` (virtual gate) | took the result size from the caller, which could overflow the result buffer |
| vdf | `CreateChn`, `Init` | leaked a handle and a buffer on errors |
| vdf | dump commands | path copied without a limit; endless loop when the file could not be written |
| vdf | `SetChnAttr` | reported success when the algorithm library refused the parameters; ours returns `MI_ERR_VDF_ILLEGAL_PARAM` |
| vdf | motion detection | delivered a result after a failed run; ours drops the frame. In the SAD and frame difference modes the result comes from a later call, so there only a failure of that call drops it |
| isp | loading tuning and calibration files | a damaged file crashed the program or never ended |
| isp | `IQ_ApiExecuteCmd` | more than 6 parameters overflowed a buffer |
| isp | `Free_IQDataBuf` | gave a 4-byte object to an 8-byte call |
| isp | `GENERAL_SetIspApiData`, `GENERAL_GetIspApiData` | the table index was not checked |
| isp | 104 functions behind `MI_ISP_IQ_ApiCmdLoadBinFile`, `MI_ISP_IQ_ApiReset` | used a NULL pointer when memory ran out; ours return `MI_ERR_ISP_NOMEM` |
| isp | `MI_ISP_IQ_SetDayNightDetection`, `MI_ISP_IQ_QueryDayNightInfo` | reported success when only one of the two parts failed |
| iqserver | `SetApi`, `GetApi`, `SetIQDataPath`, serial commands | requests with wrong lengths or too many parameters overflowed buffers |
| iqserver | `GetApi`, custom command | a wrong parameter count or length made the server read past the request |
| iqserver | `GetJpeg`, `GetISPOutput`, `GetSCLOutput` | left encoder channels and ports open after errors |
| iqserver | raw pictures | a count of 0 ran until the memory was used up |
| iqserver | raw, ISP and scaler pictures | if the tool was gone before the answer, the first picture and the list behind it were never returned; after a failed series the first picture stayed and was mixed into the next answer |
| iqserver | `mst_NoBlock_Send` | a tuning tool that disconnected during an answer ended the program with SIGPIPE |
| iqserver | `GetApi` | did not check the size of the answer against its 50 KB buffer |
| cus3a | `CUS3A_Enable...`, `CUS3A_RegInterface...` | a channel number above 7 wrote past a table |
| cus3a | exposure start, focus, release | unchecked allocation, NULL pointer and index used before its check |
| cus3a | statistics of a group of cameras | every camera wrote to the first entry, and the algorithm read entries that were never allocated |
| cus3a | start of exposure and white balance | without a tuning file both were started with a NULL handle, and reading their parameters crashed the program; ours prints a message and does not start them |
| ispalgo | setting an exposure table | a table with an F-number of 0 divided by zero and ended the program; ours refuses it, like a gain of 0 |
| ispalgo | loading a tuning file | read 8 bytes past a file that is too short, and leaked memory when it was refused |
| ispalgo | several exposure, white balance and focus functions | divisions by zero at 0 fps and for empty statistics |
| ispalgo | `pAE_SetPlainExpTbl`, `pAF_SetAccWeight`, `AE_CombineMultiDevice` | more than 16 points or windows, or too many devices, wrote past a buffer |
| ispalgo | exposure getters | returned uninitialised values in part of the result |
| ispalgo | short exposure of HDR, shutter-first mode | used the length of the long exposure's table. **The exposure differs when the tables have different lengths** |
| ispalgo | `pAWB_MixDaylightGain` | divided by zero when no pixel was counted for the two strongest lights |
| ispalgo | `pAWB_CombineMultiDevice` | did not start each average from 0; no library calls it |
| MD_LINUX | `MI_MD_Preproc` | with a region size set, cleared the wrong blocks or crashed; ours drops the small objects, so its results differ from SigmaStar's. It returned success when the comparison failed. It also leaked 3 KB per call and divided by an alignment of 0 |
| MD_LINUX | light switch detection | freed one buffer twice and freed the caller's buffer |
| MD_LINUX | `MI_MD_Init` | leaked on errors; a colour setting other than 1, a window outside the picture or an odd pixel count corrupted memory |
| MD_LINUX | `MI_MD_CCL` | never ended with a step of 0, read outside the map when it is one block wide or high, and crashed when called before `MI_MD_Run` |
| MD_LINUX | several | data shared between handles, missing lock and NULL checks in `MI_MD_SetParam` |
| MD_LINUX | light switch detection | returned an error once it found objects, used a buffer that nobody filled, swapped block width and height, and did not work in the SAD and frame difference modes |
| MD_LINUX | learning rate in the SAD and frame difference modes | only the low byte counted; in SAD mode a low byte below 20 made every run fail. **Rates above 255 now count as 255**; 0 keeps the background as it is |
| MD_LINUX | object limit | was ignored. **Now only the largest objects are reported**; 0 means no limit |
| MD_LINUX | light switch detection opened while the program runs | compared with a picture that was never stored, so changes of light were reported as objects. The first frame is stored now |
| MD_LINUX | pictures of more than 255 blocks in a row or column | the block count was kept in 8 bits: wrong boxes, no objects, or an error. This began at 1024 pixels with 4x4 blocks and at 2048 with 8x8. `MI_MD_GetMBResult` now gives every block, width by height, so its buffer must be that large. `MI_MD_CCL` returns an error above 720 by 640 blocks, the limit of its labelling |
| OD_LINUX | `MI_OD_Run` | failed when the row length differs from the width; ignored errors of the image engine; small pictures were written outside their buffer |
| OD_LINUX | `MI_OD_Run` | a still scene raised alarms with `M` of 128 or more, and with a 1x1 grid |
| OD_LINUX | `MI_OD_Init`, `MI_OD_ExcludeSceneChange` | leaked; a window outside the picture was accepted; a block size or duration of 0 divided by zero |
| OD_LINUX | `MI_OD_Run` at sensitivity 1 to 4 | on small pictures a still scene raised alarms, and an alarm could stay for good |
| VG_LINUX | `MI_VG_Run` | wrong boxes for objects beyond 999 pixels; one of ten large objects was dropped; three tables could overflow |
| VG_LINUX | `MI_VG_SetPolygonRegionAndDir` | returned 0x31C1 for a bad polygon instead of `MI_VG_RET_INVALID_POLYGON_REGION_COORDINATE` |
| VG_LINUX | loading | needs `MI_MVE_*` functions that SigmaStar's does not name a library for; ours links `libmi_ive` |
| VG_LINUX | check for a polygon that crosses itself | ignored the last edge and found only some crossings; refused some simple polygons |
| ive | all operations | a negative handle damaged another handle; destroying a handle before any was created blocked the next call; NULL arguments crashed; the call counter leaked on errors |
| ive, MD_LINUX | pictures wider or higher than 2048 | the hardware unit counts sizes in 11 bits, so its result was wrong; SAD with 8x8 or 16x16 blocks at a width of 2048 stopped the unit. Ours computes these on the CPU |
| ive | `Add`, `Resize`, `Gmm`, `Shift_Detector`, `LkOpticalFlow` | wrote or read outside pictures of unequal or very small size; ours refuses them or handles them. `LkOpticalFlow` also leaked on every call |
| ive | `Filter`, `Sobel`, `MagAndAng`, `Csc`, `Lbp` | used the row length of another picture; packed colour was filtered for a third of the picture only |
| ive | `Destroy` | released a handle while a call on it was running; ours returns "busy" |
| ive | `Hist` | wrote 1024 bytes into a buffer that was given as smaller |
| ive | `Integ` | ignored the row length, so sums are wrong unless rows have no gaps. **Ours uses the row length of the output**, which differs when it is larger than the width |
| ive | `FilterAndCsc` | hid errors and converted unset memory |
| ive | `Ccl`, `CannyEdge`, `LineFilter` | endless loop with a step of 0; stack and buffer overflows |
| ive | `YUV420Pto444` and others | need functions of the Simd library that nothing in the SDK provides, and crash when they reach them |
| ive | `LineFilterHor`, `LkOpticalFlow`, `EqualizeHist`, `Gmm` | ignored the row length |
| ive | `Gmm` | did not check the size of its model memory and did not clear it. **Ours refuses memory that is too small** (size 0 means unknown) |
| SRC_LINUX | `Run`, dump | overlapping copy; stayed busy after a dump error; dump files closed twice |
| AEC_LINUX | echo suppression | read its smoothing table out of bounds at 32 and 48 kHz. **Ours uses the 16 kHz value, so the sound differs there** |
| AEC_LINUX | `Reset` | ignored the sample rate and kept old data of the second channel |
| AEC_LINUX | second far-end channel | was ignored, so the echo of the right speaker stayed. The average with two microphones mixed old samples in twice |
| AGC_LINUX | mode 2 | wrote past the application's buffer with 32 or 64 points |
| AGC_LINUX, APC_LINUX | compression curve | more than 20 points overflowed; two equal points divided by zero |
| AGC_LINUX | mode 1 | did nothing with 32 or 64 points |
| AGC_LINUX | mode 2 | never lowered the gain when `attack_time` is above `release_time` |
| ANR_LINUX | `Config`, `Run` | no NULL checks; bands outside the range wrote past tables; stayed busy after an error |
| ANR_LINUX | JSON file | unchecked open, file left open, text not terminated |
| ANR_LINUX, APC_LINUX | modes 1 to 4 | the test for a silent frame read one band too many, so the first silent frame changed the noise estimate |
| ANR_LINUX, APC_LINUX | modes 1 to 4 | after a silent first frame the sound stayed muted until the next update, one frame or two. It now passes unchanged, as in WebRTC |
| APC_LINUX | `IaaEq_FilterApply` | had no effect |
| APC_LINUX | `IaaApc_GetNrEqResult` | returned zeros |
| APC_LINUX | equalizer | failed after a reset; its dump made `Run` fail or spoiled the sound |
| APC_LINUX | mode 0 with a reference signal | played the reference on skipped frames |
| APC_LINUX | equalizer with `user_mode` 0 | muted the sound or kept the table of an earlier user mode; ours is flat |
| AED_LINUX | `IaaAed_GetResult` | called before the first `Run`, blocked the detector for good |
| AED_LINUX | detector | one state for all handles, so two handles disturbed each other |
| AED_LINUX | `IaaAed_RunLsd` | at 48 kHz wrote past its buffer and could crash |
| AED_LINUX | `IaaAed_Run` | a wrong point number, or a call after `Release`, ended the whole process |
| AED_LINUX | `IaaAed_SetSampleRate` | leaked memory on every call |
| AED_LINUX | `IaaAed_SetSampleRate` | with `AUDIO_SRC_DUMP=1` and a folder in `AUDIO_DUMP_PATH` that does not exist, crashed in the first `Run` |
| ANR_LINUX, APC_LINUX | `AUDIO_SRC_DUMP=1` | created two recordings of the sample rate conversion that always stayed empty. Ours leaves this out; AED_LINUX and SRC_LINUX do record |
| SSL_4MIC_LINUX | `IaaSsl_Run` | wrote past its cost table at 48 kHz with microphones 5 cm apart |
| SSL_2MIC_LINUX, SSL_4MIC_LINUX | `IaaSsl_Get_Direction` | read outside the correlation; divided by zero without a reliable pair of microphones |
| AED_LINUX | `IaaAed_GetResult` | crashed on a NULL result |
| AED_LINUX | noise reduction | left out the 4 kHz band. The scores move slightly |
| AED_LINUX | noise reduction | muted one block after a silent first block. It now passes unchanged, as in WebRTC |
| BF_2MIC_LINUX, BF_4MIC_LINUX | `IaaVad_Run` | frames above 128 points damaged its state; ours takes up to 480 |
| SSL and BF, all | all | crashed on NULL arguments; wrote to dump files that were not open and closed them twice |
| BF_2MIC_LINUX, BF_4MIC_LINUX | loading | needs an executable stack; ours does not |
| SSL_2MIC_LINUX, SSL_4MIC_LINUX | `bf_mode` 1 | gave nearly the same direction for every sound |
| SSL_2MIC_LINUX, SSL_4MIC_LINUX | gain and energy | the digital gain wrapped on overflow; the energy used only the first two microphones |
| SSL_2MIC_LINUX, SSL_4MIC_LINUX | `IaaSsl_ApplyDigitalGain` | counted as a `Run`, so `IaaSsl_Get_Direction` was accepted before any sound was measured |
| BF_2MIC_LINUX, BF_4MIC_LINUX | `IaaBf_Run`, `IaaBf_SetConfig` | the output wrapped on overflow; modes 2 and 4 were refused but still took effect |
| SSL and BF, all | all | stayed busy after an error until the next `Init` |
| sed | `MI_SED_CreateChn` | went on when the motion detection could not be set up; accepted sizes above 65535, which overflowed the picture buffer |
| sed | several | wrong frame rate, deadlock in `DestroyChn`, endless loop, leaks; built with the structure sizes of another chip |
| hdmi | EDID | endless loop and reads past the end on a bad EDID; reported an error without an extension block |
| hdmi | `MI_HDMI_GetSinkInfo` | reported only the lowest audio rate |
| hdmi | `MI_HDMI_GetSinkInfo` | the number of PCM channels was one too low and came from the last entry; ours gives the largest |
| hdmi | EDID | read into the next block when the length of an audio block is not a multiple of 3 |
| vpe | `CreateChannel` and others | more than 6 regions overflowed the stack; went on after a failed create |
| disp, jpd, dummy | several | `InitDev` returned a file descriptor on success; a mapping stayed after a failed destroy; uninitialised values sent to the driver |
| fbc_decode | decoding | wrote past the row when the width is not a multiple of 8 |
| g711 | decoder, encoder | quiet A-law samples decoded to 0, and the loudest µ-law samples were encoded as near silence |
| disp, dummy, fb, gyro, hdmi, jpd, mipitx, panel, pspi, vdisp, vpe | all | crashed on NULL arguments |
| detection archives | `Forward` | read 32 bytes past a buffer, and with musl crashed in about one run in seven |
| detection archives | `Get_Prob`, `Get_Feature` | wrote to buffers that were never allocated |
| detection archives | `Init_Network`, `Change_Model` | freed a bad pointer, wrote through NULL or left a changed handle when memory ran out |
| detection archives | all | refused every chip but Mercury6, stopped after 9000 pictures, and opened `/dev/mem` |
| detection archives | overlapping boxes | boxes with equal scores never suppressed each other; now the first one stays |
| detection archives | coordinates | a box larger than the picture wrapped at 16 bits |
| detection archives | ncnn, not used by the built-in networks | 8-bit convolutions with a kernel of 6 or 7 could crash; the resize of four channels used a wrong row |
| detection archives | ncnn, resize | read outside a picture 1 pixel wide; for `float` data also 1 pixel high, where the result could be wrong |
| MVE_LINUX, eptzLinux | first call | refused every chip but Mercury6 |
| eptz, eptzLinux | configuration files | used the path as a format; counts, table sizes, allocations and files were not checked |
| eptz | stitching | a map larger than its buffer overflowed; more than two frames were accepted |
| eptzLinux | configuration files | the whole file was read into 512 bytes |
| eptzLinux | `map2bin`, masks | overflowed the heap |
| eptzLinux | stitching, zoom | used the wrong structure, crashed on a NULL region, read past the zoom list |
| eptz, eptzLinux | errors | memory, files and cJSON trees were not released |
| eptz, eptzLinux | angles between 180 and 220 degrees | the table was read without the weight between its points, so the map had steps |
| eptz, eptzLinux | after a failed run | every later call was refused |
| eptzLinux | a program that asks for the size of a map and then gives up | every later call was refused |
| eptzLinux | `region_overlap_virtical_calculation` | never found the lower end of an overlap |
| eptzLinux | `find_horizontal_min_value_from_two_map`, `region_map_find_max_x`, `region_map_find_max_y` | checked the wrong map; checked one neighbour less than the matching minimum functions |
| eptz | `RSC_calculate` | ignored the centre it was given |
| eptz | reported size of a map | 16 bytes too small. A program that adds them itself still works: 16 spare zero bytes follow the map |
| eptzLinux | `mi_eptz_cjson_parse` | wrote one entry per view, beyond a caller with one entry. **It now fills only the first**; read the others with `mi_eptz_cjson_fill_eptzPara` |
| eptzLinux | `ldc_bin_write`, `ldc_bin_write_eptz` | only wrote to a file that exists, and left the end of a longer one |
| eptz, eptzLinux | `ldc_bin_write`, `ldc_bin_write_eptz` | returned success when the file could not be written, for example on a full disk |
| eptzLinux | stitching masks | read outside a view 1 pixel wide |
| mi_cv, `mi.ko` | cropped maps | read one value past the map |
| mi_cv | `MI_CV_Init` | crashed when memory ran out; the program's own release function got memory from the default allocator |
| mi_cv | `MI_CV_ParseStaticPara` | more than 14 distortion values overflowed the stack; `depth` was returned without a value |
| mi_cv, `mi.ko` | `MI_CV_GenMap`, `MI_CV_GenBIN` | leaked the first map, used a released one, divided by zero |
| mi_cv, `mi.ko` | `MI_CV_GetVersion` | wrote 33 bytes into a buffer of any size |
| mi_cv | `MI_CV_Init` | the last allocator given was used for all handles |
| mi_cv | `MI_CV_ParseStaticPara` | read past JSON text without a zero byte |
| ao | `MI_AO_GetLatency`, `MI_AO_GetIfVolume` | returned success without setting a value |
| venc | `MI_VENC_StopRecvPic` | gave up after 1 second with a busy error; the driver needs 1.3 seconds to drop a frame that stopped arriving, for example when the sensor changes its frame rate |
| venc | `MI_VENC_ReleaseStream` | released records behind the end of the frame when `u32PackCount` was larger than the number of packets, and then did not give the frame back; the stop returned "busy" and the next recording got no pictures |
| venc | `MI_VENC_DestroyChn` | destroyed the locks of the channel also when the driver was busy and kept it; trying again failed, and then waited forever |
| iqserver | custom command | a command shorter than its header with a matching wrong length still reached the custom function of the application |
| iqserver | `GetApi` | the id that makes the ISP write its picture to an address was answered too, with an address from the client: it could have any physical memory overwritten |
| iqserver | raw pictures | a frame with several planes but none for the sensor was sent with an old size and address, and its buffer stayed taken |
| iqserver | connections | the thread of a client could end before it was noted as running, and no other client was accepted after that; it read its descriptor from a variable that the next client overwrites |
| iqserver | `Close` | the shell that `Open` stopped for the serial port stayed stopped |

## Kept

- **scl:** `MI_SCL_StretchBufOsd` returns an error: the 2024 driver has no such
  command, and `MI_SCL_StretchBuf` has no field for the OSD.
- **iqserver:** port 9876 has no authentication: whoever reaches it can change
  the picture settings, read pictures and write files. Start it only on a trusted
  network.
- **ispalgo:** `pAWB_MixDaylightGain` and `pAWB_GetPreferenceGain` use only the
  weight of the strongest light source; the Mercury6 library mixes the two
  strongest. The mix changes normal pictures: with real tuning files for IMX335
  and IMX415 the blue gain moves by up to 6%, and those files were tuned without
  it.
- **ive:** `OptimalSeam`, `BGBlur` and `MatrixMultiply` only return "not supported",
  as SigmaStar's do. No header for this chip says which parameters they take.
- **AEC_LINUX:** `delay_sample` is ignored. Nothing says which signal it delays, or
  in which direction.
- **BF:** `is_dynamic` and `vote_frame` do nothing. Nothing says how the loading
  should change with time, or how the frames vote: the library's own message calls
  the second one "delay frame".
- **gyro, pspi, vpe:** they use an older ioctl layout, and the 2024 driver has no
  such modules.
- **detection archives:** the box structure has 16-bit coordinates, so in pictures
  wider or higher than 32767 a box ends there.
- **eptz:** it writes the map layout of older chips, as SigmaStar's does: a header of
  60 bytes and blocks of 5821. The driver of this chip reads 96 and 5824, so make
  maps for it with `libeptzLinux`, which writes that layout.
