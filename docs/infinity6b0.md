# Infinity6B0 (SSC333, SSC335, SSC337 and the DE variants)

`CHIPARCH=infinity6b0`. SigmaStar's name for the family is Ispahan. Kernel:
OpenIPC/linux [`sigmastar-infinity6b0`](https://github.com/OpenIPC/linux/tree/sigmastar-infinity6b0)
(4.9.84).

## What is built

| Part | Source | What it is |
|------|--------|------------|
| `mhal.ko` | `kernel/infinity6b0/mhal` | the hardware layer |
| `mi_common`, `mi_sys`, `mi_sensor`, `mi_vif`, `mi_vpe`, `mi_divp`, `mi_venc`, `mi_rgn`, `mi_shadow`, `mi_ai`, `mi_ao` | `kernel/infinity6b0/<module>` | the MI modules that OpenIPC firmware loads |
| `libmi_*.so`, `libcus3a.so`, `libispalgo.so`, `libcam_os_wrapper.so`, `libcam_fs_wrapper.so` | `userspace/infinity6b0`, most code from `userspace/infinity6e` | the libraries applications link |
| `libMD`, `libOD`, `libVG`, `libSRC`, `libAEC`, `libAPC`, `libAED`, `libBF`, `libSSL` (`_LINUX.so`), `libg711.so`, `libg726.so` | `userspace/infinity6b0`, most code from `userspace/infinity6e` and `userspace/infinity6c` | detection, sound processing and codecs |
| `mi_*.h` | `include/infinity6b0` | the public headers |

Everything is C (a few files C++ or assembler) and no object of SigmaStar is
linked. The video encoder's own processor still runs SigmaStar's firmware
(`chagall.bin`), which is not part of this repository, nor are the sensor drivers,
`config_tool` and the tuning files.

The modules are rebuilt from SigmaStar's binaries of 2020-10-22 (SDK V020), those
OpenIPC firmware ships in `sigmastar-osdrv-infinity6b0`. They are drop-ins with the
same names, exports, parameters and ioctls.

The kernel modules and the `libmi_*`, `libcus3a`, `libispalgo` and `libcam_*`
libraries behave as SigmaStar's do, **including most of their bugs**. Fixed are
crashes and hangs that a program, a second program or a client of the tuning server
could cause. Both the fixed and the open bugs are listed:
[infinity6b0-vendor-bugs.md](infinity6b0-vendor-bugs.md),
[infinity6b0-library-bugs.md](infinity6b0-library-bugs.md). The detection and sound
libraries are new source, with most of those bugs fixed.

All libraries have the exports of SigmaStar's, with one exception: `libMD_LINUX` and
`libOD_LINUX` leave out internal functions that SigmaStar exports under scrambled names
(`_md_sym_*`, `_td_sym_*`), and `libmi_ive` one C++ library function.

## Build

The modules, against a built kernel tree:

```sh
make -C kernel KDIR=<kernel> CHIPARCH=infinity6b0 \
     ARCH=arm CROSS_COMPILE=arm-openipc-linux-musleabihf-
```

The libraries, with the toolchain alone, into `userspace/out/`:

```sh
make -C userspace CHIPARCH=infinity6b0 CROSS_COMPILE=arm-openipc-linux-musleabihf-
```

Both were built with GCC 13.3. The `CFLAGS_*` options in
`kernel/infinity6b0.kbuild` are needed: the code reads arrays past the bound of
their type and has clearing loops that gcc would turn into calls of itself.

## Loading

The order is that of OpenIPC firmware's `load_sigmastar`:

```sh
insmod mhal.ko
insmod mi_common.ko
insmod mi_sys.ko cmdQBufSize=256 logBufSize=256
for m in mi_rgn mi_ai mi_ao mi_sensor mi_shadow mi_divp mi_vif mi_vpe; do
	insmod $m.ko
done
insmod mi_venc.ko fw_path=/etc/firmware/chagall.bin
echo isproot /etc/firmware > /dev/ispmid
mknod /dev/mi_poll c $(awk '$2 == "mi_poll" { print $1 }' /proc/devices) 0
```

and then the sensor driver. To change from SigmaStar's modules to these, start the
camera without modules first.

## How it was checked

- **Against the binaries.** No function of SigmaStar's modules is missing. Each one
  was compared with ours in an emulator and by following both versions of the
  machine code step by step.
- **The modules on a camera** (SSC33x with 64 MB and an SC2336 sensor, all 12
  modules): H.264, H.265 and JPEG from memory and picture conversion (DIVP) give the
  same data as SigmaStar's modules; the sensor through VIF and VPE to three streams,
  sound in and out, and Majestic at 30 frames per second for 30 seconds
  without a decoder error.
- **The libraries on the same camera**, together with our modules: encoding, picture
  conversion and memory give the same data as SigmaStar's; the sensor with three
  streams, sound in and out work; the detection and sound libraries give the same
  results as in QEMU.
- **In QEMU** (SSC337): the same tests with our modules and our libraries together.
- **The detection and sound libraries in QEMU**, next to those of the SDK, with a
  program doing the work of the image engine, which QEMU does not have. Motion,
  occlusion and gate detection, sound events and sound direction: the same results.
  Echo cancelling, voice enhancement and the beamformer: no sample differs by more
  than 1. The beamformer with its noise model on differs, because a bug is fixed there.

## Not verified

- on a camera: `libmi_iqserver` and the libraries that these tests do not use
  (`libmi_disp`, `libmi_ipu`, `libmi_ldc`, `libmi_panel`, `libmi_shadow`, `libmi_vdf` and
  others)
- SSC333DE, SSC335DE and SSC337DE cameras, and other sensors
- JPEG straight from the scaler through internal memory, lens correction, and
  regions on a camera
- VPE fed from memory: it stops with SigmaStar's modules as well, and can crash the
  kernel later
- suspend and resume, and the timing-dependent paths of `mi_sys` (its worker threads)
- a normal start of the firmware with these modules installed in it
