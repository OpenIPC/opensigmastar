# Infinity6c (SSC377, SSC377D, SSC377DE, SSC377QE, SSC378DE, SSC378QE)

`CHIPARCH=infinity6c`. SigmaStar's SDK name for the family is Maruko.
Kernel: Linux 5.10.61, OpenIPC/linux `sigmastar-infinity6c`.

## What is built

One module, `mi.ko`. On this family SigmaStar links the hardware layer and
all MI modules into it: system and memory, sensor, CSI, VIF, ISP and its
algorithms, scaler, regions, lens correction, H.264/H.265/JPEG encoder, audio
in and out, neural network unit, shadow, command queue. All of it is source,
in `kernel/infinity6c/`; no SigmaStar object is linked.

| Directory | What it is |
|-----------|------------|
| `mhal/` | the hardware layer |
| `impl/` | the MI modules |
| `interface/` | the ioctl layer that SigmaStar's libraries call |
| `driver/` | drivers that the SDK keeps apart |

The public headers, `include/infinity6c/`, are generated from the module's
debug information, with the SDK's headers as the reference for names and
constants. The function headers come from the definitions in our library sources.
They keep SigmaStar's names, values and structure layouts, so software written for
the SDK headers builds and runs unchanged. In a few places the SDK's headers do not
match SigmaStar's own libraries: `MI_GFX_Opt_t` and its colour formats,
`MI_HDMI_SinkInfo_t` and its timings, and the `MI_ERR_VPE_*` codes. There ours follow
the libraries.

## Where the source comes from

It is rebuilt from SigmaStar's binary, the `mi.ko` of 2024-06-18
("project_commit.699b9f2 sdk_commit.7d2dfd4 mhal_commit.f76c372",
gcc 9.1), which OpenIPC firmware ships. It is not SigmaStar's source, and it is
not an independent design: file names, function names, types and behaviour are
SigmaStar's.

That module has full debug information: every file name and path, every
function with its parameters and local variables, and every type with its
layout. The sources keep that structure, one `.c` for each of the 238 original
files, with the 6795 functions in their original order. Some large files are
split. Macros are not in the debug information, so their names are ours and
their values come from the binary.

`interface/src/ldc/cjson.c` is cJSON (MIT) and keeps its licence text.

## Bugs fixed

SigmaStar's module has many bugs, and the first commit has them too. The
ones found are listed with their status in
[infinity6c-vendor-bugs.md](infinity6c-vendor-bugs.md). The commits after it fix
260, among them:

- an application could write over kernel memory or stop the kernel with wrong
  ioctl arguments, buffer handles or debug commands
- after a streaming process was killed, the next start could stop the kernel
- when the encoder did not stop in time, unloading the module could stop the
  kernel

Commands, structures, exports and module parameters did not change, so
SigmaStar's libraries work as before. The bugs still open are
in the list too.

## User-space libraries

`userspace/infinity6c/` has the libraries that applications link:

| Libraries | What they do |
|-----------|--------------|
| `libmi_sys`, `libmi_common`, `libmi_sensor`, `libmi_vif`, `libmi_scl`, `libmi_rgn`, `libmi_ldc`, `libmi_vdec` | pack the API's arguments into ioctls of `mi.ko` |
| `libmi_venc`, `libmi_ai`, `libmi_ao`, `libmi_shadow` | the same, with buffers, locks and threads of their own |
| `libmi_isp` | picture settings, tuning files |
| `libcus3a`, `libispalgo` | the exposure and white balance task, and the exposure, white balance and focus algorithms |
| `libmi_iqserver` | the server for SigmaStar's tuning tool on the PC |
| `libmi_ipu` | loads and runs neural networks |
| `libmi_vdf` | motion detection, occlusion detection and virtual gate |
| `libMD_LINUX` | the motion detection algorithm that `libmi_vdf` uses |
| `libOD_LINUX`, `libVG_LINUX` | covered lens detection; virtual gate: line crossing and region entry |
| `libmi_ive` | picture operations, on the image engine or on the CPU |
| `libmi_sed` | passes the objects that a network finds on to the encoder |
| `libSRC_LINUX`, `libAEC_LINUX`, `libAGC_LINUX`, `libANR_LINUX` | sample rate conversion, echo cancelling, gain control, noise reduction |
| `libAPC_LINUX` | noise reduction, gain control, equalizer and filters in one library |
| `libAED_LINUX` | baby cry and loud sound detection |
| `libSSL_2MIC_LINUX`, `libSSL_4MIC_LINUX` | direction of a sound, with two or four microphones |
| `libBF_2MIC_LINUX`, `libBF_4MIC_LINUX` | beamforming: keeps the sound from one direction |
| `libg711`, `libg726`, `libfbc_decode` | sound codecs, and the decoder for compressed frame buffers |
| `libmi_disp`, `libmi_dummy`, `libmi_fb`, `libmi_gfx`, `libmi_gyro`, `libmi_hdmi`, `libmi_jpd`, `libmi_mipitx`, `libmi_panel`, `libmi_pspi`, `libmi_vdisp`, `libmi_vpe` | the SDK has them, but this family's `mi.ko` has no driver for them; `libmi_vpe` also calls `libmi_isp` |
| `libcam_os_wrapper`, `libcam_fs_wrapper` | threads, locks and files |

The SDK has nine more libraries only as static archives. They are in
`userspace/infinity6c/static`, except `libMVE_LINUX`, which is Mercury6's source:

| Archive | What it does |
|---------|--------------|
| `libFD_ARM`, `libHC_XS_ARM`, `libHC_XS_gray_ARM`, `libFD_HC_XS_ARM`, `libfaster_HD_ARM` | find faces and people on the CPU, with networks that are built in |
| `libeptz`, `libeptzLinux` | maps for the LDC: fisheye views, zoom, stitching. The second is written for the kernel: soft float calls, and the program must provide `CamOs*`, `CamFs*` and `kernel_neon_begin`/`end` |
| `libmi_cv` | maps from a lens calibration, called as `libeptzLinux` is |
| `libMVE_LINUX` | picture stabilisation |

A program that links a detection archive also needs `libstdc++`. SigmaStar's
detection archives and its `libeptzLinux` and `libMVE_LINUX` are Mercury6 builds
that refuse every other chip, this one too, and the detection stops after 9000
pictures. Ours have neither limit.

The libraries have the exports of SigmaStar's 2024-06-18 libraries, the build that `mi.ko`
is from. OpenIPC firmware ships the 2022 ones; compared with those, SigmaStar
removed `MI_AI_Init`, `MI_AI_DeInit`, `MI_AO_Init`, `MI_AO_DeInit`,
`MI_SYS_EnableUserPicture`, `MI_SYS_DisableUserPicture` and
`MI_SYS_ChnInputPortSetUserPicture`. `libmi_vdec` has no driver on this family.

The two wrapper libraries are SigmaStar's GPL-2.0 source from the kernel tree
(`drivers/sstar/cam_os_wrapper`, `cam_fs_wrapper`), without the parts for the
kernel and for SigmaStar's RTOS. Most of the others are rebuilt from SigmaStar's
binaries in the same way as `mi.ko`: their debug information names the files,
functions and types. `libmi_ive`, the detection libraries `libMD_LINUX`,
`libOD_LINUX` and `libVG_LINUX`, the audio algorithms and SigmaStar's part of the
five detection archives have no debug information. They are written anew from the binary's behaviour, with file and
function names of our own.

`libaudio_common`, `libSSL_common` and `libBF_common` are code that the audio
algorithms share. It is linked into each of them; they are not libraries of their
own.

### Third-party code and SigmaStar's data

| Where | What | Licence |
|-------|------|---------|
| `libmi_ipu` | Literatecode SHA-256 | ISC |
| `libaudio_common` | ProjectNe10 FFT, from KissFFT | BSD |
| `libAEC_LINUX` | speexdsp `mdf.c`, WebRTC `aec_core.c` | BSD |
| `libANR_LINUX`, also in `libAPC_LINUX` | WebRTC noise suppression, RNNoise | BSD |
| `libANR_LINUX`, also in `libAPC_LINUX` | cJSON | MIT |
| `libAED_LINUX` | WebRTC noise suppression | BSD |
| `libBF_common` | ProjectNe10 matrix assembler, WebRTC voice detection | BSD |
| `libg726` | spandsp G.726, from Sun's G.721 code | LGPL 2.1 |
| `libg711` | Sun's G.711 code | unrestricted use |
| `static/ncnn` | Tencent's ncnn of January 2019, with files by SenseNets and Julien Pommier | BSD, zlib |
| `static/libeptzLinux` | cJSON, math-sll; a resize function of ncnn | MIT; BSD |
| `static/libmi_cv` | the cJSON header | MIT |

These tables are SigmaStar's data, taken from their libraries, because they
cannot be derived from anything else: the network weights of `libANR_LINUX`
(`nr_weights.c`) and `libAED_LINUX` (`aed_tables.c`, with its filters), the
filters of `libAPC_LINUX` (`eq_tables.c`), and the networks of the five detection
archives.

The headers of the audio and detection libraries are next to their sources. They
are written for this repository with SigmaStar's names, values and layouts.

SigmaStar's bugs in the libraries are in
[infinity6c-library-bugs.md](infinity6c-library-bugs.md).

## Build

```sh
make -C kernel KDIR=<infinity6c 5.10.61 kernel> CHIPARCH=infinity6c \
     ARCH=arm CROSS_COMPILE=arm-openipc-linux-musleabihf-
```

The kernel tree must have SigmaStar's `drivers/sstar`, as OpenIPC's has. The
libraries need the toolchain only:

```sh
make -C userspace CHIPARCH=infinity6c CROSS_COMPILE=arm-openipc-linux-musleabihf-
```

## How it was checked

This compares the source, before any bug fix, with SigmaStar's `mi.ko`. The last
point is about the module with the fixes.

- **Interface:** the same 564 exported symbols and the same 103 module
  parameters with the same types, permissions and defaults. The kernel symbols
  it needs are the same, plus `memmove`.
- **Data:** every initialised variable and constant table is the same, byte
  for byte. The exceptions are the module pointer in the parameter entries
  (SigmaStar's is empty) and tables that the compiler generates.
- **Functions:** each function was run in an emulator next to SigmaStar's on
  the same inputs, comparing calls, register accesses, memory and the return
  value. In the last run over the finished module, 6640 functions were compared
  and no real difference was left. Functions that differed only for inputs
  outside their tables were run again with SigmaStar's variable layout, or
  traced by hand.
- **Register order:** the order of register accesses was compared in 134
  driver files.
- **Headers:** 1875 types and 659 constants of the public headers were compared
  with SigmaStar's. Two text macros differ on purpose. The module built with
  either set of headers has the same machine code.
- **qemu-bench `ssc377d`, pipeline:** sensor, VIF, ISP and scaler deliver 30 of
  30 frames in two runs, and the module unloads.
- **qemu-bench `ssc377d`, API:** a test program calls the MI libraries and the
  ioctls of the modules without a library, in 81 scenarios, on both modules,
  and compares results, frames, `/proc` files and the kernel log. 75 are the
  same. The other six differ only in values that SigmaStar's code takes from
  uninitialised memory or from beyond a table, and in timing. H.264 and H.265
  give the same number of frames. The runs reach 63 % of the module's functions.
- **After the fixes:** exports and parameters are still the same, and all 81
  scenarios ran again without a kernel crash. The results differ from
  SigmaStar's only where a bug was fixed, in values taken from uninitialised
  memory, and in timing. The numbers of frames are the same. Error paths that
  need failing hardware were only checked by reading.

The emulated comparison does not cover every branch of every function, and
qemu-bench gives no JPEG frames and does not model picture quality, automatic
exposure, sound or real timing.

### The libraries

- **Exports:** the same as SigmaStar's, except its version string variable.
- **Functions:** built with SigmaStar's compiler version, GCC 9.1, most functions
  have the same instructions. The others were compared by reading, or run next to
  SigmaStar's code in an emulator with random inputs; what differs is a fixed bug.
- **qemu-bench `ssc377d`:** all 81 API scenarios ran again with our libraries and
  our module, 34386 calls, without a crash or a hang. Return codes are the same,
  except where a bug was fixed and for a few calls that depend on timing. Of 2784
  picture and stream checksums, 9 differ; they depend on the frame that is caught,
  and change with SigmaStar's libraries too.
- **Motion detection:** before the learning rate and the object limit were fixed, a
  test with a moving square, in all three modes, printed the same results with our
  libraries and with SigmaStar's. The exception was the
  object sizes of a frame without objects: neither library sets them, so they
  hold whatever was in memory. `libMD_LINUX` has no function-by-function match:
  it is written anew from the binary, and 8449 API cases gave the same results
  as SigmaStar's.
- **Only compared function by function:** `libmi_iqserver`, `libmi_vdec`, the
  part of `libmi_ipu` that runs a network, and reading sound.

- **`libmi_ive`:** written anew. 72,000 random calls ran on both libraries, and
  every difference was traced to a bug or an unset value in SigmaStar's. In
  qemu-bench, with the kernel's image engine driver, 105 calls at each of five
  picture sizes give the same pictures, except five where SigmaStar's has a bug.
  The engine there is a model that we wrote.
- **`libOD_LINUX`, `libVG_LINUX`:** written anew. 5,362 cases of the virtual gate
  are identical when SigmaStar's object limits are put back, and 1,465 of 1,470
  of the covered lens detection; in the other five SigmaStar's writes outside its
  buffer.
- **Audio algorithms:** written anew. The 16-bit output, return values and buffer
  sizes are identical on synthetic signals, except where a bug was fixed. Noise
  reduction mode 5 at 48 kHz was not compared, and no real recording was used.
- **The libraries without a driver, the codecs and `libmi_sed`:** ran next to
  SigmaStar's code in an emulator on random calls and data. `libmi_sed` was
  compared with the structure sizes of an older chip that SigmaStar built it for;
  the version for this chip's sizes was only compiled.

- **Detection archives:** ran next to SigmaStar's with an emulated Mercury6 chip
  number, on random pictures and parameters. Boxes, integers and messages are the
  same; some probabilities differ by up to 1.5e-6 with this toolchain. They were not
  tried on real pictures.
- **`libeptz`, `libeptzLinux`, `libmi_cv`:** ran next to SigmaStar's on random
  parameters, tables and calibration files. `libeptz` is identical. With this
  toolchain about 1 % of `libeptzLinux`'s cases differ in the last bit of a
  number. `libmi_cv` differs only in the last row of a cropped map, where
  SigmaStar's reads past the end.
- **Fixes in the detection, image engine, audio and lens map libraries:** the
  comparisons above are from before these. Each fix has a test that fails on the
  old library and passes on the new one. Otherwise the old and the new library ran
  on the same random inputs, and only what a fix changes differs. These fixes ran
  in an emulator only.

## The streaming program

`userspace/infinity6c/samples/stream.c` runs the whole path from the sensor to files:
the full picture as H.264 or H.265, 1280x720 as H.264, one JPEG a second and sound,
with an OSD on each. `make -C userspace CHIPARCH=infinity6c samples` builds it.

```
stream [options] directory
  -t seconds   how long to run (10)          -c h264|h265  codec of the full picture
  -b kbps      its bit rate (4000)           -f fps        frame rate (25)
  -q file      sensor tuning file            -H            two exposures (HDR)
  -o           full picture to standard output
  -r count     close and reopen the main stream while the others run
  -x           cut the input off before stopping the encoder
```

The scaler has one overlay engine for all its outputs, so only one of them can have an
OSD. The other streams attach theirs to the encoder channel, as the program does.

The IMX335 driver keeps the exposure of the previous program. If that was long,
`MI_SNR_SetFps` leaves the frame rate too low until it is called again. The program
reads the rate back with `MI_SNR_GetFps` and repeats the call until it is right.

## On a camera

Tested on one SSC377D camera (IMX335, 2592x1944, OpenIPC, kernel 5.10.61). The
module was loaded in place of SigmaStar's; the sensor driver and the streaming
program, which has SigmaStar's libraries built in, stayed as they were. The
streaming tests also ran with SigmaStar's module.

- **H.264, H.265, second stream, JPEG:** same frame counts and sizes. The
  bitrate, the snapshot size and the mean brightness and colour are close to
  SigmaStar's in the same light.
- **Sound input (Opus), on-screen text, flip and mirror, motion detection,
  constant bitrate:** they work.
- **Hard kill:** the streaming program was killed ten times while streaming and
  started again. No crash, and no memory was lost.
- **Unload and load again:** works. After SigmaStar's module is unloaded, the
  next load crashes the kernel, on the camera and in qemu-bench.
- **Picture settings:** 14 set-ups with other saturation, contrast, exposure, wide
  dynamic range, bitrate control, layers and sizes give the same number of frames
  and close to the same brightness and colour as SigmaStar's module.
- **API:** 15 scenarios of the test program, on the scaler, the encoders, regions,
  LDC, sound input and memory, use pictures that the program makes itself. Every
  checksum of a picture or stream is the same with both modules. What differs is a
  fixed bug, an address, a time or unset memory.
- **Sound output:** a 1 kHz tone, played at 8, 16 and 48 kHz in mono and stereo, is
  consumed at the right rate. Recorded through the chip's echo path at 16 kHz stereo
  and at 48 kHz it comes back with the right level, at -12, 0 and +6 dB. No loudspeaker
  was connected. With SigmaStar's module it is silent until the volume is set.
- **Copy engine:** a fill of zero size stops SigmaStar's module for good, on the
  camera too. Ours skips it, refuses addresses outside the memory, and goes on.
- **Our libraries:** the same scenarios ran with `libmi_sys`, `libmi_common`,
  `libmi_sensor`, `libmi_vif`, `libmi_isp`, `libmi_scl`, `libmi_venc`, `libmi_ai`,
  `libmi_ao`, `libcus3a`, `libispalgo` and `libcam_os_wrapper` built from source,
  with the same checksums.
- **`libmi_ive`:** 105 calls at 320x240 and at 640x480 give the same pictures as
  SigmaStar's library, in a quarter of the time (85 instead of 328 ms, 339 instead
  of 1409 ms). At odd sizes five differ because of bugs in SigmaStar's.
- **Motion detection:** `libmi_vdf` with `libMD_LINUX` finds the moving square in every
  frame, at the same place as SigmaStar's. With the learning rate fixed, the difference
  values and the object sizes change a little when the rate is above 255.
- **After the last library fixes:** the streams, the sound output, the image engine and
  motion detection ran again with the fixed libraries. The image engine differs only at
  odd picture widths, where the row length was ignored before.
- **A whole stream without SigmaStar's driver or libraries:** the program `stream`
  linked with `libmi_sys`, `libmi_common`, `libmi_sensor`, `libmi_vif`, `libmi_isp`,
  `libmi_scl`, `libmi_venc`, `libmi_ai`, `libmi_rgn`, `libcus3a`, `libispalgo` and
  `libcam_os_wrapper` built from source records 2592x1944 H.264 or H.265 through the
  ring buffer, 1280x720 H.264, one JPEG a second and sound, with an OSD on each of the
  three. It loads the tuning file, and exposure and white balance run in our
  `libcus3a`. In 40 seconds: 992 frames of each stream, no errors. All recordings
  decode without errors, and brightness and colour are close to the same program
  with SigmaStar's module and libraries.
- **Closing a stream with a ring binding:** when the scaler stops before the
  encoder is unbound, SigmaStar's module waits for the rest of the frame for ever.
  Ours resets the encoder after 1.3 seconds and goes on. Tested with 33 streams closed
  in this order (17 needed the reset),
  with the main stream closed and opened again while the others ran, and with the
  application killed while streaming.

- **HDR:** the IMX335 with two exposures at 2592x1944 gives about 24 frames a second
  without errors. In a dark room the picture is noisy and purple, with SigmaStar's
  module and libraries as well as with ours. It was not tried in good light.

- **Neural network unit:** a face detection model and YOLOv8n, compiled with SigmaStar's
  tools, give the same output for six pictures, over ten and three rounds, with our module
  and either library. The first also gives it with SigmaStar's module.
- **Detection libraries:** `libMD_LINUX`, `libOD_LINUX`, `libVG_LINUX` and `libmi_ive`
  pass their tests with the hardware unit, up to and above its limit of 2048 pixels.
- **Detection archives:** the five ncnn archives give the same results on the camera as
  in the emulator, bit for bit, whole models included.
- **Audio algorithms and lens libraries:** ten audio libraries, `libmi_cv`, `libeptz` and
  `libeptzLinux` give the same results on the camera as in the emulator, bit for bit.
- **Killing a program that uses the detection unit:** the kernel's own `ive` driver freed
  memory that the unit still used, and the camera crashed. This is fixed in the
  kernel, not in this repository. With the fix, 100 programs were killed at work and
  another program's results stayed correct.

Not tested on hardware: other sensors, HDR in good light, suspend and resume, HDMI, the
video decoder, and all libraries and archives not named here.
