# Mercury6 (SSC359G, MSC359G, SSD268G, SSC8836)

`CHIPARCH=mercury6`. SigmaStar's SDK name for the family is TIRAMISU.
Kernel: Linux 4.9.227 with SigmaStar's Mercury6 `drivers/sstar`, as in the
Tapo H500 GPL package (`ssd920_sdk/kernel`).

## What is built

Every kernel module of SigmaStar's Mercury6 camera media stack, from source:

| Module | Source |
|--------|--------|
| `mhal.ko` | `kernel/mercury6/mhal/`: all 251 files of SigmaStar's `sdk/mhal` in their original tree (ISP, ISP 3A algorithms, ISP middle layer, VIF, CSI, sensor interface, VPE/scaler, LDC, region/GOP, CMDQ, mload, H.264/H.265/JPEG encoder HAL and the WAVE5 host API, JPEG decoder, audio, DIVP, GE, display, panel, HDMI TX, MIPI TX, IPU, early init) |
| `mi_common.ko`, `mi_sys.ko`, `mi_sensor.ko`, `mi_vif.ko`, `mi_isp.ko`, `mi_scl.ko`, `mi_rgn.ko`, `mi_ldc.ko`, `mi_shadow.ko`, `mi_venc.ko` | `kernel/mercury6/<module>/` |
| `mi_ai.ko`, `mi_ao.ko` (microphone and speaker) | `kernel/mercury6/<module>/`, from the 2022 module set (see [Audio](#audio)) |
| `mi_ipu.ko`, `mi_gfx.ko` | `kernel/mercury6/mi_ipu/`, `kernel/mercury6/mi_gfx/`: the neural network unit and the 2D engine, from SigmaStar's 2022 release (`project_commit.bfeeaaa sdk_commit.460fb72`) with the changes of the 2024 firmware |
| `gc5623_MIPI_master.ko`, `gc5623_MIPI_slave.ko` | `kernel/mercury6/sensordriver/gc5623/`: GalaxyCore GC5623 (2304x1944, MIPI), SigmaStar's GC4653 driver from the same SDK with the GC5623's registers and the register tables of the vendor's GC5623 modules; the slave differs only in frame sync, for two-sensor boards |

`mi_ldc.ko` also links two algorithm libraries that SigmaStar's build took
from the SDK's prebuilt `sigma_common_libs` archives, with no debug
information. Both are source now:

- `mi_ldc/eptz/` (`libeptzLinux.a`, the 33 members mi_ldc links): the
  ePTZ/dewarp map generator, floating point, built with SigmaStar's
  options (`-Ofast`, NEON). It contains cJSON 1.7.12 (MIT) and math-sll
  v1.19 (MIT) with SigmaStar's changes (CamOs allocation, no libc), and
  ncnn's bilinear resize (BSD-3).
- `mi_ldc/mve/` (`libMVE_LINUX.a`): SigmaStar's `MI_MVE_*` wrapper over the
  Simd Library (MIT; the release is 4.3.76 to 4.6.94, which all build to the
  same code) and ncnn's pixel resize (BSD-3). The C++ files are built with
  g++ and linked into one object that exports only the `MI_MVE_*` symbols
  mi_ldc calls, as SigmaStar's archive did. `mi_mve_multiband_blending.c` is
  ours: the 2024 firmware runs the same steps on the IVE engine.

Both were checked function by function in an emulator against SigmaStar's
objects on the same inputs (every SDK dewarp configuration end to end, and
the MVE functions mi_ldc calls), with the same results.

The reference is SigmaStar's module set in the Tapo H500 GPL package
(`project/release/chip/m6/xvr/common/glibc/9.1.0/modules/4.9.227`,
"project_commit.4314ad5 sdk_commit.0912413", built 2021-11-16 with gcc 9.1).
Those modules were built with full DWARF, which gives every original file
name and path, every function with its parameters and locals, every type
with its layout and the line table. The sources keep that structure:

- One `.c` per original file, same name and path, functions and file-scope
  variables in original line order. Very large files are split into a `.c`
  and an `.inc` it includes (one translation unit, as the original);
  `disp/hal/mercury6/src/hal_disp.c` includes 18 other `.c` files, as
  SigmaStar's does.
- Headers are generated from the DWARF in declaration order, at their
  original paths (several share a basename in different directories), with
  relative includes. SigmaStar's modules were not all built against the
  same versions of shared headers (for example `MHalVpeIspInputConfig_t`
  is 60 bytes in mi_isp and 68 in mhal), so each MI module keeps its own
  copy of the MHAL headers it uses. Packed structs, explicit alignment and
  register-map padding are restored from the member offsets. Each module
  or subsystem has a `*_layout_check.c` that asserts its struct sizes and
  member offsets against the DWARF at build time.
- Macros are not in DWARF: their names are ours, their values come from the
  binaries. Log and BUG macros take the line number SigmaStar printed, so
  every message is the same text.
- Exports, module parameters (names included: mhal's built-in-style files
  prefix theirs with the file name, as SigmaStar's build did), ioctl
  numbers and `.modinfo` are SigmaStar's, so the SDK's user-space libraries
  and other modules work with these unchanged. The public MI headers are
  `include/mercury6`.
- mhal's sources are built as built-in code (`mhal/builtin.h`), as
  SigmaStar built them, except `module.c` and
  `vcodec/drv/common/drv_vcodec_common.c`, which were module code.

SigmaStar's bugs found while rebuilding were kept at first, so the modules
could be compared with SigmaStar's; they are fixed on top, and
[mercury6-vendor-bugs.md](mercury6-vendor-bugs.md) lists every bug found,
in the modules and the libraries, with what became of it. All of severity
1-3 (crash, hang, memory corruption, wrong data in normal use, crashes and
leaks on error paths) are fixed, except those checked and found harmless
and ten whose fix needs a design decision; severity 4-6 are listed and
still open. Besides those:

- `mi_sys` tears down on module unload. SigmaStar's module exit never
  called `MI_SYS_IMPL_Exit`, so after `rmmod` its `mi_log` thread kept
  running in the freed module and oopsed.
- `mhal`, `mi_isp` and `mi_scl` undo on unload what they set up at load
  (VIF and MIPI TX, device nodes, misc devices, sysfs links, the ISP
  scaler interrupt, `/proc/isp` and `/proc/scl`), so the whole stack can
  be unloaded and loaded again.
- `mhal` accepts a new ISP mload memory allocator once no mload memory is
  in use, so the MI modules can be reloaded while `mhal` stays loaded.

### Audio

SigmaStar's 2021 recorder set has no `mi_ai.ko`/`mi_ao.ko` in the tree, so
these two are rebuilt from its 2022 camera release ("project_commit.bfeeaaa
sdk_commit.460fb72", GPL, gcc 9.1 `-O3`, full DWARF), against our `mi_sys`,
`mi_common` and `mhal`. The machine code of the 2024 firmware's modules is
the same byte for byte; only the build path and version strings differ.

Load them after `mhal`, `mi_common` and `mi_sys`. `mi_ai` takes a hardware
timer from the device tree (`compatible = "sstar,timer"`). The analog
microphone (AI device 0) and the line out (AO device 0) have dedicated
pins; the `sound` node gives the rest:

- `amp-gpio = <pad level pad level>`: the speaker amplifier's enable pad
  and the level that switches it on, for output channel 0 and 1
  (`PAD_UNKNOWN` = none). On a board with a `padmux` node, `mhal` replaces
  channel 0's pad by the one the padmux table assigns to
  `MDRV_PUSE_AIO_AMP_PWR`, and by none if the table has no such entry, so
  the pad must be there or be given for channel 1 as well.
- `adc23-mode`: mode of the second ADC pair, 1 if absent.
- `digmic-padmux`, `i2s-rx-padmux`, `i2s-tx-padmux` and `i2smck-padmux`
  matter only for digital microphones and I2S codecs.

## User-space libraries

`userspace/mercury6/<library>/` rebuilds every library of SigmaStar's
Mercury6 release that applications link (`project/release/chip/m6/xvr/
common/glibc/9.1.0/mi_libs/dynamic`, the same 2021-11-16 build as the
modules): the 27 `libmi_*.so`, `libcus3a.so` and `libispalgo.so`. They
were built with full DWARF as well and are rebuilt the same way: one `.c`
per original file, private headers from the DWARF with a layout check,
SigmaStar's compiler options as the DWARF records them (per library in
`userspace/mercury6.mk`), and the version strings SigmaStar's build
embedded. Most `libmi_*` libraries pack the API's
arguments into an ioctl to `/dev/mi_<module>`; isp, venc, ai, ao, ipu,
hdmi, iqserver, sed, vdf, cus3a and ispalgo do real work in user space.
Each library keeps its own copy of the ioctl wrapper header, because
SigmaStar's libraries were built against different versions of it.

The release also ships `libsigma3a.so`, which is not a Mercury6 library:
its DWARF has SigmaStar's `master_i6e` SDK paths, its structures differ from
Mercury6's and it calls the AF window functions with the older argument
list. Nothing in the release links or loads it. It is rebuilt as shipped
under `userspace/infinity6e` (`CHIPARCH=infinity6e`).

`libmi_vpe.so` and `libmi_divp.so` were built without optimisation, and
so are ours.

`libcam_os_wrapper.so` and `libcam_fs_wrapper.so` have no debug
information for their own code; they are SigmaStar's source: CamOs
v1.0.37, the revision the release's library identifies itself as
(SigmaStar's v1.0.40 with the `CamOsTcond*` API back and the three later
functions removed), and the CamFs wrapper unchanged.

Their bugs are fixed the same way as the modules'
([mercury6-vendor-bugs.md](mercury6-vendor-bugs.md)). In `libispalgo` an
exposure table with an F-number of 0 divided by zero and ended the program;
it is refused now.

## Build

```sh
make -C kernel KDIR=<Mercury6 4.9.227 kernel> CHIPARCH=mercury6 \
     ARCH=arm CROSS_COMPILE=arm-openipc-linux-gnueabihf-
```

```sh
make -C userspace CHIPARCH=mercury6 CROSS_COMPILE=arm-openipc-linux-gnueabihf-
```

The libraries land in `userspace/out/`.

## How it was checked

- Each module against SigmaStar's: the same exported symbols, every global
  SigmaStar's defines and no others, no undefined symbol SigmaStar's did
  not have, the same module parameters and `.modinfo`.
- Per function, the calls and references to every external symbol were
  compared with the binary (helpers only one side inlines expanded); every
  remaining difference was traced to inlining or code merging between gcc
  9.1 and gcc 13. Initialised data was compared byte for byte, and
  register access widths per function.
- qemu-bench `ssc359g`, our 4.9.227 kernel, a GC5623 on pad 1: an
  application runs sensor → VIF → ISP → scaler (realtime bind), polls the
  scaler port and takes four NV12 frames, then every file under
  `/proc/mi_modules` is read and all modules are unloaded. With all eleven
  modules from source, the frames, the whole kernel log (addresses and
  numbers masked) and the unload are the same as with SigmaStar's modules.
  The same holds with every SigmaStar user-space library replaced by
  ours as well (the application links sys, sensor, vif, isp, scl, venc,
  common, cus3a, ispalgo and the CamOs wrappers).
- The comparisons above were made before the bug fixes. With the fixes,
  the exported symbols, `.modinfo` and `NEEDED` lists are unchanged; the
  qemu run gives the same frames and kernel log as SigmaStar's modules,
  except that nothing oopses after unload. Two load-capture-unload
  passes, unloading and loading `mhal` as well, give the same frames
  each time and leave the kernel's devices, interrupts, sysfs and `/proc`
  as they were before the first load; the same holds with `mhal` kept
  loaded between the passes.
- Each library against SigmaStar's: the same exported symbols, no
  undefined symbol SigmaStar's did not have (except `stat`, which newer
  glibc links where SigmaStar's had `__xstat`), the same `NEEDED` list, the same
  ioctl request at every call site, the same initialised data, and the same
  calls per function, every remaining difference traced to gcc 9.1 against
  gcc 13. `libispalgo` was also run function by function in an emulator
  next to SigmaStar's on the same inputs, with the same results.
  That run does not exercise encoding, regions, LDC, audio, display,
  decoding or the libraries the application does not link; for those the
  static comparisons are the evidence.
- Twelve libraries call CamOs without listing `libcam_os_wrapper` as
  `NEEDED`, as in SigmaStar's build; ours list it, so a program that links
  only `libmi_venc` (for example) loads.
- `libmi_venc` needs `mi_venc.ko` from this repository: it passes the device
  number first, and its commands from 66 on are one higher than in the
  2021-11-16 library. The module tells the two apart by the size of the
  arguments, so SigmaStar's library works with it too; ours does not work with
  SigmaStar's module.
- qemu-bench `ssc359g` with the 2023 encoder firmware (`23090516`), GC5623
  on both pads, `mi_sys` loaded with `cmdQBufSize=3072 logBufSize=256` as
  SigmaStar's loader does: H.265, H.264 and JPEG, 30 frames each, decode
  with ffmpeg; sensor → VIF → ISP → scaler and the same into H.265, ten
  start-stop cycles of 30 frames each; both sensors stacked → ISP → LDC
  stitch (the MC-D80's factory table) → scaler → H.265 at 1920×912, twelve
  cycles; three rounds of unloading and loading every module, each with a
  capture and a stitch; no oops.

Not run on hardware.

## Vendor data

The run-time files the stack reads but nothing here builds (the encoder
firmware, ISP tuning, the IQ tool's API description and the MC-D80's
factory stitch tables) are in `firmware/mercury6/`, with their versions in
its README. The encoder driver loads any firmware build of its own
interface version (`03`), since no firmware of the build it was made for
(`21110510`) is published.
