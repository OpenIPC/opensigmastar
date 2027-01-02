# Infinity3 (MSC313E, MSC316DC, MSC316DM)

`CHIPARCH=infinity3`: Cortex-A7, Linux 3.18. The sources match the libraries of
SigmaStar's SDK of 2017-11-29. There are no kernel modules here: the drivers of this
chip are part of the kernel, OpenIPC/linux
[`sigmastar-infinity3`](https://github.com/OpenIPC/linux/tree/sigmastar-infinity3).

## What is built

| Libraries | What they are |
|-----------|---------------|
| `libmi.so` | the MI interface that applications link: video, encoder, sound, OSD, binding |
| `libmi_isp.so`, `iqserver.so` | picture settings, and the server for SigmaStar's tuning program |
| `libMTE_LINUX.so` | vision engine, motion and tamper detection |
| `libcamera.so`, `libCamAlgo.so`, `libCamSensor.so`, `libCamUtil.so`, `libISP.so`, `libISP_hal.so`, `libISP_procfs.so` | camera and ISP; `libCamAlgo` has the exposure, white balance, focus and tuning code |
| `libOMX_BELA.so`, `libOMX_VSRC.so`, `libOMX_VSPL.so`, `libOMX_VVHE.so`, `libOMX_VMFE.so`, `libOMX_IJPE.so`, `libOMX_IJPE_ENC_HW.so`, `libOMX_IJPE_MEM_MGR.so`, `libOMX_ALSA.so`, `libOMX_ASPL.so`, `libOMX_ACODEC.so`, `libOMX_AVQE_A.so` | the OpenMAX core and its camera, scaler, H.264, H.265, JPEG and sound components |
| `libat.so`, `libtinyalsa.so` | Android helper functions and sound access |

The libraries have the names of SigmaStar's and replace them one for one. **On OpenIPC
keep the firmware's own `libat.so`:** the one here is Android's, like SigmaStar's, and
stores its properties with Android's init. Without that service the encoder settings are
lost and a camera channel does not start. The firmware's small `libat` keeps the
properties by itself.

They behave as SigmaStar's do, **including most of their bugs**; what is kept and what is
fixed is in [infinity3-library-bugs.md](infinity3-library-bugs.md).

Several OpenMAX libraries of SigmaStar also export private copies of the core's lists
(`globalComponentList` and others); ours do not.

The sources are rebuilt from SigmaStar's libraries: names, types and behaviour are
theirs. These parts come from open projects and keep their licence:

| Library | Project | Licence |
|---------|---------|---------|
| `libOMX_BELA`, and the `libOMX_*` components that follow it | Bellagio OpenMAX IL 0.9.3 | LGPL 2.1 or later; the Khronos headers MIT |
| `libOMX_AVQE_A` | WebRTC, Ne10, KISS FFT | BSD |
| `libtinyalsa` | tinyalsa | BSD |
| `libat` | Android liblog and libcutils | Apache 2.0 |
| `libCamUtil`, `libmi` | iniparser, miniz | MIT |

### Tuning files

Tuning files were adjusted by eye with SigmaStar's library, bugs included. The bugs in
the picture settings are therefore kept, so that existing files give the same picture:
one gamma curve for all three colours, one colour matrix threshold per set, the black
level gain of the second green channel, the `YCUVM10` bypass and the order of saved
settings.

Global white balance calibration (`u2RefColorTemp`, `u2RefRgain`, `u2RefBgain`) has no
effect in SigmaStar's library. It works here, but only when the property
`awb.calib.global` is 1, because a tuning file may carry gains whose effect nobody saw.
On OpenIPC add this line to `/etc/sigmastar.conf`:

```
awb.calib.global=1
```

### What is not here

- the sensor drivers (`libdrv_ms_cus_*.so`) and the tuning files
- `libOMX_IJPE_ENC_SW.so`, the JPEG encoder in software, which OpenIPC's firmware does
  not use
- FFmpeg, which `libOMX_ACODEC` loads for the compressed sound formats

## Build

```sh
make -C userspace CHIPARCH=infinity3 CROSS_COMPILE=arm-openipc-linux-musleabihf-
```

It builds without warnings with OpenIPC's musl and glibc toolchains.

The threads that need more than about 64 KB of stack are created with 512 KB
(`thread_stack.h`), because musl gives a thread only 128 KB. A program needs no linker
option for it. Programs linked with a larger default stack are not affected: the larger
of the two sizes is used. A thread of the program that opens the camera needs about 80 KB
itself.

The ISP's register structures are packed, as in SigmaStar's build. Newer compilers
would write some fields in two steps, so they are also marked as aligned
(`reg_packed.h`): every field is written once.

## What was checked

**Nothing has run on a camera yet.**

- The functions were compared with SigmaStar's machine code, and called with random
  input next to SigmaStar's in an emulator. Remaining differences come from the fixes
  in the bug list, from uninitialised data in SigmaStar's code, or from input that
  makes SigmaStar's crash. Rare error branches were compared by reading only.
- In QEMU's `msc313e` with OpenIPC's firmware, all libraries except `libat` and
  `iqserver` replaced: a fixed picture gives the same H.264, H.265 and JPEG streams byte
  for byte, a (simulated) camera gives 20 + 20 frames in H.264 and H.265, sound is
  recorded and played. `iqserver` was compared through its network commands.
- Focus was checked against a simulated lens, global white balance calibration and ISO
  priority with calculated input, because SigmaStar's code does not work there.
- Compressed sound formats did not run in QEMU: FFmpeg is missing there.
- Sending sound to an encoder from a program (`MI_AENC_SendFrame`) was checked with a
  stand-in for FFmpeg, four channels at the same time.

Still to be done on a real camera: compare the picture with SigmaStar's libraries, with
an existing tuning file, and with `awb.calib.global` off and on. An open issue covers the
decision to leave that calibration off.
