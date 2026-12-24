# Infinity6c: bugs found in SigmaStar's user-space libraries

Found while rebuilding the libraries of 2024-06-18 from source
(`userspace/infinity6c`). Exports, structures and ioctls are unchanged. The
fixes ran in qemu-bench or were compared with SigmaStar's code in an emulator;
none has run on a camera yet. The bugs of the kernel module are in
[infinity6c-vendor-bugs.md](infinity6c-vendor-bugs.md).

"Kept" means that a fix would change what a correct program sees today.

## Fixed

| Library | Function | What happened |
|---------|----------|---------------|
| sys | every call before `MI_SYS_Init` | waited forever for a lock that was not created yet |
| sys | `MI_SYS_Init`, `MI_SYS_Exit` | created and destroyed the lock while other threads or libraries could be using it |
| sys | `MI_SYS_SetChnMMAConf` | the heap name was copied without a limit |
| sys | `MI_SYS_ConfigPrivateMMAPool` | accepted output port 32, one too many |
| shadow | thread start | the address of the thread handle was passed instead of the handle, so the name was never set |
| shadow | exit call | gave a length of 24 bytes for a 4-byte object |
| venc | `MI_VENC_FreeCustomMap` | destroyed the lock of a channel still in use; the next custom map call failed |
| venc | `MI_VENC_AllocCustomMap` | when the second buffer could not be mapped, the first stayed mapped and the next call reported success |
| venc, isp, scl, ldc, vdec | destroying a device | reported success when the driver refused and no device was left |
| ai, ao | `GetI2SConfig` | sent the set command, so it never returned the settings and could change them |
| ai | `SetGain`, `SetMute` | more than 8 values overflowed the stack |
| ai | `Read` | false "buffer lost" warnings; a division by zero and a lost buffer when the buffer information call failed |
| ai | `EnableChnGroup` | reported success without a file descriptor for the channel, so every `Read` failed |
| ai | `DisableChnGroup`, dump files | leaked list entries and files, closed files that were not open |
| ai, ao | first call | cleared only part of its data, overflowed the heap when the chip reports no device, and was not safe from two threads |
| ao | `Write` | divided by zero for an unknown format or rate; the wait time overflowed above 4294 bytes |
| ao | `SetMute` | always failed on a second SoC |
| ao | `GetTimestamp` | ignored a failed clock call |
| cam_os | `CamOsThreadCreate` | returned a handle when the thread could not be created |
| cam_os | `CamOsPrintString` | used the text as a format |
| cam_fs | `CamFsOpen` | reported success when the file could not be opened |
| ipu | `CreateCHN` | a model with more than 60 tensors or 10 dimensions overflowed the heap |
| ipu | `CreateCHN` | tensor tables and names outside the model file were read |
| ipu | private buffers | a failed allocation was used and released twice |
| ipu | `PutInputTensors2`, `PutOutputTensors2` | the batch number was not checked |
| ipu | default memory reader | the offset was added to the wrong side of the copy |
| vdf | `GetChnAttr` | kept both locks when the algorithm library failed, so the next call hung |
| vdf | `SetChnAttr` (virtual gate) | took the result size from the caller, which could overflow the result buffer |
| vdf | `CreateChn`, `Init` | leaked a handle and a buffer on errors |
| vdf | dump commands | path copied without a limit; endless loop when the file could not be written |
| isp | loading tuning and calibration files | a damaged file crashed the program or never ended |
| isp | `IQ_ApiExecuteCmd` | more than 6 parameters overflowed a buffer |
| isp | `Free_IQDataBuf` | gave a 4-byte object to an 8-byte call |
| isp | `GENERAL_SetIspApiData`, `GENERAL_GetIspApiData` | the table index was not checked |
| iqserver | `SetApi`, `GetApi`, `SetIQDataPath`, serial commands | requests with wrong lengths or too many parameters overflowed buffers |
| iqserver | `GetApi`, custom command | a wrong parameter count or length made the server read past the request |
| iqserver | `GetJpeg`, `GetISPOutput`, `GetSCLOutput` | left encoder channels and ports open after errors |
| iqserver | raw pictures | a count of 0 ran until the memory was used up |
| cus3a | `CUS3A_Enable...`, `CUS3A_RegInterface...` | a channel number above 7 wrote past a table |
| cus3a | exposure start, focus, release | unchecked allocation, NULL pointer and index used before its check |
| ispalgo | loading a tuning file | read 8 bytes past a file that is too short, and leaked memory when it was refused |
| ispalgo | several exposure, white balance and focus functions | divisions by zero at 0 fps and for empty statistics |
| ispalgo | `pAE_SetPlainExpTbl`, `pAF_SetAccWeight`, `AE_CombineMultiDevice` | more than 16 points or windows, or too many devices, wrote past a buffer |
| ispalgo | exposure getters | returned uninitialised values in part of the result |
| MD_LINUX | `MI_MD_Preproc` | with a region size set, cleared the wrong blocks or crashed; ours drops the small objects, so its results differ from SigmaStar's. It returned success when the comparison failed. It also leaked 3 KB per call and divided by an alignment of 0 |
| MD_LINUX | light switch detection | freed one buffer twice and freed the caller's buffer |
| MD_LINUX | `MI_MD_Init` | leaked on errors; a colour setting other than 1, a window outside the picture or an odd pixel count corrupted memory |
| MD_LINUX | `MI_MD_CCL` | never ended with a step of 0, read outside the map when it is one block wide or high, and crashed when called before `MI_MD_Run` |
| MD_LINUX | several | data shared between handles, missing lock and NULL checks in `MI_MD_SetParam` |

## Kept

- **sys, venc:** `MI_VENC_FreeCustomMap` returns "undefined" when nothing was allocated.
- **ai:** `Read` holds the channel lock while it waits, so `ReleaseData` or
  `DisableChnGroup` in another thread waits too. With no timeout and all buffers
  taken, this never ends. Enabling a group twice loses the buffers held.
- **ao:** `Close` can unmap the buffer while `Write` still copies.
- **vdec:** `GetUserData` returns one buffer shared by all channels.
- **ipu:** a model file that ends early is accepted; `CreateDevice` goes on after
  a driver error.
- **vdf:** `SetChnAttr` reports success when the algorithm library refuses the
  parameters. After a failed `MI_MD_Run` it still delivers a result: in SAD mode
  that call only updates the background, and the comparison comes after it.
- **MD_LINUX:** light switch detection returns an error once it finds objects, and
  does not work in the SAD and frame difference modes. In SAD mode a learning rate
  whose low byte is below 20 makes every run fail. The limit on the number of
  objects is ignored. The SAD and frame difference modes use only the low byte of
  the learning rate.
- **shadow:** `MI_SHADOW_DisableInputPort` waits as long as the port is busy.
- **cam_os:** timers do nothing in user space, so delayed work never runs; no
  library uses it.
- **scl:** `MI_SCL_StretchBufOsd` returns an error, because the 2024 driver has no
  such command.
- **iqserver:** port 9876 has no authentication: whoever reaches it can change
  the picture settings, read pictures and write files. Start it only on a trusted
  network. The size of a `GetApi` answer is not checked against its 50 KB buffer.
- **isp:** 104 functions do not check an allocation; the day/night functions
  combine two results in a way that can hide an error.
- **cus3a:** with statistics grouped over several devices, the algorithm is told
  about more entries than were allocated.
- **ispalgo:** several formulas look wrong but decide the picture: statistics of
  several devices are averaged from the wrong samples, the short exposure of HDR
  uses the long exposure's table length, and the weight of the second light source
  is ignored in two white balance functions.
