# Ifliegen (SSC034A, SSC034B)

`CHIPARCH=ifliegen`, Linux 4.9.84. Reference: SigmaStar's Ifliegen SDK
ILSSV01C12 (built 2025-12-30).

## What is built

The 19 MI modules, all from source: `mi_common.ko`, `mi_sys.ko`, `mi_rgn.ko`,
`mi_sensor.ko`, `mi_vif.ko`, `mi_scl.ko`, `mi_isp.ko`, `mi_venc.ko`,
`mi_ive.ko`, `mi_ipu.ko`, `mi_vdf.ko`, `mi_vdisp.ko`, `mi_disp.ko`,
`mi_fb.ko`, `mi_aio.ko`, `mi_ai.ko`, `mi_ao.ko`, `mi_dummy.ko`,
`mi_debug.ko`. The set and the names are those of the SDK's IPC product, in
`release/chip/ifliegen/ipc/common/glibc/9.1.0/arm/release/modules/4.9.84`.

The SDK has no object of `mi_pspi`, `mi_gfx`, `mi_vdec`, `mi_jpd`, `mi_ldc`,
`mi_hdmi`, `mi_nir`, `mi_shadow`, `mi_vge` and `mi_dpu` for this chip, so
there is nothing to rebuild. Its PSPI sensor drivers (`bf3901.ko`,
`gc032a.ko`) are not here either: they call `DRV_PSPI_SENSOR_*`, which only
`mi_pspi.ko` exports, so they cannot be loaded.

`mi_fb.ko` needs a kernel with `CONFIG_FB`. Without it the build warns about
`register_framebuffer` and five more symbols, and the module does not load.

### Libraries

`userspace/ifliegen.mk` builds 39 of the 47 shared libraries of the SDK, each
with all functions that SigmaStar's headers declare, and the two sound codecs.
SigmaStar's `libmi_ive` and `libfbc_decode` export internal helpers and test
code as well, which no header names and no other library uses; ours do not.

| Libraries | |
|---|---|
| `libmi_*` (18), `libcam_os_wrapper`, `libcam_fs_wrapper` | the interface to the modules and the system |
| `libcus3a`, `libispalgo` | exposure, white balance and focus |
| `libAEC_LINUX`, `libANR_LINUX`, `libAGC_LINUX`, `libAPC_LINUX`, `libEQ_LINUX`, `libSRC_LINUX` | echo, noise, gain, all steps together, equaliser, sample rates |
| `libBF_*`, `libSSL_*` (2 and 4 microphones), `libVAD_LINUX`, `libMIX_LINUX`, `libDH_LINUX` | beamforming, direction finding, voice detection, mixer, howling |
| `libg711`, `libg726` | sound codecs |
| `libMD_LINUX`, `libOD_LINUX`, `libVG_LINUX` | motion, covered lens, virtual gate |
| `libfbc_decode` | compressed frames |

Not here are the seven `libsgsalgo_*`, which run neural networks (faces, number
plates, keywords and more), and `libgdl`, a drawing library.

The sound, detection and codec libraries take the files they share with
Infinity6c from `userspace/infinity6c`. They ran beside SigmaStar's in
`qemu-arm` with the same input. The results are the same except where a bug of
SigmaStar's is fixed and, in beamforming, for differences of one step of the
16-bit samples. The shared fixes are in
[infinity6c-library-bugs.md](infinity6c-library-bugs.md).

`MI_IVE_Ccl` differs on purpose: SigmaStar's ignores the mode and always joins 8
neighbours, ours joins 4 when `E_MI_IVE_CCL_MODE_4C` is asked for.

## Layout

- `kernel/ifliegen.kbuild`: the build. `kernel/ifliegen/incs.sh` gives the
  include path of a module.
- `kernel/ifliegen/impl/<x>/`: the module, with its hardware layers.
- `kernel/ifliegen/interface/src/<x>/`: its ioctls and kernel API.
  `interface/include/`: the headers the modules share.
- `kernel/ifliegen/init/<x>/`: its entry points, parameters, device tree
  and device nodes, and exports. `init/common/` has what these files share:
  `mi_module.h`, `mi_of.h` and `mi_miscdev.h`.
- `kernel/ifliegen/module.lds`: the link of each `mi_<x>.o`. It drops the
  code that neither the entry points nor an exported symbol reaches.
- `include/ifliegen/`: the MI headers for applications, with the file names
  of the SDK's `project/release/include`. They are generated: the types from
  the debug information of SigmaStar's modules and libraries, the function
  headers from the definitions in our library sources, with the SDK's headers
  as the reference for names and constants, and for the modules and functions
  that Ifliegen has no binary or debug information for. Software written for
  the SDK headers builds unchanged, unless it uses one of the 11 functions
  that those headers declare and no library has. `mi_common_cjson.h` keeps the licence text
  of cJSON (MIT). The kernel build uses them too.

## Origin

SigmaStar gave out no source for these modules and libraries. The source here
was rebuilt from the SDK's binaries: names, types and line numbers from their
debug information, the code with the Ifado source of this repository as the
model. The functions were compared with SigmaStar's compiled ones. Bugs of
SigmaStar's were fixed after that, in separate commits, so the code now
behaves differently from the SDK's in those places. They are listed in
[ifliegen-vendor-bugs.md](ifliegen-vendor-bugs.md).

**The encoder's program.** The H.264/H.265 encoder has a RISC-V processor of its
own, and it runs SigmaStar's program (version 3.1.5-20251119). It is machine
code, carried as the array `g_topRiskBitCode` (186796 bytes) in
`impl/venc/hal_common/hal/ifliegen/venc/output/hal_venc50_topFirmware.h`. This is
not source code of ours, and there is no source for it here. Without it the
H.264/H.265 encoder does not work.

## Build

```sh
make -C kernel KDIR=<kernel> CHIPARCH=ifliegen ARCH=arm \
     CROSS_COMPILE=arm-openipc-linux-gnueabihf-
make -C userspace CHIPARCH=ifliegen CROSS_COMPILE=arm-openipc-linux-gnueabihf-
```

## Against the SDK's modules

Exported symbols, parameters (name, type, permission, length) and `of:`
aliases are the same. These differ on purpose:

| What | Why |
|------|-----|
| `license` is `GPL v2`, no `author`, no `description` | rebuilt source, see "Origin" |
| `depends` is longer for `mi_sensor`, `mi_scl`, `mi_isp`, `mi_ipu`, `mi_disp`, `mi_fb`, `mi_dummy`, `mi_debug` | the SDK builds the modules one by one and leaves out a dependency it does not know; its modules need the same load order |

## On a camera

An SSC385 camera (64 MB, SC535HAI sensor) runs an OpenIPC image with 14 of these
modules and with the libraries they need. What worked there, without an error:

- 2592x1944 H.264 and H.265 with a second stream of 1280x720 and JPEG
  pictures, all at the same time, at 25 frames per second
- bit rates from 1000 to 8000 kbit/s, also changed while recording
- exposure and white balance with a tuning file; without one the exposure keeps
  its start values, with SigmaStar's modules and libraries as well
- the line buffer between scaler and encoder, the direct link from the ISP
- overlays, moving them, covers, regions of better and worse quality
- mirror and flip, changed while recording
- recording sound at 16 kHz and playing it at 8, 16 and 48 kHz (speed and errors
  only: no microphone or speaker was connected)
- the image operations of `mi_ive`: 0 differences from a calculation on the
  processor, except `Add` (off by one) and a few pixels of `ThreshU16`;
  SigmaStar's library differs in more of the operations
- the neural network unit with the SDK's seven models (face and licence plate
  detection and recognition): the same results as SigmaStar's modules and
  libraries, at the same speed, also after `kill -9` in the middle of a
  calculation. Models have to be converted for this chip (they begin with
  `IG02`); those for infinity6c (`SGSI`) are refused
- the virtual display: 100 pictures at 25 frames per second without a gap
- stopping and starting single streams, `kill -9` while recording, unloading
  and loading the modules, light sleep, also while recording

## Tuning over the network

`MI_IQSERVER_Open` lets SigmaStar's tuning program connect on TCP port 9876. The
protocol has no login: whoever reaches the port can change picture settings and
sensor registers and send files to `/tmp`. Open it only while tuning, in a
network you trust. Nothing in this repository opens it by itself.

## HDR

HDR with the SC535HAI (two exposures) records at 15 frames per second without
errors, but **the picture is not usable**: almost black with a purple cast. The
tuning file of this camera has no data for HDR. SigmaStar's modules, libraries
and sensor driver together give the same picture. With the black level
correction switched on for both exposures (`MI_ISP_IQ_SetObc` and
`MI_ISP_IQ_SetObcP1`, 4096) the purple is gone, but the exposure stays at its
minimum.

Two things are needed on this chip, with SigmaStar's modules too:

- link VIF and ISP with `E_MI_SYS_BIND_TYPE_FRAME_BASE`; with the direct link the
  ISP gets no frames
- switch 3DNR off on a chip with 64 MB; its buffers do not fit at 2592x1944

## Not verified

- the display and the frame buffer: the camera has none
- how sound recorded and played with these modules sounds
- deep sleep with these modules
- SSC385D and SSC387, other sensors
