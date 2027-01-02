# infinity2m (SSD201, SSD202D, SSR621Q): the user-space libraries

These 14 libraries are built from source in `userspace/infinity2m`. They are what
the NVR SDK of March 2020 ships in `mi_libs` and `ex_libs` for glibc:

| Library | Source |
|---|---|
| `libmi_disp`, `libmi_divp`, `libmi_gfx`, `libmi_sys`, `libmi_vdec`, `libmi_venc` | new, in the directory of that name |
| `libmi_panel` | new, with iniparser 3 (MIT, `LICENSE.iniparser`) inside, as in SigmaStar's |
| `libmi_sed`, `libmi_wlan` | new |
| `libmi_common`, `libcam_os_wrapper`, `libcam_fs_wrapper` | the files of infinity6e with `CAM_OS_API_2019`; the `cam_os` files are GPLv2 |
| `libmi_ipu` | the file of infinity6b0 with `IPU_API_2019` |
| `libcjson` | cJSON 1.7.7 (MIT), the version SigmaStar built |

The output of the shared files for infinity6b0 and infinity6e is the same as before. infinity6b0 has some of the bugs
below in files of its own or, for the size of the firmware in `libmi_ipu`, behind `IPU_API_2019`.

## Building

    make -C userspace CHIPARCH=infinity2m CROSS_COMPILE=arm-linux-gnueabihf- OUT=/some/dir

makes a `.so` and a `.a` of each. The same sources compile for glibc and for musl.
SigmaStar's uClibc set has ten of these libraries with exactly the same exported
functions; the sources use nothing that uClibc lacks, but were not built with it.
The libraries of one SDK belong together with its modules: the numbers of the
`ioctl` calls are places in a table of the module and change from release to release.

## Differences from SigmaStar's

- Every library carries its own name (SONAME), `libmi_sys.so` and so on; of SigmaStar's only `libcjson.so` does. A
  program linked with `-lmi_sys` asks for the same file with both. One linked with the path of the file asks for
  that path with SigmaStar's and for the plain name with ours.
- A library that calls mathematical functions names `libm`. SigmaStar's audio libraries do so too, except
  `libAED_LINUX`, see [audio-libs.md](audio-libs.md). None of the libraries on this page needs it.
- The public headers in `include/infinity2m` are of a later SDK. What this SDK's
  libraries do otherwise:
  - `MI_DISP_ClearInputPortBuffer` has one more parameter, `bClrAll`; it is ignored.
  - `MI_WLAN_Close` has no parameter and `MI_WLAN_GetStatus` only the status:
    `userspace/infinity2m/include/mi_wlan.h`.
  - `MI_VENC_FrameHistoStaticInfo_t` has a mutex at its end in this SDK (92 bytes, 48 in
    the header).
  - `MI_DBG_LEVEL_e` numbers the last two levels differently.
- `libmi_ipu` lacks four functions that nothing calls (`neon_accelator_vector_*`
  without `_bias`).
- `libmi_panel`, `libmi_sys` and `libmi_wlan` read numbers with `sscanf` and `fscanf`, not with
  their C99 names; the two differ only in `%a`, which is not used.

## How it was checked

**Machine code.** Built with SigmaStar's compiler (GCC 8.2.1) and options, each function was
compared with the one in SigmaStar's library. This is the state before the bugs below were fixed; the functions that
the fixes do not touch are still the same:

| Library | Same | The others |
|---|---|---|
| `libmi_common` | 199 of 199 | |
| `libcam_os_wrapper` | 141 of 143 | two have another gap before their constants |
| `libcam_fs_wrapper` | 5 of 5 | |
| `libmi_sys` | 49 of 49 | |
| `libmi_disp` | 50 of 51 | `MI_DISP_ClearInputPortBuffer`: the extra parameter |
| `libmi_divp` | 11 of 11 | |
| `libmi_gfx` | 9 of 9 | |
| `libmi_panel` | 58 of 61 | a jump label, a line number in a message, one function of the compiler |
| `libmi_vdec` | 26 of 26 | |
| `libmi_venc` | 78 of 78 | and three calls of newer versions, see [mi_venc.md](mi_venc.md) |
| `libmi_ipu` | 52 of 56 | the four functions that nothing calls are left out |
| `libmi_sed` | 29 of 29 | |
| `libmi_wlan` | 86 of 86 | |
| `libcjson` | 103 of 104 | `parse_number`: place of its constants |

Data, exported names and the types in the debug information are the same too, except for the
differences above. No function rests on reading alone.

**`ioctl` calls.** Each call has the number and structure of the function with the same
name in the module's own table.

**Release build.** GCC 13.3, for glibc and for musl: no warnings.

**Running.** In an emulated SSR621Q with SigmaStar's kernel modules, first with SigmaStar's
libraries and then with these: 34 tests of the system, decoder, display, framebuffer, graphics,
scaler, JPEG and sound modules, with return values, pictures in memory, screenshots and the register writes
of the modules. All pass, and 32 give the same result as with SigmaStar's libraries. The other two depend on
timing:

- `divp`: four checksums and the pictures behind them change from run to run with both. In 40 runs of each the
  usual two results came 34 times, and a rarer one 6 times, with SigmaStar's libraries and with these.
- the scene with 16 cameras: on a busy host a screenshot shows some cameras one picture earlier or later, with
  both. In five more runs of each on a quieter host nothing differed.

The SDK's own demos were run in the same way: `gfx`, `disp_ut`, `vdec_v3`, `geo_vdec`, `divp_ut`. Pictures of
`gfx` and `disp_ut` with a still picture are the same; the others play for some seconds and differ only in the order of their
threads' messages, in buffer addresses and in the moment of the screenshot. The demo `venc` stops the
kernel with both: `MI_VENC_Query` on a channel whose output ring does not exist yet reaches a
`BUG()` in `mi_sys`. This is a bug of the module `mi_venc`, not of the library.

`libmi_wlan` was run with stand-ins for the Wi-Fi programs: the same commands and the same answers
as SigmaStar's. No real Wi-Fi was used.

**Not run:** `libmi_ipu` (the SSR621Q has no usable IPU) and `libmi_sed` (needs the detection
library `mi_vdf`): their machine code was compared, and the fixes below were tried with stand-ins. H.264 and H.265 encoding is refused by the
chip's module. The musl build runs the
same tests in the emulated machine with the same results; the libraries that the recorder program uses (`libmi_common`, `sys`,
`ao`, `gfx`, `divp`, `vdec`, `ai`, `disp`, `panel`, `venc`) also run on a real recorder. The others were not tried there.

**The fixes.** The fixed bugs were shown with SigmaStar's libraries and were gone with these, in the emulated
machine. The Wi-Fi library ran with stand-ins for the Wi-Fi programs. The stream mode of the decoder and the light of the
panel ran with the modules, the conversion of `libmi_ipu` as a program of its own; frames that the module refuses, screen frames (the module
refuses them always), encoder packs, statistics and `libmi_sed` with a stand-in for the module or for `mi_vdf`. By
reasoning only: the size of the `libmi_ipu` firmware, the overwritten lock of the encoder statistics and the lock of
`libmi_wlan` with musl. The tests
above were repeated: the results are SigmaStar's, but for the changing ones of `divp`, which in 8 runs of each
changed in the same places with both.

## Newer SigmaStar versions

The libraries of the SDK of 2020-12 were compared with those of 2020-03, function by function. What a system with
SigmaStar's modules of 2022 uses of `libmi_sed`, `libmi_wlan` and `libcjson` is not known: it has no such files.

| Library | In 2020-12 | Here |
|---|---|---|
| `libcjson` | the same code | |
| `libmi_wlan` | `MI_WLAN_GetStatus` of a station gives the signal strength (`RSSI`), 0 to 100 | taken. 0 at -100 dBm and below, 100 from -50 dBm on, read from `/proc/net/wireless`; 0 as well when the driver does not tell |
| `libmi_wlan` | the commands for the password can use the number of the network a second time; the newer `wlan.json` sets `key_mgmt WPA-PSK` that way | taken, both files work |
| `libmi_wlan` | names with spaces, memory of the references in the file, unknown lines in the list of stations, limits of the lists | fixed here before |
| `libmi_sed` | finds motion with the IVE unit, without the detection library, and tells the encoder through `MI_VENC_SetSmartDetInfo` | not taken: no SDK or module set for these chips has `mi_ive` or `libmi_ive`, so it cannot run. Its other functions differ in offsets and line numbers only |

The newer `libmi_wlan` was tried like the old one, with stand-ins for the Wi-Fi programs and for
`/proc/net/wireless`.

- `libmi_divp` of the 2020-12 SDK is the same as this one, function by function.
- `libmi_gfx` of the 2020-12 SDK adds `MI_GFX_DrawLine` and `MI_GFX_SetPalette`; the other functions are the same. Both are
  taken, see [mi_gfx.md](mi_gfx.md).
- `libmi_ai` and `libmi_ao`: see [audio-ko.md](audio-ko.md).

The `ioctl` numbers of these four are the same in 2020-03 and 2020-12: programs with the library of either version run
with these modules.

## SigmaStar's bugs

The last column tells which are fixed here. The others are kept: they do no harm in a working program, or a
program may rely on them. Interfaces and return values of valid calls are the same as SigmaStar's.

### Worth fixing (29)

| Library | Function | What happens | When | Now |
|---|---|---|---|---|
| disp | `_mi_disp_GetScreenFrame` | when the ioctl fails the function still returns 0 and the MMA buffer it allocated is never freed | MI_DISP_GetScreenFrame with a failing kernel call | fixed |
| disp | `_mi_disp_ReleaseScreenFrame` | passes the address of the pointer (&pavirAddr) to MI_SYS_Munmap instead of the mapping, and takes success (0) of MI_SYS_Munmap and of MI_SYS_MMA_Free as failure: the mapping is not released, or the buffer is not freed and 1 is returned | every MI_DISP_ReleaseScreenFrame | fixed |
| vdec | `MI_VDEC_CreateChn`, `MI_VDEC_DestroyChn` | in stream mode the 512 KB framing buffer of a channel is never freed, and the codec is stored only when the buffer is first allocated: a channel destroyed and created again with another codec is cut into frames with the old codec's rules | application that changes a stream-mode channel from H.264 to H.265 | fixed |
| vdec | `MI_VDEC_CreateChn`, `StartChn`, `StopChn`, `SendStream` | the channel number is not checked before the table of 33 entries is written | channel above 32 | fixed |
| vdec | `MI_VDEC_SendStream` | with a framing buffer that is full and no frame start in it, or a full remainder, the caller hangs for ever in a loop that prints "Need To Panic" | stream mode, a frame above 512 KB | fixed |
| sys | `read_yuv_file`, `write_yuv_file` | for the 4:2:0 format the chroma plane is read and written with the height of the picture, not half of it: reading fails at the end of the file (or takes the next picture's data) and writes past the plane | every use with a YUV 4:2:0 picture | fixed |
| venc | `MI_VENC_GetModParam`, `MI_VENC_SetModParam` | the ioctl carries only the first 4 bytes (the module type) of the structure, and GetModParam never copies the answer to the caller: neither does anything useful (together with mi_venc) | always | kept: the module refuses both calls, whatever the library sends |
| venc | `MI_VENC_GetLastHistoStaticInfo` | writes through the pointer before checking it for NULL; the saved structure contains the mutex that protects it, so the locked mutex is overwritten with what the kernel returned | every call with the statistics enabled | fixed |
| venc | `MI_VENC_ReleaseStream` | reads pstStream->hMiSys before the NULL check; the stream is given back as many times as u32PackCount says (the size of the caller's array) and not as many as were received | an application that offers more than one pack | fixed |
| panel | `MI_PANEL_SetBackLight` | sends the number of MI_PANEL_DeInit (1) instead of its own (6), and the module refuses that with an argument: the call never works | every call | fixed: the number is right; the panel driver of this chip has no light switch and answers with an error |
| panel | `_MI_PANEL_ParseIniFile` | copies 48 bytes from m_pPanelName without a check: crash when the key is missing, reads past a short name; the frame rate divides by m_wPanelHTotal * m_wPanelVTotal: 0 when either is missing; part of the display attributes is left uninitialized | LCD environment variable set and an incomplete panel file | fixed |
| panel | `ParserStringToArray` | counts only the values that begin with a digit but stores all: "ff" without 0x writes past the table into the text it is still reading | panel file with such a command buffer | fixed |
| common, cam_os | `CamOsThreadJoin` | does not free the thread's handle | one small block per joined thread | kept: shared with infinity6e, a few bytes for each thread; a program that joins twice would use freed memory |
| ipu | `neon_accelator_vector_1_bias`, `neon_accelator_vector_2_bias` | the loaded values are thrown away: the conversion of 16-bit results to float calculates with whatever is in the register | an output whose number of elements is not a multiple of 4: the last 1 to 3 values are garbage | fixed |
| sed | `MI_SED_DestroyChn`, MI_SED_CreateChn (error path) | clear the channel with 0, and 0 is a valid encoder channel (free is -1): after the first use of a channel number every target entry points at encoder channel 0, attaching fails with "busy" and the regions go to channel 0 | destroy a channel and create it again while another one exists | fixed |
| sed | `_MI_SED_BindYUVtoVDF` | joins the two parts of the frame rate with & instead of \|: always 0 | every start | fixed |
| sed | `_MI_SED_SetVencParam` | a region that disappeared is not switched off at the encoder | fewer moving objects than before | fixed |
| cjson | `cJSON_Minify` | version 1.7.7 of cJSON reads (and copies) past the end of the text at an unterminated string or comment (CVE-2019-11834, CVE-2019-11835, repaired in 1.7.11; take a newer cJSON) | libmi_wlan calls it on the Wi-Fi configuration file | fixed |
| wlan | `__CMD_CONNECT_infra` | puts the network name and the password into a shell command without quoting them: $(...), `...` and " in either of them run as a command (as root) | MI_WLAN_Connect with such a name or password | fixed |
| wlan | `_SCAN_PARSER_ESSID` | copies the name without a limit into 128 bytes: 32 bytes printed as \xNN with the quotes are 130 | MI_WLAN_Scan near an access point with such a name, with iwlist of Wireless Tools 30 (the one of SigmaStar's SDK, version 29, prints the bytes as they are, 34 at most); the next fields are overwritten | fixed |
| wlan | `_CMD_SCAN`, _CMD_STATUS_sta (wlan_resolver.c) | the table index comes from the first letters of the line without a check: other characters read, and may call, what is before or behind the table | an empty line or one with digits in the output of iwlist or wpa_cli | fixed |
| wlan | _CMD_SCAN (wlan_resolver.c) | reports the index of the last access point as the number: one too few, and "failed" with exactly one | every scan | fixed |
| wlan | `_CMD_STATUS`, `_CMD_STATUS_ap_sta` | the limit for the number of stations is read from a structure on the stack that nobody filled in | MI_WLAN_GetStatus in AP mode | fixed |
| wlan | `__CMD_INIT_env` | frees a string that belongs to the JSON tree when the variable was not set before; it is freed again in MI_WLAN_DeInit | variable of "env" that is not set yet | fixed |
| wlan | `resolverParse` | the file read is not terminated with 0 before it is parsed; the file is never closed | every start | fixed |
| wlan | `_MI_WLAN_Init` | results of the parser and composer are not used: with a missing configuration file an empty command runs and MI_WLAN_Init reports success | missing or damaged file | fixed |
| wlan | `_CMD_VERSION` | the end mark of the variable arguments is missing: the wrapper goes on with whatever follows on the stack | MI_WLAN_GetWlanChipVersion: crash or a wrong text | fixed |
| ipu | `MI_IPU_CreateDeviceWrap` | the size of the firmware file is not compared with the 6 MB buffer it is read into | a firmware file above 6 MB | fixed |
| ipu | `_MI_IPU_DefaultReadFunc` | the end of the file before the wanted size counts as success | model or firmware file cut short: the network runs on whatever the memory held | kept: the size of a model includes filling that a file may lack, a check could refuse files that work |

### Others (29)

| Library | Function | What happens | When | Now |
|---|---|---|---|---|
| vdec | `get_next_frame_start_position` | reads up to 4 bytes at the start position and does not check that the data is that long; a new frame starts at every slice NAL, so pictures of several slices are cut into one "frame" per slice; only NAL types 1 and 19 count as H.265 pictures | stream mode | the length is checked; the cutting at slices is kept, it decides what the decoder gets |
| vdec | `MI_VDEC_GetUserData` | the data is returned in one static buffer shared by all channels and threads | two threads reading user data | kept |
| sys | `_MI_PRINT_GetDebugLevel` | if the file does not hold a number the level returned is an uninitialized variable; the file is opened and read again for every message |  | kept |
| sys | `MI_SYS_MMA_Alloc` | "heap#name": the buffer name is handed to the kernel as an offset into the heap name plus 1 instead of a pointer (check together with mi_sys) | heap names with # | not a bug: the module expects the offset |
| sys | `MI_SYS_GetChnMMAConf` | the caller's buffer is filled from an uninitialized structure when the ioctl fails |  | kept |
| venc | `MI_VENC_GetFd`, `MI_VENC_CloseFd`, `MI_VENC_DestroyChn` | CloseFd is empty and DestroyChn does not close the poll descriptor: it stays open for the life of the process, and a channel created again gets the old one | application that creates and destroys channels: one descriptor per channel number, 16 at most | kept |
| venc | MI_VENC_* with a channel number | only ReleaseStream checks the channel (0..15) before the tables of 16 are used | channel out of range | fixed |
| venc | `MI_VENC_CreateChn` | the three mutexes of a channel are initialized again on every call, also when the channel exists and another thread holds them | calling CreateChn twice | kept |
| panel | `_MI_PANEL_LoadLcmConfig` | always reports success, so the "load panel failed" message of MI_PANEL_Init never comes |  | kept |
| panel | `strstrip_for_getstring` | a key with a blank in it is copied to a 1025-byte buffer without a length check | key longer than 1024 characters, not from this library's own calls | kept |
| panel | `dictionary_getVal`, `iniparser_getVal` | the wanted position is added to the found one without a check against the size | position past the end | kept |
| common, cam_os | `_CamOsIdrInit` | clears both tables also when their allocation failed: writes to address 0 | out of memory at start | kept |
| common, cam_os | `_CamOsIdrRemove`, `_CamOsIdrFind` | the ID is not checked against the 65536 entries | bad ID | kept |
| common, cam_os | `CamOsMathDivU64`, `CamOsMathDivS64` | write the remainder without checking the pointer for NULL (fixed in later versions) | caller that passes NULL | kept |
| common | `MI_OS_SemaphoreTimedDown`, `MI_OS_WaitCondTimed` | a nanosecond value of exactly 1000000000 is not carried over: the wait fails at once with EINVAL | one chance in a billion per call | kept |
| common | `MI_OS_WaitCondTimed` | does not tell a timeout from other results (compare mercury6) | every timeout | kept |
| common | `MI_OS_MathDivS64` | divides as unsigned: wrong for negative numbers | negative dividend or divisor | kept |
| common | `MI_OS_MsSleep` | the product milliseconds * 1000 overflows 32 bits | sleeps over 71 minutes | kept |
| sed | `_MI_SED_GetVDFResult` | does not give the result back when detection is disabled in it | result with u8Enable = 0 | kept: the detection library never gives such a result |
| sed | `MI_SED_CreateChn`, `MI_SED_DestroyChn` | with the CNN type creation reports success though nothing was started, and destroying joins a thread that never existed | eType = E_MI_CNNOBJDETECT_ALGOPARAM | kept |
| sed | `_MI_SED_WorkThread` | waits up to one second for the start signal but does not test the state under the lock: a start or stop between the test and the wait is seen a second later | start and stop | kept |
| wlan | `_CMD_STATUS_ap_lease` | strcpy of strtok's result without a check for NULL; the file stays open when it has a short line | a short line in the lease file | fixed |
| wlan | `InitResolver` | "id" and "ip_address" have the same first letter: the parser of "id" is replaced, and the id is never filled in | MI_WLAN_GetStatus in station mode | fixed |
| wlan | _CMD_CHANNEL (wlan_composer.c) | prints the channel number as a text | the function that would call it, _MI_WLAN_SetChannel, is not used | kept |
| wlan | `_CMD_SetWrapper`, `__CMD_option_refs`, `_CMD_ScriptWrapper` | lose memory at every command (copies of the options, the text of a reference, the script name) | every command | fixed |
| wlan | `MI_WLAN_Init`, `MI_WLAN_DeInit` | with a NULL parameter the mutex is unlocked before it exists; DeInit destroys it locked, later calls use the destroyed one | wrong order of calls | fixed |
| wlan | `MI_WLAN_SetNetworkType` | does nothing but check the state | every call | kept |
| ipu | `MI_IPU_Invoke` | for outputs converted to float the second address goes to the kernel uninitialized | such an output | kept |
| ipu | `MI_IPU_CreateCHN`, `MI_IPU_DestroyCHN` | take a lock that only MI_IPU_CreateDevice initializes, before they test that this was called | wrong order of calls | kept |

Found while fixing, not in the list above, and fixed as well:

- sys: `is_in_yuv_file_end` took the result of `fseek` for the position: it always said yes and went back to the
  start of the file.
- vdec: a frame that the module refuses for another reason than a full buffer was sent again for ever once 512 KB
  were waiting.
- vdec: in stream mode `MI_VDEC_SendStream` returns success as soon as it has taken the data. A frame that is above
  512 KB or that the module refuses is dropped with a message; an error means that nothing was taken, so the data
  can be sent again. Only a channel stopped during the call gives an error with a part taken, as before.
- vdec: `MI_VDEC_SendStream` ignored its time and reported a full stream buffer at once. See "Waiting for room".
- divp: `MI_DIVP_StretchBuf` crashed without a crop window, which the module takes as the whole picture.
- wlan: `MI_WLAN_Connect` took the answer FAIL as network 0 and reported success. `MI_WLAN_DeInit` freed the
  configuration also when its script failed, and the next call used it. After `MI_WLAN_DeInit` without
  `MI_WLAN_Close` the device still counted as open, and the next call used the freed configuration.
- wlan: `MI_WLAN_Connect` took a password with a line break or another control character, and saving the
  configuration damaged `wpa_supplicant.conf`. It returns `MI_WLAN_ERR_ILLEGAL_PARAM` now.
- wlan: `MI_WLAN_Scan` reported 64 networks when the shell could not be started; now 0 and an error. A network name
  with a line break could add networks that do not exist; now a network needs a number and a valid address, and a
  name its closing quote (a name with a line break comes back empty). The mode of a network was always "unknown":
  `iwlist` writes `Master`, the library looked for `master`.
- wlan: `MI_WLAN_Connect` after `MI_WLAN_Close` ran an empty command and reported a connection. This, an unknown
  network type and a password with unknown security are now `MI_WLAN_ERR_ILLEGAL_PARAM` in `MI_WLAN_Open` and
  `MI_WLAN_Connect`. Without an `MI_WLAN_Open` before, `MI_WLAN_Connect` still connects as a station: programs that
  start wpa_supplicant themselves depend on it.
- wlan: `MI_WLAN_GetStatus` returned success when the tool it asks could not be started. A station without a
  connection and an access point without clients are still a success.
- wlan: a NULL pointer crashed `MI_WLAN_Open`, `GetStatus`, `GetWlanChipVersion` and `Connect` (the handle).
- wlan: every `MI_WLAN_Init` added the values of "env" to `PATH` and `LD_LIBRARY_PATH` once more, and a name without
  a value crashed it.
- sed: a region cut to nothing at the edge of the picture was switched on with a height or width of 0. Detaching an
  encoder channel, stopping and destroying left the regions switched on.

`MI_WLAN_Scan` still returns the name with the quotes that `iwlist` puts around it; take them off before
`MI_WLAN_Connect`. Bytes that iwlist 30 prints as \xNN are decoded; iwlist 29 has no such form, and its names are
taken as they are. The library asks `iwlist --version` once to know which one it has. A name with other bytes than
printable ASCII goes to `wpa_supplicant` in hexadecimal.

### Waiting for room

The last argument of `MI_VDEC_SendStream`, when the stream buffer of the channel is full:

| Time | Picture mode | Stream mode |
|---|---|---|
| 0 | `MI_ERR_VDEC_BUF_FULL` at once | the data stays in the library's buffer of 512 KB, success at once; when it does not fit there, the call waits until it does |
| above 0 | waits up to that many ms, then `MI_ERR_VDEC_BUF_FULL` | waits up to that time in all, then as above; when the data does not fit and nothing of it was taken, `MI_ERR_VDEC_BUF_FULL`. With a part taken it waits until the rest fits |
| -1 | waits until there is room | the same |

Other negative times count as 0. The module has nothing to wait on, so the call sleeps and tries again. The timer of
this kernel ticks every 10 ms: the room is seen up to 10 ms late, and a wait can last up to 10 ms longer, on a busy
processor more: 20 ms became 43 to 58 on average in QEMU with 16 cameras sending without a pause. The wait
ends with `MI_ERR_VDEC_CHN_NOT_START` (`E_MI_ERR_FAILED` in stream mode) when the channel is stopped, also when it is
started again at once. No lock is held that stopping, destroying or another channel needs.

A program that feeds several cameras from one thread waits for each full one in turn: with 20 ms and one camera that
stands still, the others get their pictures up to 20 ms later in each round. Such a program can use 0.
