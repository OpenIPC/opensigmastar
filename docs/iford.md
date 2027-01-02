# Iford (SSC029A, SSC029B, SSC029C)

`CHIPARCH=iford`: 2× Cortex-A32, Linux 5.10. The sources match SigmaStar's SDK
`Iford_IMD00V2.1.0` (2024-09-24).

## What is built

| Part | Source | What it is |
|------|--------|------------|
| `mi_common` `mi_sys` `mi_sensor` `mi_rgn` `mi_disp` `mi_fb` `mi_dummy` `mi_aio` `mi_vif` `mi_isp` `mi_scl` `mi_ive` `mi_ai` `mi_ao` `mi_ldc` `mi_shadow` `mi_venc` `mi_vdisp` `mi_ipu` `mi_debug` | `kernel/iford/src`, start-up and export code in `kernel/iford/init` | the 20 kernel modules of the SDK's `ipc` product |
| `libmi_*.so`, `libcus3a.so`, `libispalgo.so`, `libsigma3a.so`, `libcam_os_wrapper.so`, `libcam_fs_wrapper.so`, `libss_mbx.so`, `libfbc_decode.so` | `userspace/iford` and the shared code of ifado, ifliegen, infinity6c and mercury6 (`userspace/iford.mk`) | the libraries applications link |
| `libMD`, `libOD`, `libVG`, `libSED`, `libVAD`, `libVAD100`, `libAEC`, `libAGC`, `libANR`, `libAPC`, `libAED`, `libEQ`, `libSRC`, `libMIX`, `libSE`, `libVC`, `libBF_2MIC`, `libBF_4MIC`, `libBF100`, `libSSL_2MIC`, `libSSL_4MIC`, `libSSL100` (`_LINUX.so`), `libKWS_LINUX.a`, `libg711.so`, `libg726.so` | the same | detection, sound processing, keyword spotting and codecs |
| `libsstaralgo_{cls,det,fr,hgr,hpose,hseg,ovcls,ovseg}.so`, `libgdl.so` | `userspace/iford` | object, face, hand and pose detection with neural networks; picture matching for PTZ cameras |
| `mi_*.h` | `include/iford` | the SDK's public headers |

Everything is C, C++ or assembler and no object of SigmaStar is linked. The video
encoder's own processor still runs SigmaStar's program: 20480 bytes, carried as data in
`hal_venc50_firmware.h`. The networks for the `libsstaralgo_*` and `libKWS`
libraries, the sensor drivers and the tuning files are not part of this repository.

The modules have the SDK's names, exports, parameters and ioctls and replace its
`mi_*.ko` one for one. They and the libraries behave as SigmaStar's do, **including
most of their bugs**; both lists say what is kept and what is fixed:
[iford-vendor-bugs.md](iford-vendor-bugs.md),
[iford-library-bugs.md](iford-library-bugs.md).

### Libraries that do not work on this chip

SigmaStar's glibc set also contains libraries built for older chips. They are here
because the SDK ships them, and they have the same limits as SigmaStar's:

- `libmi_divp`, `libmi_gfx`, `libmi_gyro`, `libmi_hdmi`, `libmi_jpd`, `libmi_mipitx`,
  `libmi_panel`, `libmi_vdec` and `libmi_vpe` have no kernel module on Iford;
- `libmi_sed` needs `MI_VENC_SetSmartDetInfo`, which Iford's `libmi_venc` does not have;
- `libsigma3a` uses the structures of infinity6e.

### What is not here

- `mi_fb_dualos.ko` and the libraries of the `ipc-rtos` product, where a second system
  runs next to Linux
- the older versions of `libAEC`, `libAPC` and `libSRC` in the glibc set. Ours are the
  newer ones of the uClibc set; the old `libAEC` has three more functions
  (`IaaAec_GenKey`, `IaaAec_VerifyKey`, `IaaAec_GetKeyLen`)
- helper functions that SigmaStar's `libmi_ldc` exports and no header names (16), and
  the C++ names of `libgdl`

## Build

### Modules

There is no OpenIPC kernel for Iford yet. The modules were built against
the SDK's kernel (`kernel-Iford_IMD00V2.1.0.tar.gz`, 5.10.117) configured
as the SDK does for that product, `iford_ssz029c_s01b_nor_demo_defconfig`,
with the GCC plugins off as above:

```sh
# the SDK kernel calls `python`; a python3 named python on PATH will do
make -f Makefile ARCH=arm CROSS_COMPILE=arm-none-linux-gnueabihf- \
     iford_ssz029c_s01b_nor_demo_defconfig
scripts/config --disable GCC_PLUGINS
make -f Makefile ARCH=arm CROSS_COMPILE=arm-none-linux-gnueabihf- olddefconfig
make -f Makefile ARCH=arm CROSS_COMPILE=arm-none-linux-gnueabihf- -j$(nproc) vmlinux modules
```

(`-f Makefile`: the tree's lowercase `makefile` is SigmaStar's wrapper.
Its `uImage` step fails on Python 3; the modules do not need it.) Then:

```sh
make -C kernel KDIR=<kernel> CHIPARCH=iford \
     ARCH=arm CROSS_COMPILE=arm-none-linux-gnueabihf-
```

and strip as the SDK does for its image (`STRIP_OPTION = --strip-debug`):
`arm-none-linux-gnueabihf-strip --strip-debug kernel/mi_*.ko`.

Used: Arm GNU Toolchain 10.3-2021.07 (`arm-none-linux-gnueabihf-`, gcc 10.3.1) for the
kernel and the modules. The SDK's kernel does not build with gcc 13 as it is, because of
its `-Werror`.

### Libraries

With the toolchain alone, into `userspace/out/`:

```sh
make -C userspace CHIPARCH=iford CROSS_COMPILE=arm-openipc-linux-musleabihf-
```

They build with musl and glibc (GCC 13.3). `libKWS_LINUX.a` is a static library, as in
the SDK. Its WeNet part calls `std::locale("")`, which ends the program when `LANG`
names a locale that the C library does not have; start it without `LANG` on musl.

## Loading

As the SDK's `demo.sh` does, with the same file names and `insmod` lines.

## How it was checked

- **Against the binaries.** The functions of SigmaStar's modules were compared with ours
  in an instruction emulator and by static comparison of the machine code. Paths that
  neither could reach were compared by reading.
- **The libraries** ran next to SigmaStar's in qemu-arm, with stand-ins for the kernel
  and the network unit, and gave the same results except where a bug is fixed.
- **The modules in QEMU** (qemu-bench `ssc029`, the SDK's NOR image of the `ipc`
  product): all 20 load, and the SDK's `preview` (sensor, VIF, ISP, scaler, encoder,
  RTSP) sends a
  3840×2160 stream. In a run next to SigmaStar's modules all decoded frames were the same
  (1447 with SigmaStar's, 2128 and 2171 with ours; the upper 65 % of the picture was
  compared), as were the kernel log, apart from version texts, and the number of errors:
  none. The stream has a few colour variants that are fixed at start-up, with
  SigmaStar's modules too

The libraries follow SigmaStar's uClibc 9.1.0 set, those that exist only for glibc the
glibc 11.1.0 set. The glibc builds of `libAED`, `libBF_*MIC`, `libSSL_*MIC`, `libMIX`
and `libVG` have the same exports but were not compared.

## Not verified

- **anything on a camera**
- unloading the modules, suspend and resume
- what the machine in QEMU does not model: the network unit, sound, display, the image
  engine, lens correction
- the `libsstaralgo_*` and `libKWS` libraries with real networks

## Third-party code

| Where | What | Licence |
|-------|------|---------|
| `kernel/iford/src/common/cjson.c`, `libmi_ldc/eptz/cjson.c` | cJSON | MIT |
| `libmi_ldc/eptz/math-sll.*` | math-sll | MIT |
| `libmi_ldc/eptz/mask.c` | parts of ncnn | BSD-3-Clause |
| `libmi_ldc/eis_map/eis_map_undistort.c` | parts of OpenCV | BSD-3-Clause |
| `libsstaralgo_fr` (`fr_track.c`, `fr_lapjv.c`, `fr_warp.c`) | ByteTrack; lapjv; image warp from ncnn or TNN | MIT; BSD-2-Clause; BSD-3-Clause |
| `libaudio100_common/NE10_*` | Ne10 with Kiss FFT | BSD-3-Clause |
| `libVC_LINUX` | sonic | Apache-2.0 |
| `libSE_LINUX/se_nnet.c`, `se_level.c` | LPCNet/Opus; AudioCompress | BSD; LGPL-2.1 |
| `libgdl` | ezSIFT | Apache-2.0 |
| `libKWS_LINUX/wenet` | WeNet, Kaldi, OpenFst | Apache-2.0 |

The files keep their notices.
