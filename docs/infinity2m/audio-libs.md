# infinity2m audio libraries

The audio input and output libraries and the audio algorithms of the infinity2m (SSD201, SSD202D, SSR621Q), from the NVR SDK
of March 2020. All ten are built from source as `.so` and `.a`; no SigmaStar object is used.

| Library | SigmaStar's version | Source |
|---|---|---|
| libmi_ao, libmi_ai | project_commit.e39ce17 | `infinity2m/libmi_ao`, `infinity2m/libmi_ai` |
| libg711 | | `infinity2m/libg711/lib.mk` |
| libg726 | | `infinity2m/libg726/lib.mk`, on SpanDSP's G.726 |
| libSRC_LINUX | 2019-05-13 | the files of infinity6e |
| libAEC_LINUX | 2019-05-13 | the files of infinity6c and infinity6e, older parts behind switches |
| libSSL_LINUX | 2019-07-23 | the files of infinity6e |
| libAPC_LINUX | 2019-11-04 | the files of infinity6b0, own version of the gain control |
| libBF_LINUX | 2019-06-10 | the files of infinity6e with `BF_NO_VAD`: this version has no voice detector |
| libAED_LINUX | 2019-09-25 | the files of infinity6e, infinity6c and infinity6b0, with the gain control of that date (`AGC_HISTORY`) |

The switches are explained in the `lib.mk` of each library. `SIGMASTAR_BUGS` keeps mistakes of SigmaStar's that the other chips'
builds have corrected. Only libSSL_LINUX is still built with it; to compare with SigmaStar's libraries, turn it on for
libAPC_LINUX, libAED_LINUX and libg711 too.

## How it was checked

libmi_ao and libmi_ai: machine code compared, built with the SDK's compiler (GCC 8.2.1). libmi_ao: 70 of 70 functions are the
same. libmi_ai: 106 of 109; `_MI_AI_DoSsl` has the same length and one pair of branches in the other order, `MI_AI_GetFrame` and
`MI_AI_SetVqeAttr` differ by the corrections below.

The others run next to SigmaStar's library under qemu-arm with the same input: tones like speech, noise, silence, full scale and
random samples, all sample rates and channel numbers, random settings, settings changed on the way, wrong parameters. Every output
sample, result and printed line is compared, and for most libraries the state inside.
The numbers are from before the corrections in the list of bugs; "After the corrections" says what was repeated.
Not compared: the lines of libAED_LINUX with its buffer sizes (ours are other sizes) and its repeated chip check, and its gain control with
settings that make SigmaStar's crash or read past a table.

| Library | Compared | Different |
|---|---|---|
| libg711 | 91 tests, all 65536 samples and all codes among them | 0 |
| libg726 | 14400 calls, 7.5 million samples, all rates and packings | 0 |
| libSRC_LINUX | 960 runs | 0 |
| libAEC_LINUX | 800 runs | 0 |
| libSSL_LINUX | 2390 runs | 0 |
| libAPC_LINUX | 1640 runs | 0 |
| libBF_LINUX | 400 runs | 0 (see below) |
| libAED_LINUX | 446 runs, and 420 of its gain control and noise reduction alone | 0 (see below) |

Most of these runs took Ne10 from an object of SigmaStar's. Repeated with our own Ne10, all is the same too: 600 runs of libSSL_LINUX, 400 of
libAEC_LINUX, 200 of libBF_LINUX, 480 of libAPC_LINUX, 160 of the gain control in libAED_LINUX.

On the emulated recorder (whole machine, SigmaStar's kernel modules) the audio output and input tests give the same files. The input
test sends a known signal through all libraries; SigmaStar's libAED_LINUX needs libm loaded before it for this, see below.

### The shipped build against SigmaStar's files

The same comparison with the files themselves: ours from the release compiler (GCC 13.3), SigmaStar's untouched, both with the
glibc of the firmware. Speech-like sound with pauses, noise, silence (exact zeros and steps of 1) and full scale (sine, square-like
noise, clipped sine), typical settings.

| Library | Runs | Compared | Different |
|---|---|---|---|
| libAPC_LINUX | 8 and 16 kHz mono of 300 s, 16 kHz stereo and 48 kHz of 60 s; noise reduction (each `user_mode`), equalizer with high-pass filter, and gain control alone, and all three together; 32 runs of 60 s with random settings | 295.7 million samples | 0 |
| libBF_LINUX | 8 and 16 kHz, 60 s | 11.5 million samples | 0 with SigmaStar's stack entries cleared, see below |
| libSSL_LINUX | 8 and 16 kHz, 120 s | 963 directions | 0 |
| libAED_LINUX | 8 kHz mono and 16 kHz stereo, 60 s | 9.6 million samples and results | 0 |

`NE10_PLAIN_ORDER` is needed for this. The copy of Ne10 that the chips share adds in the order that the compiler of the infinity6c
library chose; SigmaStar's infinity2m libraries add as the published source does. The results differ in the last bit, and what follows can
enlarge that. Without the switch, 60 s at 16 kHz gave:

| libAPC_LINUX | Speech, largest / RMS | Noise | Silence | Full scale |
|---|---|---|---|---|
| noise reduction | 1 / 0.015 | 3 / 0.054 | 0 | 840 / 12.5 |
| equalizer | 1 / 0.017 | 1 / 0.015 | 0 | 1 / 0.022 |
| gain control | 1 / 0.010 | 2 / 0.013 | 0 | 1 / 0.030 |
| all | 1 / 0.013 | 2 / 0.039 | 0 | 379 / 5.1 |

The difference did not grow with time; the large ones came in bursts, with the noise reduction on. libBF_LINUX was
the reason to look further: its matrix inversion turned the same last bits into differences as large as the signal.
`-ffast-math` does not help, as each compiler version chooses another order.

Four differences are left:

- **libAED_LINUX, FFT of the detector.** SigmaStar's uses another FFT there, ours Ne10. The numbers of the first table were measured with
  SigmaStar's FFT and order of additions in the test build. With our own FFT the
  detections and output samples are still the same (62026 calls with random settings, 37 of them with a detection); the scores differ by less than 0.00001.
- **libBF_LINUX, noise covariance.** SigmaStar's matrix product reads entries of its stack that nobody has written. They hold remains of
  the calls before, by their values halves of double precision numbers, up to 1.5e13, in every third block or so. So the result hangs on
  the compiled code of the functions called before, and source cannot repeat it. Ours takes the entries as 0, like the later versions, and the comparison is with SigmaStar's library after these entries were cleared in it. Against the untouched library half of
  the samples differ, by as much as the signal itself: do not expect the same sound from the two.
- **libAED_LINUX, loading.** SigmaStar's library uses `sin`, `log` and others without naming libm, so libmi_ai cannot load it
  ("Can not load libAED_LINUX.so!") unless the program has libm already. Ours names it.
- **libAED_LINUX, memory.** SigmaStar's `MI_AED_Init` does not clear all of its buffer from `malloc`, so what it does afterwards can
  depend on what was there before. In one test with several handles in a row the next `MI_AED_Run` crashed; with the memory cleared it
  did not. Ours clears it.

SigmaStar's libAED_LINUX of December 2020 (SDK for the SSD20x) is another version: it gives other sound for the same input, and it
exports `IaaApc_...` and `IaaSrc_...` too. Ours follows the one of March 2020 and has neither.

In a static link the gain control, noise reduction and rate converter inside libAED_LINUX have their own names, see the list of bugs.

Left out, as nothing can reach it: dereverberation and voice detection in libAPC_LINUX and libAED_LINUX, the second way of gain
control in libAED_LINUX (with the noise reduction's gains; the detector never selects it), a slow noise average in libBF_LINUX that
is never read. Noise reduction of stereo sound inside libAED_LINUX is not the same as SigmaStar's; the detector only uses mono.

### After the corrections

For input that does not meet a corrected bug, the samples are still equal to SigmaStar's:

- libAPC_LINUX as shipped: 66 million samples of speech, noise and full scale at 8, 16 and 48 kHz, 0 different.
- libAED_LINUX as shipped: 16 million samples and results at 8, 16 and 32 kHz. 17 samples at full scale differ, where SigmaStar's wrap
  to the other sign.
- libAEC_LINUX: 240 random runs, with resets at 16 kHz. Different: 3 runs at full scale, only in samples of the second channel
  that wrap in SigmaStar's.
- libAEC_LINUX, `IaaAec_VerifyKey` and `IaaAec_GenKey`: 40000 random keys, shorter, longer and with other characters, 0 different.
- libAPC_LINUX and libAED_LINUX with `SIGMASTAR_BUGS`: 250 random runs, 0 different.
- The other chips: all 412 files built before and after have the same contents.

## Newer SigmaStar versions

Compared with the SDK of 2020-12 and with the libraries that go with SigmaStar's modules of 2022.

| Library | 2020-12 | 2022 | Here |
|---|---|---|---|
| libAEC_LINUX, libBF_LINUX, libSRC_LINUX, libSSL_LINUX | the same file | the same file | nothing to take |
| libg711, libg726 | the same file | the same code and tables, without symbols | nothing to take |
| libAED_LINUX | other version, see below | the file of 2020-03 again | not taken |
| libAPC_LINUX | the same file | other version, see below | not taken |

libAED_LINUX of 2020-12 also exports noise reduction, gain control and the rate converter (`IaaApc_...`, `IaaSrc_...`), under the
names that libAPC_LINUX and libSRC_LINUX have, and its detector gives other levels. SigmaStar went back to the old one.

libAPC_LINUX of 2022 is the version whose source is in `userspace/infinity6e/libAPC_LINUX`: the same version marks and the same
34 functions. It is not the default here, because

- six functions of 2020-03 are gone: `IaaApc_SetDereverbMode`, `IaaApc_GetDereverbBuffer`, `IaaApc_GetDereverbHalfBufferSize`,
  `IaaApc_GetSpeechProb`, `IaaAgc_Release`, `IaaAgc_GetLibVersion`. `AudioAgcInit` has other fields;
- it changes the sound. Measured with a tone and noise, infinity6e's source with its chip check taken out against ours:

| | ours, 2019-11 | 2022 |
|---|---|---|
| gain control, `user_mode` 0 (built-in settings), tone of -40 dBFS | -28 at 48 kHz, no gain at 8 and 16 kHz | -27 at 8, 16 and 48 kHz |
| the same, tone of -10 dBFS | -4 at 48 kHz, no gain at 8 and 16 kHz | -8 at all three |
| gain control, `user_mode` 1, target -20, tone of -40 dBFS | -25 at 8 kHz, -27 at 16 and 48 kHz | -25 at all three |
| noise reduction, intensity 30 | at 48 kHz noise of 59 falls to 5 to 9, a tone of 3355 to 3100 to 3350 | at 48 kHz noise falls to 2 to 3, the tone to 1600 to 2200 |
| equalizer, `user_mode` 0 | gain 1 (fixed here) | silence |

  Its gain control is the better one below 48 kHz. A program that wants it can take infinity6e's source, with the chip number
  of infinity2m (`IC_VERSION`).

## SigmaStar's bugs

"kept" without a reason: an oddity that a working program may rely on, a text, or something that valid use does not meet.
"never in ours": the source did not repeat it.

| Library | Function | What happens | State |
|---|---|---|---|
| libmi_ai | `MI_AI_GetFrame` | a waiting time below -1 unlocked a mutex that was not locked | fixed |
| libmi_ai | `MI_AI_SetVqeAttr` | marked the channel after the last one as set when the settings were changed: the first call for that channel then failed, and after channel 7 the mark was written into the data of the next device | fixed |
| libmi_ao | device number check | the message says "AI dev" | kept |
| libSRC_LINUX | `IaaSrc_Init` | a wrong mode crashes | never in ours: it returns NULL |
| libSRC_LINUX | `IaaSrc_Run` | more than 1536 samples overflowed the buffers | fixed: -1 and a message |
| all with a chip check | chip check | `/dev/mem` stays open when `/dev/msys` is missing; a failed check is remembered | kept |
| libg711 | A-law decoder | the 32 quietest codes gave 0, sound below 256 was cut out | fixed: 8 to 248, as in G.711 |
| libg711 | µ-law encoder | samples above 32635 came out nearly silent | fixed: the loudest code |
| libAEC_LINUX | `IaaAec_Reset` | went on at 16000 Hz, whatever rate was set | fixed |
| libAEC_LINUX | `IaaAec_Reset` | a part of the state outlives a reset, so the sound after it is not quite that of a new handle | kept, because it would change valid use; `IaaAec_Init` clears all |
| libAEC_LINUX | `IaaAec_Config` | NULL printed a message and then crashed | fixed: returns -1 |
| libAEC_LINUX | `IaaAec_Config` | only the first mode and band are checked; the delay limit is 9, the message says 10 | kept |
| libAEC_LINUX | `delay_sample` below 0 | swaps the two output channels | kept |
| libAEC_LINUX | second channel | no comfort noise | kept |
| libAEC_LINUX | second channel | no limit at full scale, so loud samples wrapped to the other sign | fixed |
| libAEC_LINUX | comfort noise | one position for all handles | kept |
| libAEC_LINUX | canceller restart | the last bins keep their values | kept |
| libAEC_LINUX | messages | a wrong rate is reported as "is NULL"; `IaaAec_GenKey` prints a line for every wrong character, ten without `IaaAec_VerifyKey` | kept |
| libAEC_LINUX | `IaaAec_VerifyKey` | reads ten characters even when the key is shorter | never in ours: it stops at the end, the rest counts as zero bytes |
| libSSL_LINUX | `IaaSsl_Run` | a NULL sound buffer is reported, and then the old sound is processed again | kept |
| libSSL_LINUX | `IaaSsl_Init` | with `bf_mode` 1 and more than 14 samples between the microphones a table overflows | never in ours: it limits it |
| libSSL_LINUX | `IaaSsl_Config` | NULL crashes | never in ours: it returns an error |
| libSSL_LINUX | `IaaSsl_Config` | a new temperature changes only the largest delay | kept |
| libSSL_LINUX | `IaaSsl_Get_Direction` | an unclear result reads as 0 degrees | kept |
| libSSL_LINUX | analysis | a full sine period as the window, and the first half is multiplied by it twice | kept |
| libAPC_LINUX | gain control below 48 kHz | measures silence in all blocks but the first, so the gain follows a part of the sound only | kept, because it is heard in valid use and the control works: with settings of the program (`user_mode` 1) steady tones settle at nearly the same level at 8, 16 and 48 kHz. With `user_mode` 0 there is no gain at 8 and 16 kHz, in SigmaStar's too |
| libAPC_LINUX | `IaaApc_Reset` | every later `IaaApc_Run` failed | fixed: as after `IaaApc_Init`, so the settings have to be given again |
| libAPC_LINUX | `IaaApc_Config`, `IaaApc_GetSpeechProb`, `IaaApc_GetDereverbBuffer` | crash or return rubbish for a part that is not in the buffer | never in ours: it returns an error |
| libAPC_LINUX | equalizer with `user_mode` 0 | a gain 16 times too high, clipped from an amplitude of 2048 on | fixed: gain 1 |
| libAPC_LINUX, libAED_LINUX | both in one program | both export `IaaAgc_...`, and both use those of the library loaded first, which is another version | never in ours: they call their own |
| libBF_LINUX | noise covariance | uses unwritten stack entries, see above | never in ours: it takes 0 |
| libBF_LINUX | covariance | normalised with re² - im² instead of the sum | kept, because it changes the sound of every use |
| libBF_LINUX | `IaaBf_Run` | a NULL sound buffer prints "[SSL]" and works on the old sound or crashes; no check of the handle and the angle | never in ours: it returns -1 |
| libBF_LINUX | `noise_gate_dbfs` above 0 | reads past a table | never in ours: it takes 0 |
| libBF_LINUX | rates below 7000 Hz | the speech bins run past the end of the spectrum | kept |
| libAEC_LINUX, libSSL_LINUX, libAPC_LINUX, libBF_LINUX, libAED_LINUX | spectrum | the bin of half the sample rate is left out | kept |
| libAED_LINUX | loading | does not name libm, see above | never in ours: it does |
| libAED_LINUX | `MI_AED_Init` | does not clear its buffer, see above | never in ours: it does |
| libAED_LINUX | `MI_AED_Init` at 48 kHz | the rate converter inside refused frames of more than 1032 samples, 48 kHz needs 1536: `exit(1)`, the whole program ended | fixed |
| libAED_LINUX | `MI_AED_Init` | a wrong sample rate also ended the program with `exit(1)` | fixed: returns NULL |
| libAED_LINUX | detector | one state for all handles, and a new handle went on with that of the last | fixed |
| libAED_LINUX | `MI_AED_Uninit` | did not free the buffer of the rate converter | fixed |
| libAED_LINUX | gain control | gets an empty buffer in the first half second | kept |
| libAED_LINUX | gain control | when the gain falls, the first samples of the frame are raised by 0.5 dB; samples near full scale wrapped | fixed: limited |
| libAED_LINUX | gain control, 128 samples a call (`IaaAgc_...` alone) | a loud first half drops the measurement of the frame | kept |
| libAED_LINUX | gain control, noise gate | a setting of `noise_gate_attenuation_db` reads past a table; the detector does not use it | never in ours: it stops at the end |
| libAED_LINUX | `MI_AED_RunLsd` | does nothing in the first 62 calls, uses the same 256 samples for every block, makes stereo quieter with every block | kept, because the levels that programs set depend on it |
| libAED_LINUX | `MI_AED_SetSensitivity` | a wrong value returns success and clears the scores | kept |
| libAED_LINUX | `enable_nr` | is ignored | kept |
