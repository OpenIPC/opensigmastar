# OpenSigmaStar

Kernel modules for SigmaStar SoCs built from source, and the headers
applications need to use the vendor's media libraries. Used by
[OpenIPC](https://openipc.org/) firmware, the way
[openhisilicon](https://github.com/OpenIPC/openhisilicon) serves HiSilicon.

SigmaStar ships its media stack (`mhal.ko`, `mi_*.ko`, `libmi_*.so`) as
binaries. Where SigmaStar's own source for a piece turns up, in an SDK, a
boot or kernel release, the piece is rebuilt here for the OpenIPC kernels,
so it can be fixed and does not depend on a blob built for one kernel.

## Supported hardware

| Family | SoCs | CHIPARCH | Kernel |
|--------|------|----------|--------|
| infinity6 | SSC323, SSC325 and others (below) | `infinity6` | [`sigmastar-infinity6`](https://github.com/OpenIPC/linux/tree/sigmastar-infinity6) (4.9.84) |
| infinity2m | SSD201, SSD202D, SSR621Q | `infinity2m` | [OpenIPC/linux `sigmastar-infinity2m`](https://github.com/OpenIPC/linux/tree/sigmastar-infinity2m) (4.9.84) |
| iford | SSC029A, SSC029B, SSC029C | `iford` | SigmaStar's Iford SDK IMD00V2.1.0 kernel (5.10.117); no OpenIPC kernel yet |
| ifliegen | SSC385, SSC385D, SSC387 (SSC034A, SSC034B) | `ifliegen` | [`sigmastar-ifliegen`](https://github.com/OpenIPC/linux/tree/sigmastar-ifliegen) (4.9.84), SigmaStar's Ifliegen kernel |
| mercury6 | SSC359G, MSC359G, SSD268G, SSC8836 | `mercury6` | [`sigmastar-mercury6`](https://github.com/OpenIPC/linux/tree/sigmastar-mercury6) (4.9.227), SigmaStar's Mercury6 kernel from the Tapo H500 GPL package |
| infinity6e | SSC30KD, SSC30KQ, SSC338Q, SSC339G | `infinity6e` | [`sigmastar-infinity6e`](https://github.com/OpenIPC/linux/tree/sigmastar-infinity6e) (4.9.84) |
| infinity6b0 | SSC333, SSC335, SSC337, SSC335DE, SSC337DE | `infinity6b0` | [`sigmastar-infinity6b0`](https://github.com/OpenIPC/linux/tree/sigmastar-infinity6b0) (4.9.84) |
| infinity6c | SSC377, SSC377D, SSC377DE, SSC377QE, SSC378DE, SSC378QE | `infinity6c` | [`sigmastar-infinity6c`](https://github.com/OpenIPC/linux/tree/sigmastar-infinity6c) (5.10.61) |
| ifado | SSC373, SSC375 | `ifado` | OpenIPC/linux `sigmastar-ifado` (5.10.117), SigmaStar's Ifado kernel |

## SigmaStar families in OpenIPC

Every SigmaStar family, by its chip ID: its codename, the SoCs and boards
known for it, and what OpenIPC has for it. MStar is SigmaStar's former
name, and its parts (MSC313E, MSC316DC, ...) belong here too. The chip ID is the value of the
register at `0x1F003C00`, which the vendor kernels also show in
`/sys/class/mstar/msys/CHIP_ID` (hex) and `/sys/devices/soc0/soc_id`
(decimal); it names the family, not the part.

The code in brackets is the board the device tree or the SDK's config is
named after (`ifliegen_ssc034a_s01a_defconfig`); OpenIPC shows its board in
`/sys/devices/soc0/machine` (`INFINITY6 SSC009A-S01A QFN88`), chosen by the
build, not read from the chip. "Modules here" is the `CHIPARCH` this
repository builds for.

Sources: OpenIPC/firmware defconfigs, OpenIPC/linux `sigmastar-*` branches,
the [OpenIPC/u-boot `sigmastar` release](https://github.com/OpenIPC/u-boot/releases/tag/sigmastar),
the [openipc.org SigmaStar catalogue](https://openipc.org/cameras/vendors/sigmastar),
[ipctool](https://github.com/OpenIPC/ipctool/blob/master/src/hal/sstar.h)
(chip IDs and family names) and its issues
[#18](https://github.com/OpenIPC/ipctool/issues/18) and
[#21](https://github.com/OpenIPC/ipctool/issues/21).

| Family | Codename | Chip ID | SoCs (board) | OpenIPC kernel | Firmware package | Modules here |
|--------|----------|---------|--------------|----------------|------------------|--------------|
| infinity3 | — | 0xC2 (194) | MSC313E, MSC316DC, MSC316DM; and others | [`sigmastar-infinity3`](https://github.com/OpenIPC/linux/tree/sigmastar-infinity3) (3.18.30) | [`sigmastar-osdrv-msc313e`](https://github.com/OpenIPC/firmware/tree/master/general/package/legacy/sigmastar-osdrv-msc313e) | — |
| infinity5 | Pretzel | 0xED (237) | SSC326D, SSC328Q, SSC329Q; and others | — | — | — |
| mercury5 | — | 0xEE (238) | — | — | — | — |
| infinity6 | Macaron | 0xEF (239) | SSC325 (`ssc009a`), SSC325DE (`ssc009b`); SSC323, SSC325D, SSC327, SSC327D, SSC327DE, SSC327Q; and others | [`sigmastar-infinity6`](https://github.com/OpenIPC/linux/tree/sigmastar-infinity6) (4.9.84) | [`sigmastar-osdrv-infinity6`](https://github.com/OpenIPC/firmware/tree/master/general/package/sigmastar-osdrv-infinity6) | `infinity6` |
| infinity2m | Taiyaki | 0xF0 (240) | SSR621Q (`ssc010a`); SSD201, SSD202D; and others | [`sigmastar-infinity2m`](https://github.com/OpenIPC/linux/tree/sigmastar-infinity2m) (4.9.84) | [`sigmastar-osdrv-infinity2m`](https://github.com/OpenIPC/firmware/tree/master/general/package/sigmastar-osdrv-infinity2m), [`sigmastar-opensdk`](https://github.com/OpenIPC/firmware/tree/master/general/package/sigmastar-opensdk) | `infinity2m` |
| infinity6e | Pudding | 0xF1 (241) | SSC30KD, SSC30KQ, SSC338Q (`ssc012b`); SSC336D, SSC336Q, SSC338D, SSC338G, SSC339G (also marked MSC339G); and others | [`sigmastar-infinity6e`](https://github.com/OpenIPC/linux/tree/sigmastar-infinity6e) (4.9.84) | [`sigmastar-osdrv-infinity6e`](https://github.com/OpenIPC/firmware/tree/master/general/package/sigmastar-osdrv-infinity6e) | `infinity6e` |
| infinity6b0 | Ispahan | 0xF2 (242) | SSC333, SSC335, SSC337 (`ssc009a`); SSC335DE, SSC337DE (`ssc009b`); SSC333DE; and others | [`sigmastar-infinity6b0`](https://github.com/OpenIPC/linux/tree/sigmastar-infinity6b0) (4.9.84) | [`sigmastar-osdrv-infinity6b0`](https://github.com/OpenIPC/firmware/tree/master/general/package/sigmastar-osdrv-infinity6b0) | `infinity6b0` |
| mercury6 | Tiramisu | 0xF4 (244) | SSC359G (also marked MSC359G), SSC8836Q-H; and others | [`sigmastar-mercury6`](https://github.com/OpenIPC/linux/tree/sigmastar-mercury6) (4.9.227) | — | `mercury6` |
| pioneer3 | Ikayaki | 0xF5 (245) | — | — | — | — |
| infinity6c | Maruko | 0xF9 (249) | SSC377, SSC377D (`ssc027a`); SSC377DE, SSC377QE, SSC378DE, SSC378QE (`ssc027d`); and others | [`sigmastar-infinity6c`](https://github.com/OpenIPC/linux/tree/sigmastar-infinity6c) (5.10.61) | [`sigmastar-osdrv-infinity6c`](https://github.com/OpenIPC/firmware/tree/master/general/package/sigmastar-osdrv-infinity6c) | `infinity6c` |
| infinity6f | Souffle | 0xFB (251) | — | — | — | — |
| infinity6d | Iford | — | SSC029A, SSC029B, SSC029C (SDK board `ssz029c`); and others | — (SDK kernel 5.10.117) | — | `iford` |
| infinity6g (probably) | Ifliegen | — | SSC385 (`ssc034a`, QFN128); `ssc034b` (QFN88); SSC385D, SSC387; and others | `sigmastar-ifliegen` (4.9.84) | — | `ifliegen` |
| M6P (Mercury6P) | Mochi | — | — | — | — | — |
| — | Ifado | 0xFF (255) | SSC373 (`ssc032a`, QFN68), SSC375 (`ssc032b`, QFN88); and others | `sigmastar-ifado` (5.10.117) | — | `ifado` |
| — | Muffin | — | — | — | — | — |
| — | Opera | — | — | — | — | — |
| — | Pcupid | — | — | — | — | — |
| — | Ibopper | — | — | — | — | — |
| — | Ifackel | — | — | — | — | — |
| — | Jaguar1 | — | — | — | — | — |

### Open questions

What the sources leave open or disagree on, to be settled as information
comes in:

- Ifliegen is probably infinity6g; nothing published says so yet.
- SSC385 sits on the `ssc034a` board (Ifliegen). The openipc.org catalogue
  puts SSC385, SSC385D and SSC387 in a family of their own, SSC38X; whether
  SSC38X is Ifliegen is not confirmed.
- The part on the `ssc034b` board (QFN88) is not known.
- SSC029A, SSC029B and SSC029C look like board codes rather than part
  names (the Iford SDK's config is `iford_ssz029c_s01b_nor_demo_defconfig`);
  the Iford part names are not known. The OpenIPC/u-boot `sigmastar` release
  lists SSC029A/B/C and SSC034A/B among its SoCs too.
- Mochi is M6P (Mercury6P) as one source recalls it; its chip ID and parts
  are not known.
- Muffin, Opera, Pcupid, Ibopper, Ifackel and Jaguar1: family, chip ID and
  parts not known.
- infinity6c boards: one source gives `ssc027a` as QFN88 and `ssc027b` as
  QFN128; OpenIPC firmware builds its QFN128 parts (DE, QE) for `ssc027d`.
- The board of SSC333DE is not known.
- The openipc.org catalogue says ipctool does not know SSR621Q, but ipctool
  reports it as `SSD20X`; it does not list SSD201, SSD202D, SSC375 or the
  Iford and Ifliegen parts.

## Modules

Two kinds, as in openhisilicon:

- **From source**: built from SigmaStar's own source (from an SDK, boot or
  kernel release) or from this repository's.
- **Relinked**: a vendor module that exists only as a finished `.ko`, turned
  into an object by `scripts/ko2obj.sh` (from openhisilicon) and linked
  again for the kernel at hand with a small init wrapper
  (`kernel/init/<CHIPARCH>/`). The code is SigmaStar's, unchanged (in two
  infinity2m objects a few path strings are rewritten, below). It gets this
  kernel's vermagic and `struct module`, so it follows the OpenIPC kernel
  rather than the SDK's build of it. Each keeps the vendor module's licence.

### infinity2m (NVR)

The whole media stack an SSR621Q NVR loads, in this order:

| Module | Kind | What it is |
|--------|------|------------|
| `open_mhal.ko` | relinked + display/panel/regions from source | MHAL: display, GOP/regions, panel (these three from SigmaStar's source, below), GE, DIVP, CMDQ, audio, JPEG/H.264/H.265 encoder HALs |
| `open_mi_common.ko`, `open_mi_sys.ko` | relinked | MI core, buffers, binding |
| `open_mi_ao.ko`, `open_mi_gfx.ko`, `open_mi_divp.ko`, `open_mi_vdec.ko`, `open_mi_ai.ko`, `open_mi_ipu.ko`, `open_mi_disp.ko`, `open_mi_venc.ko`, `open_mi_panel.ko` | relinked | MI modules (the SDK's `.mods_depend` order); each makes `/dev/mi_<x>` |
| `open_fbdev.ko` | relinked | GOP framebuffer, `/dev/fb0` (`default_config_path_file=<fbdev.ini>`) |
| `open_hdmitx.ko` | source | HDMI transmitter (below) |
| `open_hdmi.ko` | source | switches HDMI on (below) |

The relinked modules come from the i2m NVR SDK (2020-03), the release the
MI libraries and headers in `include/infinity2m` match. What the SDK puts
in `/config` they find elsewhere:

- `open_mi_sys` runs `<default_config_path>/config_tool` while it loads
  (memory map, panel timings, PQ defaults) and waits for it; OpenIPC
  firmware passes `default_config_path=/usr/lib/sigmastar` and builds its own
  `config_tool` from source (sigmastar-osdrv-infinity2m).
- `open_fbdev` reads the file named by `default_config_path_file`.
- `open_mi_vdec` loads its decoder firmware from
  `/lib/firmware/chagall-normal.bin` and `/lib/firmware/chagall-latency.bin`:
  these paths, and two debug commands that called an SDK tool in `/config`,
  are rewritten in the committed objects (`scripts/restring.py`,
  `kernel/obj/infinity2m/restring.txt`, [docs/infinity2m.md](docs/infinity2m.md)).

### iford and ifliegen

The modules have the SDK's names and are drop-in replacements for its
`mi_*.ko`. Both sets are built from source.

| Modules | CHIPARCH | Notes |
|---------|----------|-------|
| `mi_common`, `mi_sys`, `mi_sensor`, `mi_rgn`, `mi_disp`, `mi_fb`, `mi_dummy`, `mi_aio`, `mi_vif`, `mi_isp`, `mi_scl`, `mi_ive`, `mi_ai`, `mi_ao`, `mi_ldc`, `mi_shadow`, `mi_venc`, `mi_vdisp`, `mi_ipu`, `mi_debug` | iford | See [docs/iford.md](docs/iford.md). |
| `mi_common`, `mi_sys`, `mi_rgn`, `mi_sensor`, `mi_vif`, `mi_scl`, `mi_isp`, `mi_venc`, `mi_ive`, `mi_ipu`, `mi_vdf`, `mi_vdisp`, `mi_disp`, `mi_fb`, `mi_aio`, `mi_ai`, `mi_ao`, `mi_dummy`, `mi_debug` | ifliegen | See [docs/ifliegen.md](docs/ifliegen.md). |

### Modules from source

| Module | CHIPARCH | What it is | Source |
|--------|----------|------------|--------|
| `open_hdmitx.ko` | infinity2m | HDMI transmitter driver: the `sstar,hdmitx` platform driver, exporting the `MhalHdmitx*` API the vendor's `mi_hdmi` calls. The i2m NVR SDK's `mhal.ko` has no HDMI TX. | SigmaStar, `boot_621_release_20200522` `drivers/mstar/hdmitx`, its Linux OS layer (`kernel/hdmitx`) |
| `open_mhal.ko` (part) | infinity2m | Display (`MHAL_DISP_*`), panel (`MhalPnl*`) and regions/GOP (`MHAL_RGN_*`) HALs with their Linux OS layers, linked into the relinked `mhal` in place of the SDK's own copies; see [docs/infinity2m.md](docs/infinity2m.md). | SigmaStar, `boot_621_release_20200522` `drivers/mstar/{disp,panel,rgn,common}` (`kernel/disp`, `kernel/panel`, `kernel/rgn`, `kernel/common`) |
| `open_hdmi.ko` | infinity2m | Switches the HDMI output on through that API, from sysfs: `/sys/kernel/open_hdmi/output` (write `1080p60`, `1080p50`, `720p60`, `720p50`, `1024x768p60`, `1280x1024p60`, `1440x900p60` or `off`), `hpd`, `edid`. Parameters `output=` (on at load) and `color=rgb444\|yuv444` (RGB 4:4:4 by default, as the display hands the transmitter RGB; `yuv444` has the transmitter convert to YCbCr). | this repository (`kernel/hdmi`) |

| `mhal.ko`, `mi_common.ko`, `mi_sys.ko`, `mi_sensor.ko`, `mi_vif.ko`, `mi_vpe.ko`, `mi_divp.ko`, `mi_venc.ko`, `mi_rgn.ko`, `mi_shadow.ko`, `mi_ai.ko`, `mi_ao.ko` | infinity6 | SigmaStar's infinity6 camera media stack; drop-ins for the SDK's modules | rebuilt in this repository from SigmaStar's 4.9.84 modules (`kernel/infinity6`); see [docs/infinity6.md](docs/infinity6.md) |
| `mhal.ko`, `mi_common.ko`, `mi_sys.ko`, `mi_rgn.ko`, `mi_ldc.ko`, `mi_ai.ko`, `mi_ao.ko`, `mi_mipitx.ko`, `mi_sensor.ko`, `mi_shadow.ko`, `mi_divp.ko`, `mi_vif.ko`, `mi_vpe.ko`, `mi_venc.ko`, `mi_ipu.ko`; `mi_alsa.ko`, `mi_cipher.ko`, `mi_disp.ko`, `mi_gyro.ko`, `mi_panel.ko`, `mi_vdisp.ko` | infinity6e | SigmaStar's whole Infinity6E camera media stack; drop-ins for the SDK's modules | rebuilt in this repository from the modules OpenIPC firmware ships and, for the last six, the SDK's (`kernel/infinity6e`); see [docs/infinity6e.md](docs/infinity6e.md) |
| `mhal.ko`, `mi_common.ko`, `mi_sys.ko`, `mi_sensor.ko`, `mi_vif.ko`, `mi_vpe.ko`, `mi_divp.ko`, `mi_venc.ko`, `mi_rgn.ko`, `mi_shadow.ko`, `mi_ai.ko`, `mi_ao.ko` | infinity6b0 | SigmaStar's infinity6b0 camera media stack; drop-ins for the SDK's modules | rebuilt in this repository from the modules OpenIPC firmware ships (`kernel/infinity6b0`); see [docs/infinity6b0.md](docs/infinity6b0.md) |
| `mhal.ko`, `mi_common.ko`, `mi_sys.ko`, `mi_sensor.ko`, `mi_vif.ko`, `mi_isp.ko`, `mi_scl.ko`, `mi_rgn.ko`, `mi_ldc.ko`, `mi_shadow.ko`, `mi_venc.ko`, `mi_ai.ko`, `mi_ao.ko` | mercury6 | SigmaStar's whole Mercury6 camera media stack: the MHAL hardware layer (all 251 files: ISP and its 3A, VIF/CSI/sensor interface, scaler, encoders, display, audio, ...) and the MI modules; drop-ins for the SDK's modules, including the dewarp (ePTZ) and MVE algorithm libraries SigmaStar's `mi_ldc` linked as prebuilt archives | rebuilt in this repository from SigmaStar's 2021-11-16 Mercury6 modules, whose full debug information names every original file, function, type and line (`kernel/mercury6`); see [docs/mercury6.md](docs/mercury6.md) |
| `mi.ko` | infinity6c | SigmaStar's whole Infinity6c camera media stack in one module: the hardware layer and all MI modules; a drop-in for the SDK's `mi.ko` | rebuilt in this repository from SigmaStar's 2024-06-18 module, which has full debug information (`kernel/infinity6c`); see [docs/infinity6c.md](docs/infinity6c.md) |
| `mi.ko`, `mi_ipu.ko`, `mi_debug.ko` | ifado | SigmaStar's whole Ifado camera media stack: `mi.ko` has the hardware layer and all MI modules, `mi_ipu.ko` the neural network unit, `mi_debug.ko` the optional status files | rebuilt in this repository from the `sstar_mi.ko` of an SSC373 camera's firmware (`kernel/ifado`); the encoder's own processor runs SigmaStar's program, which is included as data, not as source; see [docs/ifado.md](docs/ifado.md) |
| `libmi_*.so`, `libcus3a.so`, `libispalgo.so` and the detection, audio and codec libraries | ifado | the 32 user-space libraries for it | the infinity6c sources, with what differs on this chip in `userspace/ifado`; see [docs/ifado.md](docs/ifado.md) |
| `libmi_*.so`, `libcus3a.so`, `libispalgo.so` | infinity6c | the SDK's user-space MI libraries, which applications link: drop-ins with the exports of SigmaStar's 2024-06-18 build | rebuilt in this repository from that build, most of it from its full debug information (`userspace/infinity6c`); see [docs/infinity6c.md](docs/infinity6c.md) |
| `libMD_LINUX.so`, `libOD_LINUX.so`, `libVG_LINUX.so`, `libSRC_LINUX.so`, `libAEC_LINUX.so`, `libAGC_LINUX.so`, `libANR_LINUX.so`, `libAPC_LINUX.so`, `libAED_LINUX.so`, `libSSL_{2,4}MIC_LINUX.so`, `libBF_{2,4}MIC_LINUX.so`, `libg711.so`, `libg726.so`, `libfbc_decode.so` | infinity6c | the SDK's detection and audio algorithms, sound codecs and frame buffer decoder | written in this repository from the behaviour of SigmaStar's build, partly on public code (`userspace/infinity6c`); see [docs/infinity6c.md](docs/infinity6c.md) |
| `libcam_os_wrapper.so`, `libcam_fs_wrapper.so` | infinity6c | SigmaStar's CamOs OS abstraction for user space | SigmaStar's own GPL source, from its kernel tree (`userspace/infinity6c`) |

### Libraries from source

| Libraries | CHIPARCH | What they are | Source |
|-----------|----------|---------------|--------|
| `libmi_*.so` (ai, ao, divp, iqserver, isp, rgn, sensor, sys, venc, vif, vpe) | infinity6 | the SDK's user-space MI libraries: drop-ins with the same exports | rebuilt in this repository from SigmaStar's libraries (`userspace/infinity6`); see [docs/infinity6.md](docs/infinity6.md) |
| `libmi_*.so` (ai, ao, common, disp, divp, gfx, gyro, hdmi, ipu, iqserver, isp, jpd, ldc, mipitx, panel, rgn, scl, sed, sensor, shadow, sys, vdec, vdf, vdisp, venc, vif, vpe), `libcus3a.so`, `libispalgo.so` | mercury6 | the SDK's user-space MI libraries, which applications link: drop-ins with the same exports and ioctls | rebuilt in this repository from SigmaStar's 2021-11-16 Mercury6 libraries, which carry full debug information (`userspace/mercury6`); see [docs/mercury6.md](docs/mercury6.md) |
| `libcam_os_wrapper.so`, `libcam_fs_wrapper.so` | mercury6 | SigmaStar's CamOs OS abstraction for user space | SigmaStar's own source, at the revision the SDK's libraries were built from (`userspace/mercury6`) |
| `libmi_*.so` (ai, ao, cipher, common, disp, divp, gyro, ipu, iqserver, isp, ive, ldc, mipitx, panel, rgn, sed, sensor, shadow, sys, vdf, vdisp, venc, vif, vpe), `libcus3a.so`, `libispalgo.so`, `libcam_os_wrapper.so`, `libcam_fs_wrapper.so`, and the detection, sound and codec libraries | infinity6e | the SDK's user-space libraries, which applications link: drop-ins for them | rebuilt in this repository from SigmaStar's libraries; the detection and sound libraries are new source, partly shared with infinity6c (`userspace/infinity6e`); see [docs/infinity6e.md](docs/infinity6e.md) |
| `libmi_*.so` (ai, ao, common, disp, divp, gyro, ipu, iqserver, isp, ive, ldc, panel, rgn, sed, sensor, shadow, sys, vdf, venc, vif, vpe), `libcus3a.so`, `libispalgo.so`, `libcam_os_wrapper.so`, `libcam_fs_wrapper.so`, and the detection, sound and codec libraries | infinity6b0 | the SDK's user-space libraries, which applications link: drop-ins for them | rebuilt in this repository from SigmaStar's libraries; most sources are shared with infinity6e and infinity6c (`userspace/infinity6b0`, `userspace/infinity6b0.mk`); see [docs/infinity6b0.md](docs/infinity6b0.md) |
| `libmi_*.so`, `libcus3a.so`, `libispalgo.so`, `libsigma3a.so`, `libcam_os_wrapper.so`, `libcam_fs_wrapper.so`, `libss_mbx.so`, the detection, sound and codec libraries, `libsstaralgo_*.so`, `libgdl.so`, `libKWS_LINUX.a` | iford | the SDK's user-space libraries, which applications link: drop-ins for them | rebuilt in this repository from SigmaStar's libraries, many from the sources of ifado, ifliegen, infinity6c and mercury6 (`userspace/iford`, `userspace/iford.mk`); see [docs/iford.md](docs/iford.md) |
| `libmi.so`, `libmi_isp.so`, `iqserver.so`, `libMTE_LINUX.so`, `libcamera.so`, `libCam*.so`, `libISP*.so`, `libOMX_*.so`, `libat.so`, `libtinyalsa.so` | infinity3 | the SDK's user-space libraries: drop-ins for them | rebuilt in this repository from SigmaStar's libraries and the open-source projects they contain (`userspace/infinity3`, `userspace/infinity3.mk`); see [docs/infinity3.md](docs/infinity3.md) |
| `libsigma3a.so` | infinity6e | SigmaStar's 3A algorithm library | rebuilt in this repository from the Infinity6E build that SigmaStar's 2021-11-16 Mercury6 release also ships, with full debug information (`userspace/infinity6e`); not checked against an Infinity6E SDK |

MI_DISP itself (`mi_disp.ko`) is still the SDK's; the display HAL under it
is now from source. Start the display first, then write the same timing to
`open_hdmi/output`.

## Build

`scripts/ko2obj.sh` made `kernel/obj/<CHIPARCH>/*.o_shipped`, and for
infinity2m `scripts/restring.py` then rewrote the strings listed in
`kernel/obj/infinity2m/restring.txt`; they are only needed to add or
remake a module. `scripts/weaken.sh` runs during the build: it lets
the disp/panel/rgn source objects replace their vendor copies inside
`open_mhal.ko` ([docs/infinity2m.md](docs/infinity2m.md)). Against an OpenIPC SigmaStar kernel tree that has been built:

```sh
make -C kernel KDIR=<kernel> CHIPARCH=infinity2m \
     ARCH=arm CROSS_COMPILE=arm-openipc-linux-gnueabihf-
```

iford and ifliegen build the same way against their SDK kernels, infinity6
against OpenIPC/linux `sigmastar-infinity6`, infinity6e against `sigmastar-infinity6e`,
infinity6b0 against `sigmastar-infinity6b0`,
mercury6 against a Mercury6 4.9.227 kernel, infinity6c against OpenIPC/linux
`sigmastar-infinity6c`, ifado against `sigmastar-ifado`; the docs pages give the kernel configs and toolchains.

The user-space libraries of mercury6, infinity6c, infinity6e, infinity6b0, iford, ifado and infinity3 build with the toolchain
alone:

```sh
make -C userspace CHIPARCH=mercury6 CROSS_COMPILE=arm-openipc-linux-gnueabihf-
make -C userspace CHIPARCH=infinity6c CROSS_COMPILE=arm-openipc-linux-musleabihf-
make -C userspace CHIPARCH=infinity6e CROSS_COMPILE=arm-openipc-linux-gnueabihf-
make -C userspace CHIPARCH=infinity6b0 CROSS_COMPILE=arm-openipc-linux-musleabihf-
make -C userspace CHIPARCH=iford CROSS_COMPILE=arm-openipc-linux-musleabihf-
make -C userspace CHIPARCH=ifado CROSS_COMPILE=arm-openipc-linux-musleabihf-
make -C userspace CHIPARCH=infinity3 CROSS_COMPILE=arm-openipc-linux-musleabihf-
```

infinity6's build the same way with `CHIPARCH=infinity6` (GCC 12 or newer).

OpenIPC firmware builds it as the `sigmastar-opensdk` package.

### Kernel ABI of the relinked modules

A relinked module still has the SDK kernel's structure layouts, inline
code and constants compiled in. `scripts/kabi-check.py` compares a kernel
tree with what the infinity2m vendor modules expect
(`kernel/kabi/infinity2m.json`, from the SDK modules' DWARF and
disassembly):

```sh
make -C kernel kabi-check KDIR=<kernel> CHIPARCH=infinity2m \
     ARCH=arm CROSS_COMPILE=arm-openipc-linux-gnueabihf-
```

OpenIPC firmware's configuration passes; several common options must not
change (`PREEMPT`, `SMP`, `DEBUG_SPINLOCK`, `DEBUG_MUTEXES`, `HZ`,
`VMSPLIT_3G`, ...), and the modules cannot move to 5.10 or later. See
[docs/kabi.md](docs/kabi.md), which also covers `KCOMPAT=1`, a study build
of the modules for a 5.10 kernel with `open_kcompat.ko`.

## Headers

`include/<CHIPARCH>/` holds the MI headers (`mi_*.h`) that match the
family's libraries: for infinity2m with `sstarFb.h`, the ones OpenIPC
firmware ships; for iford, the SDK's `release/include` as
shipped, which its module build uses too; for mercury6, the
`release/include` of the Tapo H500 GPL package (its `isp/` and `ipu/`
symlinks resolved to the Mercury6 `tiramisu` copies); for infinity6c, ifado
and ifliegen, our own headers with SigmaStar's names and layouts; for infinity6,
SigmaStar's SDK headers corrected to the layouts of the infinity6 binaries
([docs/infinity6.md](docs/infinity6.md#headers)). For
infinity2m they match the i2m NVR SDK (2020-03). That SDK's `libmi_vdec`
has no `stErrHandlePolicy` in `MI_VDEC_VideoAttr_t` (4 bytes, from its
DWARF), so the header leaves it out.

## Status

infinity6: the twelve modules and eleven libraries build from source. Built
from these sources, they ran on an SSC323 camera with a GC2053 sensor (video,
snapshots and audio capture over repeated restarts, and invalid ioctl input)
without a kernel oops; `libmi_isp` and `libmi_iqserver` changed after that
run, and most fixed failure paths were never reached
([docs/infinity6.md](docs/infinity6.md), [bugs](docs/infinity6-vendor-bugs.md)).

infinity2m: the whole set builds against OpenIPC/linux `sigmastar-infinity2m`
and runs in qemu-bench's `ssr621q` machine on an OpenIPC firmware image,
where an NVR application decodes four cameras (H.264 and H.265) to the
display with it, as with the SDK's own `.ko` files. The machine does not
model the HDMI transmitter's signal, and **nothing has run on hardware** yet.

The display, panel and region parts of `open_mhal.ko` come from source
(boot release, 2020-05) and run the same NVR scene in that machine; how they
are combined with the SDK's `mhal` (2020-03) and what was checked is in
[docs/infinity2m.md](docs/infinity2m.md).

iford: all 20 modules and 71 libraries build from source. In qemu-bench's `ssc029` the
modules run the SDK's `preview` (sensor, VIF, ISP, scaler, H.264) to RTSP with the
same picture as SigmaStar's own modules. The program of the encoder's processor is
SigmaStar's, carried as data. **Nothing has run on hardware** yet
([docs/iford.md](docs/iford.md), bugs of the [modules](docs/iford-vendor-bugs.md) and
[libraries](docs/iford-library-bugs.md)).

ifliegen: all 19 modules and 39 of the SDK's 47 shared libraries build from source,
with the exported symbols and parameters of SigmaStar's. On an SSC385 camera with an SC535HAI
sensor 14 of the modules record video, pictures and sound with our libraries.
SigmaStar's bugs found on the way are fixed
([list](docs/ifliegen-vendor-bugs.md)). As on ifado, the processor in the
H.264/H.265 encoder runs SigmaStar's program, which is carried as data in
`hal_venc50_topFirmware.h` (186796 bytes); it is not source code of ours
([docs/ifliegen.md](docs/ifliegen.md)).

mercury6: all eleven kernel modules build from source against a Mercury6
4.9.227 kernel. In qemu-bench's `ssc359g` machine they run a sensor → VIF →
ISP → scaler pipeline with `poll()` and give the same frames, the same
kernel log and `/proc/mi_modules` output, and the same load and unload as
SigmaStar's own modules ([docs/mercury6.md](docs/mercury6.md)), also with
all of SigmaStar's user-space libraries replaced by ours. SigmaStar's bugs
of severity 1-3 found on the way are fixed
([docs/mercury6-vendor-bugs.md](docs/mercury6-vendor-bugs.md)), and the
whole stack can be unloaded and loaded again. Not run on hardware.

infinity6c: `mi.ko` builds from source, with no SigmaStar object in it. It has
the same exports, parameters and data as SigmaStar's module, its functions were
compared with SigmaStar's in an emulator, and it runs a sensor → VIF → ISP →
scaler pipeline in qemu-bench's `ssc377d`
([docs/infinity6c.md](docs/infinity6c.md)). Then 291 of SigmaStar's own bugs
were fixed ([list](docs/infinity6c-vendor-bugs.md)). It runs on an SSC377D
camera with an IMX335 sensor. All 50 user-space libraries of the SDK and
its nine static archives are built from source too and were compared with
SigmaStar's in emulators; 15 of the libraries have run on a camera
([bugs found in SigmaStar's](docs/infinity6c-library-bugs.md)).

ifado: `mi.ko`, `mi_ipu.ko` and the libraries build from source, with no
SigmaStar object in them. In qemu-bench's `ssc373` and `ssc375` machines the
modules stream H.264, H.265, JPEG and raw pictures with regions, play and record
sound, run IVE and IPU jobs, and give the same number of frames and the same
stream sizes as SigmaStar's module. They can be unloaded and loaded again.
390 of SigmaStar's own bugs were fixed
([list](docs/ifado-vendor-bugs.md)). On a camera with an SSC375A and an SC431HAI
sensor two streams run at once (H.265 or H.264 at 2560x1440 and a smaller H.264
one) without a lost picture; the other parts have run in QEMU only. The
H.264/H.265 encoder of this chip has a RISC-V processor of its own. It runs
SigmaStar's program, which is carried as data in `hal_venc50_firmware.h` (22368 bytes); it is
not source code of ours ([docs/ifado.md](docs/ifado.md)).

### Known bugs

**ifado and infinity6c: colours with a saturation other than neutral.**
`IQ_CCM_SaturctionCalc` in `iq_regset.c` changes the colour matrix while it is
still reading it. The rows calculated later use values that were already changed,
so colours can be off. It happens when the saturation of the colour matrix, which
is the value in the tuning file times the correction that an application can set
for a hot or cold chip (`u8ColorToneRatio`), is not exactly 100 %. At 100 % the
matrix stays as it is and there is no error.

This is SigmaStar's behaviour and is kept on purpose: the tuning files were made
with it, so a fix changes their colours and first needs a comparison of pictures on
a camera. It is open in the lists of
[ifado](docs/ifado-vendor-bugs.md) and
[infinity6c](docs/infinity6c-vendor-bugs.md). On mercury6 it is fixed
([list](docs/mercury6-vendor-bugs.md)).

## License

The repository is GPL-3.0 (`LICENSE`). `kernel/hdmi` and `kernel/kcompat`
are GPL-2.0, as kernel modules. The vendor sources under `kernel/hdmitx`,
`kernel/disp`, `kernel/panel`, `kernel/rgn` and `kernel/common` and the headers
under `include/` and `userspace/{mercury6,infinity6c}/libcam_{os,fs}_wrapper`
keep SigmaStar's own notices. The modules and libraries under `kernel/mercury6` and
`userspace/mercury6` are rebuilt from SigmaStar's binaries, which declare
`MODULE_LICENSE("PROPRIETARY")` for most modules; the source here is our work
and its modules are tagged GPL. The files in `kernel/mercury6/sensordriver` are
SigmaStar's and keep their notices and their tag.
`kernel/infinity6` and `userspace/infinity6` are rebuilt from SigmaStar's
binaries; the module sources are marked GPL-2.0 and keep the modules'
`MODULE_LICENSE` and `MODULE_AUTHOR` lines.
`kernel/infinity6c` and `userspace/infinity6c` are rebuilt from SigmaStar's
binaries as well, apart from the two wrapper libraries; the module
declares `MODULE_LICENSE("GPL")`. Their third-party code (cJSON, WebRTC,
RNNoise, speexdsp, Ne10, spandsp, Sun's G.711 and a SHA-256) keeps its own
licence headers, and some audio libraries contain tables that are SigmaStar's
data; [docs/infinity6c.md](docs/infinity6c.md) lists both. The headers in
`include/infinity6c` are generated from the module's
debug information, with the SDK's headers as the reference for names and
constants. `kernel/ifado` and `userspace/ifado` are rebuilt from SigmaStar's
binaries too. Their modules declare `MODULE_LICENSE("GPL")`, and
`kernel/ifado/impl/common/cjson.c` keeps the MIT licence of cJSON. The program
of the encoder's processor and the tables listed in
[docs/ifado.md](docs/ifado.md) are SigmaStar's data.
`kernel/iford/src` and `userspace/iford` are rebuilt from SigmaStar's binaries too;
`kernel/iford/init`, `kernel/iford/include` and `include/iford` are SigmaStar's files and
keep their notices. The third-party code is listed in [docs/iford.md](docs/iford.md).
The third-party code in `kernel/mercury6/mi_ldc`
(cJSON, math-sll and the Simd Library, MIT; ncnn, BSD-3) keeps its own
licence headers.
