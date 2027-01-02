# Infinity6B0 (Ispahan: SSC333, SSC335, SSC337): bugs found in SigmaStar's user-space libraries

Found while rebuilding the libraries from source (`userspace/infinity6b0`). The
reference is the build that OpenIPC ships for infinity6b0, and its SDK (ILS00V020).
Exports, structures and ioctls are unchanged. The checks ran in emulators or
compared the code; nothing in this list was seen on a camera.

The libraries `libmi_*`, `libcus3a`, `libispalgo` and `libcam_*` were rebuilt as
they are, bugs included, except for the crashes and hangs listed as fixed. The others (`ive`, `MD`, `OD`, `VG`, `SRC` and the audio
libraries) are new source, much of it shared with infinity6c, and most of their
bugs are fixed.

Severity:

- 1-3: crash, hang, memory corruption, wrong data in normal use, crashes and
  leaks on error paths (1: seen when SigmaStar's code ran)
- 4-6: rare settings and error paths, messages, limits, dead code

Fixed: 86 (severity 1: 16, severity 2: 29, severity 3: 30, severity 4: 11). Kept: 89 (severity 2: 10, severity 3: 20, severity 4: 44, severity 5: 11, severity 6: 4).

## Fixed

| Sev | Library | Function | What happened |
|---|---------|----------|---------------|
| 2 | common | `MI_OS_ThreadStop` | used the record of a thread that had already ended, and been freed with it |
| 4 | common | `MI_OS_ThreadCreate` | lost the record when the thread did not start |
| 2 | rgn | `MI_RGN_GetCanvasInfo`, `MI_RGN_UpdateCanvas` | a handle above 1023 was used as an index without a check |
| 3 | ive | `Resize` to a larger picture | the first pixels of each row and column were guessed from beyond the edge; on the last columns this could turn dark into white |
| 4 | panel | `MI_PANEL_DeInitDev` | returned success when the module had refused |
| 1 | ispalgo | `pAE_StrategyEX_GetCntPcntx10` | an 8-bit loop counter never reached its end with a bright threshold of 0, and the exposure thread hung |
| 2 | ive | all operations | after one timeout of the image engine every later call returned "busy" |
| 2 | ive | all operations | two threads could use one handle at the same time; sizes above 2048 were given to the engine, which counts in 11 bits. Ours has a lock and computes large pictures on the CPU |
| 3 | ive | operations with an engine step and a border step | the border was computed on stale cache contents |
| 4 | ive | invalid picture types | were accepted |
| 4 | ive | engine calls | a signal during the wait counted as an engine error |
| 3 | ive | `Gmm`, `EqualizeHist`, `LineFilterHor`, `LineFilterVer`, `LkOpticalFlow` | ignored the row length |
| 2 | ive | `Gmm` | overflowed the heap when the picture size changed; did not clear its model memory or check its size |
| 2 | ive | `Ccl` | read outside pictures of one row or one column, and checked the size of the result only after the run |
| 3 | ive | `Median_Filter` | took the row length of packed colour as bytes |
| 3 | ive | `ImageHistMatch` | flushed the wrong address, changed the pictures before an error, and used old memory for modes above 2 |
| 1 | ive | `MI_MVE_OptimalSeam` (finds the stitching line between two pictures) | read and wrote outside the pictures when they are narrower than 16 pixels, or planar with different row lengths; did not check for missing pictures or the size of the memory |
| 3 | ive | `MI_MVE_OptimalSeam` | in some pixels the difference was wrong: a colour plane that differs by 255 counted as 0 after a plane without difference, and when the width is not a multiple of 16 the last columns of planar pictures, or of any with a prior, were computed twice. Planes 0 and 1 of a planar result were left with intermediate values; ours does not touch them |
| 3 | ive | `Resize` of YUV420SP | gave the scaler half the row length of the colour plane: wrong colours |
| 3 | ive | `Lbp` | ignored the row length |
| 3 | ive | `Filter`, `FilterAndCsc` with packed colour | filtered a third of the picture only |
| 1 | ive | six CPU filters | were left out of the library; reaching them, only with padding 1 or 2 and unaligned pictures, jumped to address 0 |
| 1 | MD_LINUX | foreground mode | crashed when the window is a multiple of 8 wide and narrower than the row |
| 3 | MD_LINUX | `MI_MD_Init` in foreground mode | refused pictures of odd size |
| 1 | MD_LINUX | `MI_MD_Uninit` | freed a picture that belongs to the caller |
| 1 | MD_LINUX | `MI_MD_CCL` | read outside the block map when it is one block wide or high; crashed when called before the SAD |
| 1 | MD_LINUX | `MI_MD_GetMBResult`, `MI_MD_SetParam` | crashed when called before `MI_MD_CCL`, or with NULL |
| 3 | MD_LINUX | learning rate in SAD mode | only the low byte counted; a rate below 20 damaged the background and 0 blackened it. **Rates above 255 now count as 255**, 0 keeps the background |
| 3 | MD_LINUX | rows not a multiple of 16 long | gave errors or a wrong SAD |
| 3 | MD_LINUX | `MI_MD_Preproc` | ignored errors of the SAD and compared with a background that nobody had filled |
| 4 | MD_LINUX | several | frame counters shared by all handles; a signal counted as an engine error; 4 KB leaked; `Uninit` went on with a damaged handle |
| 1 | MD_LINUX | light switch detection | crashed on every use, or swapped block width and height, ignored the offset of the window and reported wrong boxes |
| 3 | MD_LINUX | light switch detection | had no effect in the frame difference mode; the software path compared a value 256 times too small; a restart cleared too little |
| 3 | OD_LINUX | `MI_OD_Run` with `M` of 128 or more | the sum wrapped at 16 bits and covering the camera was never detected |
| 3 | OD_LINUX | `MI_OD_Run` with a 1x1 grid | never left the learning phase |
| 3 | OD_LINUX | `MI_OD_Run` | the background was blended into nothing, so it never changed after the start |
| 3 | OD_LINUX | `MI_OD_Run` | the difference was applied twice to some columns when the width is not a multiple of 16 |
| 3 | OD_LINUX | noise margin | the expected count was not measured again inside the border, so windows at the edge raised alarms; on small pictures the border covered everything |
| 4 | OD_LINUX | background | was grown again in every period while an alarm was active |
| 4 | OD_LINUX | detection window | parts outside the picture were counted |
| 3 | OD_LINUX | counters and thresholds | shared by all handles |
| 2 | OD_LINUX | `MI_OD_Init` with a grid above 3x3 | called `exit`; ours returns NULL |
| 2 | VG_LINUX | training values, events, boxes | three tables overflowed: 15, 10 and 20 entries |
| 1 | VG_LINUX | `MI_VG_Run` with a gate narrower than a window | never ended |
| 3 | VG_LINUX | boxes | wrong for objects beyond 999 pixels; one of ten large objects was dropped |
| 3 | VG_LINUX | direction points | were cut at 179 and 319, whatever the size of the picture |
| 4 | VG_LINUX | region mode | refused regions near the edge of the picture because of points that it does not use |
| 2 | VG_LINUX | `MI_VG_Init` | a failed start freed pictures that were never allocated; some NULL checks were missing; an unexpected state called `exit` |
| 2 | SSL_LINUX | `bf_mode` 1 | more than 14 samples between the microphones overflowed an array |
| 3 | AEC_LINUX | `IaaAec_Reset` | always went on at 16000 Hz |
| 4 | AEC_LINUX | comfort noise | its position was shared by all handles |
| 2 | AEC_LINUX | echo suppression | read past its band table |
| 2 | AEC_LINUX | `IaaAec_Config` | crashed on NULL after it had printed the error |
| 1 | BF_LINUX | noise model with `noise_estimation` 1 | each noise record was written one place too far. Every twelfth one landed in the output, the weights and the sound history, and what was read back from there stayed in the model for good. See "The beamformer, measured" |
| 1 | BF_LINUX | `IaaBf_Reset` | did not start the voice detector again: speech was learnt as noise, and the vote counter ran past its table, over the tables of the transform. SigmaStar's code crashed |
| 2 | BF_LINUX | `IaaVad_Config`, `IaaVad_Init` | more than 100 voting frames or 256 points overflowed; 0 frames divided by zero. Ours refuses them |
| 4 | BF_LINUX | `IaaBf_Free` | no NULL check |
| 1 | APC_LINUX | `IaaApc_Reset` | damaged the mark of the handle, so every later `IaaApc_Run` failed |
| 2 | APC_LINUX | `IaaApc_Config`, `IaaApc_GetSpeechProb` | crashed when the part was not in the buffer |
| 3 | AED_LINUX | detector | one state for all handles, not cleared by `MI_AED_Init` |
| 2 | AED_LINUX | `MI_AED_Init` | a wrong sample rate called `exit(1)` and ended the whole program. **Ours returns NULL** |
| 4 | AED_LINUX | `MI_AED_Uninit` | leaked the buffer of the rate converter |
| 2 | AED_LINUX with APC_LINUX | loading both | both export `IaaApc_...` and `IaaAgc_...` with different frame sizes, and the library loaded second used those of the first. Ours calls its own |
| 2 | SRC_LINUX | `IaaSrc_Init` | crashed on a wrong mode; ours returns NULL |
| 2 | ispalgo | setting an exposure table | a table with an F-number of 0 divided by zero and ended the program; ours refuses it, like a gain of 0 |
| 2 | cus3a | start of exposure and white balance | without a tuning file both were started with a NULL handle, and reading their parameters crashed the program; ours prints a message and does not start them, and their settings give an error |
| 1 | iqserver | `MI_IQSERVER_SetApi`, `MI_IQSERVER_GetApi`, `MI_IQSERVER_DownloadFile` | the number of parameters, their offsets and the size came from the request unchecked: a client could overwrite the stack and the 50 KB buffer of the ISP, end the program, or get other memory of the process as the answer. Such requests get an error now |
| 2 | iqserver | custom command | the callback got the length the client declared, also when less was sent |
| 2 | iqserver | `MI_IQSERVER_SetDataPath` | a path of more than 30 characters was written behind its 32-byte buffer |
| 2 | iqserver | connections | a refused second client could take over the socket number of the first; a client that closed early could end the program (SIGPIPE); a failed thread start locked all clients out |
| 2 | iqserver | pictures | when the answer to a picture command was not sent (the tool is gone, or no frame came), the server wrote behind a global variable and called `free` on it; the frames and DMA buffers were lost and the VIF port of the raw stream stayed on |
| 3 | iqserver | `MI_IQSERVER_Open` | did not start again after `MI_IQSERVER_Close` |
| 2 | ipu | `MI_IPU_CreateDevice` | a firmware file of more than 6 MB was read behind its buffer |
| 2 | ipu | `MI_IPU_CreateCHN` | a model with more than 16 inputs or outputs was written behind the tables |
| 1 | ive | the operations on images | a missing image crashed the program; they return an error now |
| 2 | sys | `MI_SYS_SetChnMMAConf` | copied the heap name without a limit and overflowed the stack; a name that is too long gets an error now |
| 2 | vpe | `MI_VPE_GetChannelRegionLuma` | more than 6 regions overflowed the stack; they get an error now |
| 1 | iqserver, isp | channel of a request | the client could select any channel, which `libmi_isp` used as an index into a table of functions: one packet ended the program or called a wild address. Only channels below 8 are taken |
| 2 | iqserver | reading API 0x2e14 by number | the picture engine wrote to the address that the client sent; refused now, the commands that fetch a picture work as before |
| 3 | iqserver | raw pictures without a sensor | the size of the picture was never set, and memory for any size was asked for; an error now |
| 3 | ai | `MI_AI_GetFrame` | kept its locks while it waited for a frame: the channel could not be stopped until one came |
| 3 | iqserver | `MI_IQSERVER_Close`, no memory | the thread of a client went on after the close; when the buffers of one client could not be allocated the whole server stopped |
| 1 | ai, ao | locks | new readers passed a writer that waits: a few threads whose calls overlap kept `MI_AO_DisableChn` and the like out for ever |
| 2 | ai | `MI_AI_ReleaseFrame` | a second call for one frame gave the buffer back again |
| 3 | ai | `MI_AI_SaveFile` | closed files that `MI_AI_GetFrame` in another thread was writing to; a long path ran over the stack; after a file could not be opened it reported "already enabled" |
| 3 | ai | `MI_AI_SetExtAecChn`, dump files | used the lock of a channel before the check; dump files were closed twice |

## Kept

| Sev | Library | Function | What happened |
|---|---------|----------|---------------|
| 4 | shadow | `MI_SHADOW_UnRegisterDev` | gives a 4-byte object to an ioctl declared with 24 bytes, so the driver reads and writes back 20 bytes of stack behind it |
| 2 | shadow | `MI_SHADOW_DisableInputPort` | waits without end on a busy port; only the warning is limited to every try after 1000 |
| 6 | venc | `MI_VENC_SetModParam`, `MI_VENC_GetModParam` | pass only the first 4 bytes of the structure, and the result is never copied to the caller. The infinity6e driver answers "not supported" to both |
| 4 | venc | `MI_VENC_DupChn` | forgets the ring pool without checking anything and without unmapping it |
| 2 | venc | `MI_VENC_FreeCustomMap` | destroys the lock of a channel still in use; the next custom map call uses it |
| 4 | venc | `MI_VENC_FreeCustomMap` | returns "undefined" when nothing was allocated |
| 3 | venc | `MI_VENC_AllocCustomMap` | when the second buffer cannot be mapped, the first stays mapped and the next call reports success |
| 3 | venc | `MI_VENC_DestroyChn` | destroys the locks of the channel also when the driver is busy and keeps it |
| 4 | venc | `MI_VENC_StopRecvPic` | gives up after 100 tries, about 1 second, with a busy error |
| 4 | venc | `MI_VENC_ReleaseStream` | reads the stream before it checks the pointer for NULL |
| 4 | ai | `MI_AI_EnableBf` | takes the resampler setting of the channel whose number is the device number, so on other channels the sample rate can be wrong |
| 5 | ao | start of the G.726 decoder | returns the bare number 289 as its error |
| 2 | ai, ao, vdf, sed | device, channel and attribute checks | a value outside its range ends the whole process: `libmi_ai` writes to address 0 on purpose, the others call `__assert_fail` |
| 2 | vdf | `MI_VDF_GetChnAttr` | returns with the module lock and the channel lock held when the algorithm library fails, so the next call hangs |
| 4 | vdf | `MI_VDF_SetChnAttr` | reports success when the algorithm library refused the parameters |
| 4 | vdf | detection | the functions of the detection libraries are weak symbols and are called without a check: a program that is not linked with the library crashes when it enables the feature |
| 3 | isp | `MI_ISP_CUS3A_SetAECropSize`, `MI_ISP_CUS3A_SetAWBCropSize` | copy 12 bytes from a structure of 8 |
| 2 | iqserver | port 9876 | has no authentication: whoever reaches it can change the picture settings, read pictures and send the requests above. Start it only on a trusted network |
| 2 | iqserver | command size | the size in the header of a request is not limited, and that much memory is allocated |
| 4 | iqserver | connections | one client at a time and no time limit for a silent one, so it keeps all others out |
| 5 | cus3a | `CUS3A_Init` | sets the priority of the thread also when it could not be created |
| 5 | cus3a | focus, white balance | a wrong structure size is written into the `Size` field: that of a pointer, or of the exposure result |
| 4 | ispalgo | `pAE_CalApexAuto2` | towards the lower entry of the exposure table, the gain steps use the distances to the wrong entry: wrong steps, only with a table of more than one F-number (motorised iris) |
| 2 | cus3a | adapters and buffers | the results of `calloc` and `malloc` are not checked |
| 3 | cus3a | focus | `run` is called with the private data of the white balance |
| 3 | cus3a | white balance | the pointer to the short exposure statistics includes their 8-byte header |
| 4 | cus3a | exposure start | the shutter time of the sensor is not passed on; the exposure counts as started without a sensor; focus starts with an uninitialised structure; the smallest sensor gain is always 0x400 |
| 2 | ispalgo | start of exposure, white balance and focus | allocations are not checked |
| 3 | ispalgo | exposure strategies, RGB-IR exposure, light mixing, multi light source gain | divide by sums that can be zero |
| 3 | ispalgo | `DrvAlgo_IF_AE_SetPlainExpTbl`, `DrvAlgo_IF_AE_SetPlainShortExpTbl` | the NULL check in `pAE_SetPlain...ExpTbl` uses "and" with a read through the pointer, so a NULL table crashes; the number of points is not limited, and entries beyond it hold stack contents |
| 3 | ispalgo | short exposure of HDR | uses the number of points of the long exposure's table |
| 3 | ispalgo | exposure for RGB-IR sensors | reads past a logarithm table; divides without a check |
| 4 | ispalgo | flicker detection | ignores the first two rows |
| 4 | ispalgo | `pAE_SetNthWin` | rounds the horizontal step with the vertical count |
| 3 | ispalgo | white balance of the short exposure | adds up counts of the long exposure |
| 3 | ispalgo | `pAWB_GetCtWeight`, `pAWB_SetCtWeight` | read and write past the weight table below the lowest colour temperature |
| 4 | ispalgo | `pAWB_MixDaylightGain` | computes the weight of the second light source and does not use it; the preference gains too |
| 4 | ispalgo | colour temperature statistics | ignore the vertical subsampling in the row number |
| 4 | ispalgo | `DrvAlgo_IF_AE_GetManualExpo`, `DrvAlgo_IF_AE_GetExposureLimit` | set only the lower half of some 32-bit results |
| 4 | ispalgo | focus, one-shot mode | never reports that it is stable |
| 5 | ispalgo | messages | `pAE_SetMinGains` prints "Max", red and green or blue are mixed up in three white balance messages, `pAE_DoDeBanding` prints the limited gains as the input |
| 3 | cam_os | `CamOsThreadCreate` | returns a handle and success when the thread could not be created |
| 4 | cam_os | `CamOsPrintString` | uses the text as a format |
| 4 | cam_os | timers, `CamOsMemFlush`, `CamOsMemInvalidate` | do nothing but print "not support" |
| 4 | cam_os | `CamOsTsemDown`, `CamOsTsemTimedDown` | a signal ends the wait |
| 4 | cam_os | `CamOsMutexTryLock` | returns a general error for a taken mutex instead of `CAM_OS_RESOURCE_BUSY` |
| 4 | cam_os | `CamOsThreadJoin` | leaks the handle |
| 4 | cam_os | `CamOsMathDiv...` | no NULL check of the remainder |
| 4 | cam_fs | `CamFsOpen` | compares a pointer with 0, so it reports success when the file cannot be opened |
| 3 | ive | `Filter` and Bernsen threshold | with `bInstant` 0 the result is the absolute value, and 0xff instead of 1, also with the default padding. Kept because programs may count on it |
| 3 | ive | `Otsu`, `Radon` | ignore the row length |
| 3 | ive | `Otsu` | divides zero by zero as long as no pixel was counted, so a picture without the value 0 gives the threshold 0 |
| 4 | ive | `ANN_MLP_LoadModel` | always fails and leaks the file and the memory; a missing file crashes. `CreateTable` and `Predict` return "not supported" |
| 4 | ive | `Sobel` | an output choice above 2 returns success and writes nothing |
| 4 | ive | `Shift_Detector` | returns success for a block size of 0 |
| 4 | MD_LINUX | `MI_MD_Run`, `MI_MD_ComputeImageSAD`, `MI_MD_Preproc` | a NULL picture or background crashes |
| 5 | SSL, AEC, APC | spectrum | the top frequency bin is always 0. Kept on purpose, measured with the right value alone: SSL finds the angle no better (mean error 14.6 instead of 14.5 degrees), AEC removes no more echo (+0.1 dB on average, better in 15 and worse in 21 of 48 recordings), and APC removes 2.1 dB less noise and leaves about 4 dB more in the top 2 % of the band |
| 5 | AED_LINUX | noise suppression | does not write the top frequency bin (4 kHz) back, so noise there is not reduced. Kept on purpose: with the bin written back the detector finds the same sounds (none of 160 recordings differs) |
| 4 | SSL_LINUX | `IaaSsl_Config` | a new temperature changes the largest delay, but not the delays that it is compared with |
| 4 | SSL_LINUX | `IaaSsl_Get_Direction` | an unclear result reads as 0 degrees, straight ahead; the votes are only cleared by `IaaSsl_Reset`; after a quiet result the next energy starts from a value in decibels |
| 5 | SSL_LINUX | analysis | uses a full sine period as the window, so half of it is negative |
| 4 | SSL_LINUX | analysis | the first half of each frame has been multiplied by the window already when it was the second half of the frame before, so it is multiplied twice |
| 4 | AEC_LINUX | echo canceller restart | the last 16 values of a buffer stay |
| 4 | AEC_LINUX | `delay_sample` | is stored and not used |
| 4 | AEC_LINUX | `IaaAec_Run` | NULL sound buffers crash |
| 6 | AEC_LINUX | messages | a wrong sample rate is reported as "is NULL"; `IaaAec_GenKey` prints its message ten times |
| 5 | BF_LINUX | spectrum | the top frequency bin (8 kHz) is always 0. Kept on purpose: with the right value there is about 10 dB more noise above 7950 Hz and no gain elsewhere |
| 4 | BF_LINUX | `IaaBf_Run` without a voice | applies the output gain twice |
| 4 | BF_LINUX | speech probability | a test of the wide average looks at the narrow one |
| 4 | BF_LINUX | `noise_gate_dbfs`, `mic_distance` | are stored and not used. The angle is the delay between the microphones in samples |
| 5 | BF_LINUX | `IaaBf_Reset` | sets the default settings again, so call `IaaBf_Config` after it |
| 5 | BF_LINUX | silent frames | the sound buffer is left as it came, with both microphones |
| 3 | BF_LINUX | `IaaVad_Free` | frees the buffer that the caller gave to `IaaVad_Init` |
| 3 | APC_LINUX | noise reduction, `NR_SPEED_HIGH` | mutes the sound |
| 3 | APC_LINUX | equalizer with `user_mode` 0 | uses the start values, a gain 16 times too high |
| 3 | APC_LINUX | gain control | its gain is only applied without noise reduction or with its `user_mode` 2; with `user_mode` 0 its range is 0 |
| 4 | APC_LINUX | gain control, stereo | the level is measured on the first half of the samples only |
| 4 | APC_LINUX | gain control | `noise_gate_attenuation_db` is divided by 100 as an integer, so it acts only from 100 on |
| 4 | APC_LINUX | `IaaApc_GetVadOut` | returns 1 before anything is configured |
| 4 | APC_LINUX | `IaaApc_Run`, `IaaAgc_Run` | a NULL sound buffer crashes |
| 4 | APC_LINUX | high-pass filter | refused at 48 kHz |
| 6 | APC_LINUX | dereverberation, voice detectors, adaptive smoothing | cannot be enabled; ours leaves the unreachable code out |
| 3 | AED_LINUX | `MI_AED_RunLsd` | does nothing for the first 62 calls, reads the same samples for every block of 256, and makes stereo quieter with every block |
| 4 | AED_LINUX | `MI_AED_SetSensitivity` | returns success for a wrong value and clears the scores |
| 5 | AED_LINUX | `enable_nr` | is ignored |
| 2 | SRC_LINUX | `IaaSrc_Run` | more than 1536 samples overflow its buffers |
| 2 | panel | `MI_PANEL_SetBackLight` | sends the command that shuts the panel down |
| 4 | common | `MI_OS_WaitCond`, `MI_OS_WaitCondTimed` | wait on a condition without holding its lock; a timeout is reported as a failure |
| 6 | headers | `INIT_ST`, `MI_*_API_VERSION` | `INIT_ST` needs `string.h`, which its header does not include, and sets a field that no structure has; the version macros use a GNU extension and a `char *` to constant text, so strict C++ refuses them |

## Libraries that do not fit together

- **SigmaStar's libAPC_LINUX and libAED_LINUX** (severity 2, fixed): see
  "loading both" above.
- `libmi_isp_pretzel` and `libmi_iqserver_pretzel` in the SDK are libraries of
  infinity5, not of this chip.

## The beamformer, measured

Clean speech was mixed with noise from another direction (white noise, hum, or
other talkers; -90 to 90 degrees) and given to SigmaStar's infinity6e library and
to ours. Every case ran twice, the second time with the noise inverted, so
speech and noise can be separated in the output. All values are means in dB;
more is better.

| Case | Cases | SNR gain, SigmaStar | SNR gain, ours | Speech to distortion, SigmaStar | Speech to distortion, ours |
|---|---|---|---|---|---|
| 5 dB input SNR, 5 directions | 45 | 5.5 | 7.6 | 10.7 | 12.5 |
| -5, 0 and 15 dB input SNR | 12 | 5.4 | 9.8 | 7.0 | 10.1 |
| beam turned to the speaker | 16 | 5.4 | 10.0 | 8.5 | 11.9 |
| without noise suppression | 12 | 1.4 | 3.2 | 8.5 | 22.0 |
| `noise_estimation` 0 | 12 | 14.6 | 14.6 | 13.6 | 13.6 |

All of the difference comes from the repair of the noise model, which only
`noise_estimation` 1 uses. It does not help in every case: the SNR gain is lower
than SigmaStar's in 13 of the first 85 cases, by 1 dB at most, all with hum or
other talkers as the noise. The speech is distorted more in 3 of them, by
0.3 dB at most. infinity6b0 uses the same source and
SigmaStar's code has the same faults there; it was not measured separately.

## Calls that end the program

A library should return an error instead of ending the program that uses it.
Looked for in all libraries of this family:

- `exit`: SigmaStar's OD, VG and AED libraries call it. Ours never do.
- `__assert_fail`: `libmi_ao`, `libmi_vdf` and `libmi_sed`, for arguments out of
  range, as SigmaStar's do. SigmaStar's `libmi_ive` does it too;
  ours does not.
- A write to address 0: `libmi_ai`, for the same reason, as SigmaStar's does.
- `abort`: only in `CamOsPanic`, whose purpose it is.
