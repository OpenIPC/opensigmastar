# Infinity6E (Pudding: SSC30KD, SSC30KQ, SSC338Q, SSC339G): bugs found in SigmaStar's user-space libraries

Found while rebuilding the libraries from source (`userspace/infinity6e`). The
reference is the build that OpenIPC ships for infinity6e, and its SDK (ILS00V040).
Exports, structures and ioctls are unchanged. The checks ran in emulators or compared the code. On an SSC30KQ camera
the MI, sound and detection libraries passed a short test, but none of the bugs was tried there.

The libraries `libmi_*`, `libcus3a`, `libispalgo` and `libcam_*` were rebuilt as
they are; the faults that crash, hang or lose data are fixed since. The others (`ive`, `MD`, `OD`, `VG`, `SRC` and the audio
libraries) are new source, much of it shared with infinity6c, and most of their
bugs are fixed.

Severity:

- 1-3: crash, hang, memory corruption, wrong data in normal use, crashes and
  leaks on error paths (1: seen when SigmaStar's code ran)
- 4-6: rare settings and error paths, messages, limits, dead code

Fixed: 111 (severity 1: 12, severity 2: 42, severity 3: 35, severity 4: 21, severity 6: 1). Kept: 73 (severity 2: 7, severity 3: 11, severity 4: 36, severity 5: 16, severity 6: 3).

## Fixed

| Sev | Library | Function | What happened |
|---|---------|----------|---------------|
| 2 | ive | all operations | after one timeout of the image engine every later call returned "busy" |
| 2 | ive | all operations | two threads could use one handle at the same time; sizes above 2048 were given to the engine, which counts in 11 bits. Ours has a lock and computes large pictures on the CPU |
| 3 | ive | operations with an engine step and a border step | the border was computed on stale cache contents |
| 4 | ive | invalid picture types | were accepted |
| 3 | ive | `Gmm`, `EqualizeHist`, `LineFilterHor`, `LineFilterVer`, `LkOpticalFlow` | ignored the row length |
| 2 | ive | `Gmm` | overflowed the heap when the picture size changed; did not clear its model memory or check its size |
| 2 | ive | `Ccl` | read outside pictures of one row or one column, and checked the size of the result only after the run |
| 3 | ive | `Median_Filter` | took the row length of packed colour as bytes |
| 3 | ive | `ImageHistMatch` | flushed the wrong address, changed the pictures before an error, and used old memory for modes above 2 |
| 1 | ive | `MI_MVE_OptimalSeam` (finds the stitching line between two pictures) | read and wrote outside the pictures when they are narrower than 16 pixels, or planar with different row lengths; did not check for missing pictures or the size of the memory |
| 3 | ive | `MI_MVE_OptimalSeam` | in some pixels the difference was wrong: a colour plane that differs by 255 counted as 0 after a plane without difference, and when the width is not a multiple of 16 the last columns of planar pictures, or of any with a prior, were computed twice. Planes 0 and 1 of a planar result were left with intermediate values; ours does not touch them |
| 4 | ive | `MI_MVE_OptimalSeam` | marked the second source as written by the CPU instead of the result |
| 1 | MD_LINUX | foreground mode | crashed when the window is a multiple of 8 wide and narrower than the row |
| 3 | MD_LINUX | `MI_MD_Init` in foreground mode | refused pictures of odd size |
| 1 | MD_LINUX | `MI_MD_Uninit` | freed a picture that belongs to the caller |
| 1 | MD_LINUX | `MI_MD_CCL` | read outside the block map when it is one block wide or high; crashed when called before the SAD |
| 1 | MD_LINUX | `MI_MD_GetMBResult`, `MI_MD_SetParam` | crashed when called before `MI_MD_CCL`, or with NULL |
| 3 | MD_LINUX | learning rate in SAD mode | only the low byte counted; a rate below 20 damaged the background and 0 blackened it. **Rates above 255 now count as 255**, 0 keeps the background |
| 3 | MD_LINUX | rows not a multiple of 16 long | gave errors or a wrong SAD |
| 3 | MD_LINUX | `MI_MD_Preproc` | ignored errors of the SAD and compared with a background that nobody had filled |
| 4 | MD_LINUX | several | frame counters shared by all handles; a signal counted as an engine error; 4 KB leaked; `Uninit` went on with a damaged handle |
| 3 | OD_LINUX | `MI_OD_Run` with `M` of 128 or more | the sum wrapped at 16 bits and covering the camera was never detected |
| 3 | OD_LINUX | `MI_OD_Run` with a 1x1 grid | never left the learning phase |
| 3 | OD_LINUX | `MI_OD_Run` | two filter steps did nothing when the width or the row length is not a multiple of 16 |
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
| 2 | APC_LINUX | high-pass filter | a wrong cutoff frequency crashed |
| 2 | APC_LINUX | `IaaAgc_Reset` at 8 and 16 kHz | always set the block length of 48 kHz, so the window was read past its table and the sound was distorted |
| 3 | APC_LINUX | `IaaEq_Reset` | lost the sample rate, so the high-pass filter was refused |
| 2 | APC_LINUX | `Config`, `GetConfig` | NULL handles and pointers crashed; `IaaAgc_GetConfig` left two fields unset |
| 3 | APC_LINUX | gain control | silence with an attenuation gave an infinite gain; two equal points of the curve divided by zero |
| 6 | APC_LINUX | messages | named the wrong library |
| 3 | AED_LINUX | detector | one state for all handles, not cleared by `MI_AED_Init` |
| 2 | AED_LINUX | `MI_AED_Init` | a wrong sample rate called `exit(1)` and ended the whole program. **Ours returns NULL** |
| 1 | AED_LINUX | `MI_AED_RunLsd` | wrote past its buffer at 48 kHz and crashed in stereo |
| 2 | SRC_LINUX | `IaaSrc_Init` | crashed on a wrong mode; ours returns NULL |
| 2 | ispalgo | setting an exposure table | a table with an F-number of 0 divided by zero and ended the program; ours refuses it, like a gain of 0 |
| 2 | cus3a | start of exposure and white balance | without a tuning file both were started with a NULL handle, and reading their parameters crashed the program; ours prints a message and does not start them |
| 1 | iqserver | `MI_IQSERVER_SetApi`, `MI_IQSERVER_GetApi`, `MI_IQSERVER_DownloadFile` | the number of parameters, their offsets and the size came from the request unchecked: a client could overwrite the stack and the 50 KB buffer of the ISP, end the program, or get other memory of the process as the answer. Such requests get an error now |
| 2 | iqserver | custom command | the callback got the length the client declared, also when less was sent |
| 2 | iqserver | `MI_IQSERVER_SetDataPath` | a path of more than 30 characters was written behind its 32-byte buffer |
| 2 | iqserver | connections | a refused second client could take over the socket number of the first; a client that closed early could end the program (SIGPIPE); a failed thread start locked all clients out |
| 2 | iqserver | pictures | when the answer to a picture command was not sent (the tool is gone, no frame came, a later picture of a series failed), the server wrote behind a global variable and called `free` on it, and the frames and DMA buffers were lost |
| 1 | ive | the operations on images | a missing image crashed the program; they return an error now |
| 3 | iqserver | serial console | any value in `/tmp/isp_uart`, also 0, switched it on and stopped the shell; the start text was compared behind its end; it did not work again after `MI_IQSERVER_Close` |
| 2 | ipu | `MI_IPU_CreateCHN` | a model with more than 61 inputs or outputs was written behind the tables |
| 2 | sys | `MI_SYS_SetChnMMAConf` | copied the heap name without a limit and overflowed the stack; a name that is too long gets an error now |
| 2 | vpe | `MI_VPE_GetChannelRegionLuma` | more than 6 regions overflowed the stack; they get an error now |
| 1 | iqserver | commands 101 (channel) and 36 (sensor pad) | any number was stored: the next request called a function through a table with that index, or asked for a picture of a channel that does not exist, which stops the kernel |
| 2 | iqserver | ISP request 0x2e14 | took a physical address from the client, and the ISP wrote pictures there. Refused now; the server's own picture command does not need it |
| 2 | iqserver | raw pictures | the buffer had room for one of the two frames of an HDR sensor, and for a width that is no multiple of 8 it was too small; the media memory stayed in use when no frame came |
| 2 | iqserver | JPEG pictures | more than two queued packs overflowed the stack |
| 2 | iqserver | `isp_api.xml` | an empty or unreadable file crashed the program |
| 3 | iqserver | a compressed raw picture without `libfbc_decode` | jumped to address 0; an error now |
| 3 | iqserver | `MI_IQSERVER_Open` soon after `MI_IQSERVER_Close` | the old threads still used the buffers and the port; it waits for them, at most 5 seconds |
| 3 | iqserver | raw pictures from a sensor pad without a sensor | the size of the picture was never set, and memory for any size was asked for; an error now |
| 3 | ai | `MI_AI_GetFrame` | kept its locks while it waited for a frame: the channel could not be stopped until one came |
| 4 | ai, ao | first call from two threads at once | both set up the locks, one of them while the other already used them |
| 2 | common | `MI_OS_ThreadStop` | used the record of a thread that had already ended, and been freed with it |
| 4 | common | `MI_OS_ThreadCreate` | lost the record when the thread did not start |
| 2 | rgn | `MI_RGN_GetCanvasInfo`, `MI_RGN_UpdateCanvas` | a handle above 1023 was used as an index without a check |
| 3 | ive | `Resize` to a larger picture | the first pixels of each row and column were guessed from beyond the edge; on the last columns this could turn dark into white |
| 4 | cipher, panel | `MI_CIPHER_DeInitDev`, `MI_PANEL_DeInitDev` | returned success when the module had refused; `MI_CIPHER_InitDev` left the device open then |
| 4 | iqserver | port in `/tmp/iqserver_config` | was not checked; the default is used for a wrong one |
| 4 | iqserver | a client that vanished | was noticed after two hours, now after 90 seconds |
| 2 | venc | `MI_VENC_ReleaseStream` | released as many packs as the table of the caller has entries, not as many as were read, so the next frame was lost |
| 3 | venc | `MI_VENC_GetStream` | when the rest of a frame did not come, the parts already taken were never given back |
| 2 | venc | `MI_VENC_DestroyChn`, `MI_VENC_FreeCustomMap` | destroyed the locks of a channel that is still in use |
| 3 | venc | `MI_VENC_AllocCustomMap` | when the second buffer could not be mapped, the first stayed mapped and the next call reported success |
| 3 | venc | channel numbers, NULL stream | were used before they were checked |
| 2 | ai, ao | `MI_AO_DisableChn`, `MI_AO_SetPubAttr`, `MI_AI_DisableChn` and others | waited for ever while two threads send to or read from one channel |
| 2 | ai | `MI_AI_ReleaseFrame` | a second call for one frame gave the buffer back twice; it returns an error now |
| 3 | ai | `MI_AI_SaveFile` | closed files that another thread was writing to |
| 2 | ai | `MI_AI_SetExtAecChn` | used the locks of a device or channel that does not exist |
| 4 | ai | `MI_AI_DUMP_CHN_ENABLE` | had no effect |
| 2 | isp | `MI_ISP_API_CmdLoadBinFile`, `MI_ISP_API_CmdLoadCaliData` | trusted all lengths in the file: a damaged or short file crashed or never ended. It is an error now |
| 3 | isp | `MI_ISP_EnableUserspace3A`, `MI_ISP_DisableUserspace3A` | did not check the channel |
| 2 | ispalgo | exposure tables, curves, strategies, white balance special cases | a count above the room of the table overflowed the stack or looped without end; a NULL table crashed; an F number of 0 divided by zero. All are errors now |
| 2 | ispalgo | start of exposure without a settings file | crashed; exposure control stays off now, with a message |
| 3 | ispalgo | `IspLoadIqCfg` | a damaged settings file leaked, a short one was used |
| 3 | ispalgo | `pAWB_GetCtWeight`, `pAWB_SetCtWeight` | read and wrote past the weight table below the lowest colour temperature |
| 4 | ispalgo | `DrvAlgo_IF_AE_GetExposureLimit` | the upper half of the aperture values was not set |
| 2 | cus3a, ispalgo | statistics and focus windows read from another thread | came from the stack of the 3A thread |
| 4 | cus3a | `CUS3A_RegInterface` | unlocked a mutex that it did not lock |
| 4 | cus3a | white balance | without HDR the short exposure statistics were given as address 8 instead of NULL |
| 2 | vdf | `MI_VDF_GetChnAttr` | kept the module lock and the channel lock when the algorithm library failed, so the next call hung |
| 4 | vdf | `MI_VDF_CreateChn` | when the detector could not be created, the ports and the channel stayed on |
| 3 | ive | `Otsu`, `Radon` | ignored the row length |
| 3 | ive | `Otsu` | divided zero by zero as long as no pixel was counted, so a picture without the value 0 got the threshold 0 |
| 4 | MD_LINUX | `MI_MD_Run`, `MI_MD_ComputeImageSAD`, `MI_MD_Preproc` | a NULL picture or background crashed |
| 4 | OD_LINUX | `MI_OD_SetAttr` | values above 255 wrapped; with a duration above 127 a covered camera was never reported |
| 4 | AEC_LINUX, APC_LINUX | `IaaAec_Run`, `IaaApc_Run`, `IaaAnr_Run`, `IaaEq_Run`, `IaaAgc_Run` | a NULL sound buffer crashed |
| 2 | SRC_LINUX | `IaaSrc_Run` | more than 1536 samples overflowed its buffers; an error now |

## Kept

| Sev | Library | Function | What happened |
|---|---------|----------|---------------|
| 4 | ispalgo | `pAE_CalApexAuto2` | towards the lower entry of the exposure table, the gain steps use the distances to the wrong entry: wrong steps, only with a table of more than one F-number (motorised iris) |
| 5 | vdf | result buffers | a covered-camera channel gets at most 8 result buffers, although 16 are meant |
| 4 | OD_LINUX | `MI_OD_Init` | the settings given at the start are ignored until `MI_OD_SetAttr` |
| 4 | shadow | `MI_SHADOW_UnRegisterDev` | gives a 4-byte object to an ioctl declared with 24 bytes, so the driver reads and writes back 20 bytes of stack behind it |
| 2 | shadow | `MI_SHADOW_DisableInputPort` | waits without end on a busy port; only the warning is limited to every try after 1000 |
| 6 | venc | `MI_VENC_SetModParam`, `MI_VENC_GetModParam` | pass only the first 4 bytes of the structure, and the result is never copied to the caller. The infinity6e driver answers "not supported" to both |
| 4 | venc | `MI_VENC_DupChn` | forgets the ring pool without checking anything and without unmapping it |
| 4 | venc | `MI_VENC_FreeCustomMap` | returns "undefined" when nothing was allocated |
| 4 | venc | `MI_VENC_StopRecvPic` | gives up after 100 tries, about 1 second, with a busy error |
| 4 | ai | `MI_AI_EnableBf` | takes the resampler setting of the channel whose number is the device number, so on other channels the sample rate can be wrong |
| 4 | ai | dump files | the file tables have 8 entries, the loop over the channels has no limit |
| 5 | ao | start of the G.726 decoder | returns the bare number 289 as its error |
| 2 | ai, ao, vdf, sed | device, channel and attribute checks | a value outside its range ends the whole process: `libmi_ai` writes to address 0 on purpose, the others call `__assert_fail` |
| 4 | ai, ao, vdf | sound processing, codecs, detection | the functions of the sound, codec and detection libraries are weak symbols and are called without a check: a program that is not linked with the library crashes when it enables the feature |
| 5 | ipu | `MI_IPU_DestroyDevice` | the last call returns without releasing the driver's device lock; closing the device file, which it does as well, releases it |
| 4 | vdf | `MI_VDF_SetChnAttr` | reports success when the algorithm library refused the parameters |
| 5 | isp | `MI_ISP_RegisterIspApiAgent` | prints the channel number as a text pointer when the number is out of range, which crashes |
| 2 | iqserver | port 9876 | has no authentication: whoever reaches it can change the picture settings, read pictures and send the requests above. Start it only on a trusted network |
| 2 | iqserver | command size | the size in the header of a request is not limited, and that much memory is allocated |
| 4 | iqserver | connections | one client at a time and no time limit for a silent one, so it keeps all others out until it closes or its machine is gone |
| 5 | cus3a | `CUS3A_Init` | sets the priority of the thread also when it could not be created |
| 5 | cus3a | focus, white balance | a wrong structure size is written into the `Size` field: that of a pointer, or of the exposure result |
| 2 | cus3a | adapters and buffers | the results of `calloc` and `malloc` are not checked |
| 2 | ispalgo | start of exposure, white balance and focus | allocations are not checked |
| 3 | ispalgo | `pAE_StrategyEX_GetCntPcntx10` | counts in 16 bits and divides by a fixed 33909, so the share is wrong for other statistics sizes |
| 3 | ispalgo | exposure strategies, RGB-IR exposure, light mixing, multi light source gain | divide by sums that can be zero |
| 3 | ispalgo | short exposure of HDR | uses the number of points of the long exposure's table |
| 3 | ispalgo | exposure for RGB-IR sensors | reads past a logarithm table |
| 4 | ispalgo | flicker detection | ignores the first two rows |
| 4 | ispalgo | `pAE_SetNthWin` | rounds the horizontal step with the vertical count |
| 3 | ispalgo | white balance of the short exposure | adds up counts of the long exposure |
| 4 | ispalgo | `pAWB_MixDaylightGain` | computes the weight of the second light source and does not use it |
| 4 | ispalgo | colour temperature statistics | ignore the vertical subsampling in the row number |
| 3 | ispalgo | manual white balance by colour temperature | writes 32-bit gains into 16-bit fields |
| 4 | ispalgo | `DrvAlgo_IF_AE_GetManualExpo` | set only the lower half of some 32-bit results |
| 4 | ispalgo | focus, one-shot mode | never reports that it is stable |
| 5 | ispalgo | messages | `pAE_SetMinGains` prints "Max", red and green or blue are mixed up in three white balance messages, `pAE_DoDeBanding` prints the limited gains as the input |
| 3 | cam_os | `CamOsThreadCreate` | returns a handle and success when the thread could not be created |
| 4 | cam_os | `CamOsPrintString` | uses the text as a format |
| 4 | cam_os | timers, `CamOsMemFlush`, `CamOsMemInvalidate` | do nothing but print "not support" |
| 4 | cam_os | `CamOsTsemDown`, `CamOsTsemTimedDown` | a signal ends the wait |
| 4 | cam_os | `CamOsMutexTryLock` | returns a general error for a taken mutex instead of `CAM_OS_RESOURCE_BUSY` |
| 4 | cam_fs | `CamFsOpen` | compares a pointer with 0, so it reports success when the file cannot be opened |
| 4 | ive | six CPU filters | are left out of the library and return "not supported"; this needs the default padding |
| 3 | ive | `Filter` 3x3 and Bernsen threshold with padding 3 or 4 | `bInstant` changes the result: absolute values instead of cut negative ones, 0xff instead of 1 |
| 4 | ive | `ANN_MLP_LoadModel` | always fails and leaks the file and the memory; a missing file crashes. `CreateTable` and `Predict` return "not supported" |
| 5 | SSL, AEC, APC | spectrum | the top frequency bin is always 0. Kept on purpose, measured with the right value alone: SSL finds the angle no better (mean error 14.6 instead of 14.5 degrees), AEC removes no more echo (+0.1 dB on average, better in 15 and worse in 21 of 48 recordings), and APC removes 2.0 dB less noise and leaves about 5 dB more in the top 2 % of the band |
| 5 | AED_LINUX | noise suppression | does not write the top frequency bin (4 kHz) back, so noise there is not reduced. Kept on purpose: with the bin written back the detector finds the same sounds (1 of 160 recordings differs, by one frame) |
| 4 | SSL_LINUX | `IaaSsl_Config` | a new temperature changes the largest delay, but not the delays that it is compared with |
| 4 | SSL_LINUX | `IaaSsl_Get_Direction` | an unclear result reads as 0 degrees, straight ahead; the votes are only cleared by `IaaSsl_Reset`; after a quiet result the next energy starts from a value in decibels |
| 5 | SSL_LINUX | analysis | uses a full sine period as the window, so half of it is negative |
| 4 | SSL_LINUX | analysis | the first half of each frame has been multiplied by the window already when it was the second half of the frame before, so it is multiplied twice |
| 4 | AEC_LINUX | echo canceller restart | the last 16 values of a buffer stay |
| 4 | AEC_LINUX | `delay_sample` | is stored and not used |
| 6 | AEC_LINUX | messages | a wrong sample rate is reported as "is NULL"; `IaaAec_GenKey` prints its message ten times |
| 5 | BF_LINUX | spectrum | the top frequency bin (8 kHz) is always 0. Kept on purpose: with the right value there is about 10 dB more noise above 7950 Hz and no gain elsewhere |
| 4 | BF_LINUX | `IaaBf_Run` without a voice | applies the output gain twice |
| 4 | BF_LINUX | speech probability | a test of the wide average looks at the narrow one |
| 4 | BF_LINUX | `noise_gate_dbfs`, `mic_distance` | are stored and not used. The angle is the delay between the microphones in samples |
| 5 | BF_LINUX | `IaaBf_Reset` | sets the default settings again, so call `IaaBf_Config` after it |
| 5 | BF_LINUX | silent frames | the sound buffer is left as it came, with both microphones |
| 3 | BF_LINUX | `IaaVad_Free` | frees the buffer that the caller gave to `IaaVad_Init` |
| 3 | APC_LINUX | equalizer and high-pass filter with `user_mode` 0 | mute the sound |
| 4 | APC_LINUX | high-pass filter | refused at 48 kHz |
| 4 | APC_LINUX | `Config` | wrong values are used although an error is returned |
| 3 | APC_LINUX | `IaaAgc_Run`, stereo | copies the left channel to the right |
| 5 | APC_LINUX | `IaaApc_GetVadOut` | always returns 0 |
| 5 | APC_LINUX | `IaaAgc_Init` | 32 and 64 points pass one check and fail the next |
| 4 | AED_LINUX | `MI_AED_SetSensitivity` | returns success for a wrong value and clears the scores |
| 5 | AED_LINUX | `enable_nr` | is ignored |
| 2 | panel | `MI_PANEL_SetBackLight` | sends the command that shuts the panel down |
| 4 | common | `MI_OS_WaitCond`, `MI_OS_WaitCondTimed` | wait on a condition without holding its lock; a timeout is reported as a failure |
| 6 | headers | `INIT_ST`, `MI_*_API_VERSION` | `INIT_ST` needs `string.h`, which its header does not include, and sets a field that no structure has; the version macros use a GNU extension and a `char *` to constant text, so strict C++ refuses them |

## Libraries that do not fit together

- **libmi_ldc of the SDK and the firmware's `mi_ldc.ko`** (severity 2, kept): the
  first six commands agree, the others do not. Our `libmi_ldc` follows the SDK, so
  it must not be used with the module that OpenIPC ships; OpenIPC ships no
  `libmi_ldc`.

  | ioctl | SDK library and SDK module | firmware module |
  |---|---|---|
  | 6 | `SetConfig` | `GetOutputPortAttr` |
  | 7 | `GetOutputPortAttr` | `StartChannel` |
  | 8 | `StartChannel` | `StopChannel` |
  | 9 | `StopChannel` | `SetChnParam` |
  | 10 | `SetBatchViewConfig` | `DoLutDirectTask` |
  | 11 | - | `GetChnAttr` |

- **SigmaStar's libVG_LINUX and the `libmi_ive` that OpenIPC ships** (severity 2,
  fixed): the detector was built for pictures described by 40 bytes, the image
  library reads 56. Our `libVG_LINUX` uses the 56 bytes of our `libmi_ive`.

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
0.3 dB at most.

## Calls that end the program

A library should return an error instead of ending the program that uses it.
Looked for in all libraries of this family:

- `exit`: SigmaStar's OD, VG and AED libraries call it. Ours never do.
- `__assert_fail`: `libmi_ao`, `libmi_vdf` and `libmi_sed`, for arguments out of
  range, as SigmaStar's do. SigmaStar's `libmi_ive` and `libMD_LINUX` do it too;
  ours does not.
- A write to address 0: `libmi_ai`, for the same reason, as SigmaStar's does.
- `abort`: only in `CamOsPanic`, whose purpose it is.
- `libmi_iqserver` stops the shell (`SIGSTOP`) while its serial console is used.
