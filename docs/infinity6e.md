# Infinity6E (SSC30KD, SSC30KQ, SSC338Q, SSC339G)

`CHIPARCH=infinity6e`. SigmaStar's name for the family is Pudding. Kernel:
OpenIPC/linux [`sigmastar-infinity6e`](https://github.com/OpenIPC/linux/tree/sigmastar-infinity6e)
(4.9.84).

## What is built

| Part | Source | What it is |
|------|--------|------------|
| `mhal.ko` | `kernel/infinity6e/mhal` | the hardware layer |
| `mi_common`, `mi_sys`, `mi_rgn`, `mi_ldc`, `mi_ai`, `mi_ao`, `mi_mipitx`, `mi_sensor`, `mi_shadow`, `mi_divp`, `mi_vif`, `mi_vpe`, `mi_venc`, `mi_ipu` | `kernel/infinity6e/<module>` | the MI modules that OpenIPC firmware loads |
| `mi_alsa`, `mi_cipher`, `mi_disp`, `mi_gyro`, `mi_panel`, `mi_vdisp` | `kernel/infinity6e/<module>` | more MI modules of the SDK, not in OpenIPC firmware |
| `libmi_*.so`, `libcus3a.so`, `libispalgo.so`, `libcam_os_wrapper.so`, `libcam_fs_wrapper.so` | `userspace/infinity6e` | the libraries applications link |
| `libMD`, `libOD`, `libVG`, `libSRC`, `libAEC`, `libAPC`, `libAED`, `libBF`, `libSSL` (`_LINUX.so`), `libg711.so`, `libg726.so`, `libfbc_decode.so` | `userspace/infinity6e`, some code from `userspace/infinity6c` | detection, sound processing and codecs |
| `libsigma3a.so` | `userspace/infinity6e` | the 3A algorithm library |
| `mi_*.h` | `include/infinity6e` | the public headers |

Everything is C (a few files C++ or assembler) and no object of SigmaStar is
linked. The video encoder's own processor still runs SigmaStar's firmware
(`chagall.bin`), and the neural network unit its own; neither is part of this
repository, nor are the sensor drivers and tuning files.

The modules are rebuilt from SigmaStar's binaries: those OpenIPC firmware ships in
`sigmastar-osdrv-infinity6e`, and for the six others those of the SDK. They are
drop-ins with the same names, exports, parameters and ioctls.

The kernel modules and the `libmi_*`, `libcus3a`, `libispalgo` and `libcam_*`
libraries behave as SigmaStar's do, **including most of their bugs**. These are listed,
with those that are fixed in our modules marked:
[infinity6e-mhal-vendor-bugs.md](infinity6e-mhal-vendor-bugs.md),
[infinity6e-vendor-bugs.md](infinity6e-vendor-bugs.md),
[infinity6e-library-bugs.md](infinity6e-library-bugs.md). The detection and sound
libraries are new source, with most of those bugs fixed. In the other libraries
the ones that crash, hang or lose data are fixed as well.

All libraries have the exports of SigmaStar's, with one exception: `libMD_LINUX` and
`libOD_LINUX` leave out internal functions that SigmaStar exports under scrambled names
(`_md_sym_*`, `_td_sym_*`), and `libmi_ive` one C++ library function.

## Build

The modules, against a built kernel tree:

```sh
make -C kernel KDIR=<kernel> CHIPARCH=infinity6e \
     ARCH=arm CROSS_COMPILE=arm-openipc-linux-gnueabihf-
```

The libraries, with the toolchain alone, into `userspace/out/`:

```sh
make -C userspace CHIPARCH=infinity6e CROSS_COMPILE=arm-openipc-linux-gnueabihf-
```

Both were built with GCC 13.3. The OpenIPC firmware for these chips uses glibc, so
the libraries for it need the `gnueabihf` toolchain, as above. Built with
`arm-openipc-linux-musleabihf-` they work only in a system with musl.

## Loading

The order is that of OpenIPC firmware's `load_sigmastar`:

```sh
insmod mhal.ko
insmod mi_common.ko
insmod mi_sys.ko cmdQBufSize=768 logBufSize=256
for m in mi_rgn mi_ldc mi_ai mi_ao mi_mipitx mi_sensor mi_shadow mi_divp mi_vif mi_vpe; do
	insmod $m.ko
done
insmod mi_venc.ko fw_path=/etc/firmware/chagall.bin
echo isproot /etc/firmware > /dev/ispmid
mknod /dev/mi_poll c $(awk '$2 == "mi_poll" { print $1 }' /proc/devices) 0
```

and then the sensor driver, with `chmap=1`.

The neural network unit is not needed for video. Its module comes last, and only
where its firmware, `/etc/firmware/ipu_firmware.bin`, is installed:

```sh
insmod mi_ipu.ko
```

Do not unload `mhal`, `mi_sys` or `mi_ipu`: like SigmaStar's, they leave a thread,
device nodes or sysfs files behind, and the kernel crashes later. Do not unload
`mi_vpe` once a picture has been taken from the sensor. To change from SigmaStar's
modules to these, start the camera without modules first.

## How it was checked

- **Against the binaries.** No function of SigmaStar's modules is missing. Each one
  was compared with ours in an emulator and by following both versions of the
  machine code step by step. In `mhal` that reached 99.5% of the code of the functions
  that are not identical anyway.
- **On a camera** (SSC30KQ with an IMX335 sensor, all 14 modules that OpenIPC loads
  there): H.264, H.265 and JPEG from memory give the same data as SigmaStar's modules;
  the sensor through VIF and VPE to three streams, sound output, and Majestic
  at 36 frames per second for 45 seconds without a decoder error.
- **The libraries on the same camera:** the MI libraries give the same results as
  SigmaStar's, and the sound and detection libraries the expected ones.
- **In QEMU** (SSC30KQ and SSC338Q): the same tests with our and SigmaStar's modules.

The scaler fed from memory (VPE without a sensor) delivered no picture in the camera
test, with SigmaStar's modules just as with ours. The cause is not known.

## Not verified

- SSC30KD, SSC338Q and SSC339G cameras, and other sensors
- `mi_ipu` and the six modules that OpenIPC does not load, on a camera
- HDR, lens correction and stitching, sound recording, regions on a camera
- the timing-dependent paths of `mi_sys` (its worker threads), and the frame path of
  `mi_ldc`, which was compared but never run
- a normal start of the firmware with these modules installed in it
