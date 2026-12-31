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
builds have corrected; without it those are gone here too.

## How it was checked

libmi_ao and libmi_ai: machine code compared, built with the SDK's compiler (GCC 8.2.1). libmi_ao: 70 of 70 functions are the
same. libmi_ai: 107 of 109; `_MI_AI_DoSsl` and `MI_AI_GetFrame` have the same length and one pair of branches in the other order.

The others run next to SigmaStar's library under qemu-arm with the same input: tones like speech, noise, silence, full scale and
random samples, all sample rates and channel numbers, random settings, settings changed on the way, wrong parameters. Every output
sample, result and printed line is compared, and for most libraries the state inside.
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

Three differences are left:

- **libAED_LINUX, FFT of the detector.** SigmaStar's uses another FFT there, ours Ne10. The numbers of the first table were measured with
  SigmaStar's FFT and order of additions in the test build. With our own FFT the
  detections and output samples are still the same (62026 calls with random settings, 37 of them with a detection); the scores differ by less than 0.00001.
- **libBF_LINUX, noise covariance.** SigmaStar's matrix product reads entries of its stack that nobody has written. They hold remains of
  the calls before, by their values halves of double precision numbers, up to 1.5e13, in every third block or so. So the result hangs on
  the compiled code of the functions called before, and source cannot repeat it. Ours takes the entries as 0, like the later versions, and the comparison is with SigmaStar's library after these entries were cleared in it. Against the untouched library half of
  the samples differ, by as much as the signal itself: do not expect the same sound from the two.
- **libAED_LINUX, loading.** SigmaStar's library uses `sin`, `log` and others without naming libm, so libmi_ai cannot load it
  ("Can not load libAED_LINUX.so!") unless the program has libm already. Ours names it.

In a static link the gain control, noise reduction and rate converter inside libAED_LINUX have their own names, see the list of bugs.

Left out, as nothing can reach it: dereverberation and voice detection in libAPC_LINUX and libAED_LINUX, the second way of gain
control in libAED_LINUX (with the noise reduction's gains; the detector never selects it), a slow noise average in libBF_LINUX that
is never read. Noise reduction of stereo sound inside libAED_LINUX is not the same as SigmaStar's; the detector only uses mono.

## SigmaStar's bugs

Kept unless it says otherwise.

| Library | Function | What happens | Worth fixing |
|---|---|---|---|
| libmi_ai | `MI_AI_GetFrame` | a wrong timeout unlocks a mutex that was not locked | yes |
| libmi_ai | `MI_AI_SetVqeAttr` | marks the attributes as set at the index after the last channel, and again after a failed ioctl; an error message prints the device number twice | yes |
| libmi_ao | device number check | the message says "AI dev" | |
| libSRC_LINUX | `IaaSrc_Init` | a wrong mode crashes. **Ours returns NULL** | |
| libSRC_LINUX | `IaaSrc_Run` | more than 1536 samples overflow the buffers | yes |
| all with a chip check | chip check | `/dev/mem` stays open when `/dev/msys` is missing; a failed check is remembered | |
| libg711 | A-law decoder | the quietest codes give 0 | yes |
| libg711 | µ-law encoder | samples above 32635 come out nearly silent | yes |
| libAEC_LINUX | `IaaAec_Reset` | goes on at 16000 Hz, whatever rate was set | yes |
| libAEC_LINUX | `IaaAec_Reset` | clears only the first sample of the old sound | |
| libAEC_LINUX | `IaaAec_Config` | NULL prints a message and then crashes; only the first mode and band are checked; the delay limit is 9, the message says 10 | |
| libAEC_LINUX | `delay_sample` below 0 | swaps the two output channels | |
| libAEC_LINUX | second channel | no limit at full scale, so loud samples wrap; no comfort noise | yes |
| libAEC_LINUX | comfort noise | one position for all handles | |
| libAEC_LINUX | canceller restart | the last bins keep their values | |
| libAEC_LINUX | messages | a wrong rate is reported as "is NULL"; `IaaAec_GenKey` prints ten times | |
| libSSL_LINUX | `IaaSsl_Run` | a NULL sound buffer is reported, and then the old sound is processed again | |
| libSSL_LINUX | `IaaSsl_Init` | with `bf_mode` 1 and more than 14 samples between the microphones a table overflows. **Ours limits it** | |
| libSSL_LINUX | `IaaSsl_Config` | NULL crashes, **ours returns an error**; a new temperature changes only the largest delay | |
| libSSL_LINUX | `IaaSsl_Get_Direction` | an unclear result reads as 0 degrees | |
| libSSL_LINUX | analysis | a full sine period as the window, and the first half is multiplied by it twice | |
| libAPC_LINUX | gain control below 48 kHz | measures silence in all blocks but the first, so the gain follows a part of the sound only | yes |
| libAPC_LINUX | `IaaApc_Reset` | every later `IaaApc_Run` fails | yes |
| libAPC_LINUX | `IaaApc_Config`, `IaaApc_GetSpeechProb`, `IaaApc_GetDereverbBuffer` | crash or return rubbish for a part that is not in the buffer. **Ours returns an error** | |
| libAPC_LINUX | noise reduction, `NR_SPEED_HIGH` | mutes the sound | yes |
| libAPC_LINUX | equalizer with `user_mode` 0 | a gain 16 times too high | yes |
| libAPC_LINUX, libAED_LINUX | both in one program | both export `IaaAgc_...`, and both use those of the library loaded first, which is another version. **Ours call their own** | |
| libBF_LINUX | noise covariance | uses unwritten stack entries, see above. **Ours takes 0** | |
| libBF_LINUX | covariance | normalised with re² - im² instead of the sum | yes |
| libBF_LINUX | `IaaBf_Run` | a NULL sound buffer prints "[SSL]" and works on the old sound or crashes; no check of the handle and the angle. **Ours returns -1** | |
| libBF_LINUX | `noise_gate_dbfs` above 0 | reads past a table. **Ours takes 0** | |
| libBF_LINUX | rates below 7000 Hz | the speech bins run past the end of the spectrum | |
| libAEC_LINUX, libSSL_LINUX, libAPC_LINUX, libBF_LINUX, libAED_LINUX | spectrum | the bin of half the sample rate is left out | |
| libAED_LINUX | loading | does not name libm, see above. **Ours does** | |
| libAED_LINUX | `MI_AED_Init` at 48 kHz | the rate converter inside refuses frames of more than 1032 samples, 48 kHz needs 1536: `exit(1)`, the whole program ends | yes |
| libAED_LINUX | `MI_AED_Init` | a wrong sample rate also ends the program with `exit(1)` | yes |
| libAED_LINUX | detector | one state for all handles, and a new handle goes on with that of the last | yes |
| libAED_LINUX | `MI_AED_Uninit` | does not free the buffer of the rate converter | yes |
| libAED_LINUX | gain control | gets an empty buffer in the first half second | |
| libAED_LINUX | gain control | when the gain falls, the first samples of the frame are raised by 0.5 dB without a limit, so samples near full scale wrap | yes |
| libAED_LINUX | gain control, 128 samples a call (`IaaAgc_...` alone) | a loud first half drops the measurement of the frame | |
| libAED_LINUX | gain control, noise gate | a setting of `noise_gate_attenuation_db` reads past a table; the detector does not use it. **Ours stops at the end** | |
| libAED_LINUX | `MI_AED_RunLsd` | does nothing in the first 62 calls, uses the same 256 samples for every block, makes stereo quieter with every block | yes |
| libAED_LINUX | `MI_AED_SetSensitivity` | a wrong value returns success and clears the scores | |
| libAED_LINUX | `enable_nr` | is ignored | |
