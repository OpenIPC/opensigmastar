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
constants. They keep SigmaStar's names, values and structure layouts, so
software written for the SDK headers builds and runs unchanged.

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
197, among them:

- an application could write over kernel memory or stop the kernel with wrong
  ioctl arguments, buffer handles or debug commands
- after a streaming process was killed, the next start could stop the kernel
- when the encoder did not stop in time, unloading the module could stop the
  kernel

Commands, structures, exports and module parameters did not change, so
SigmaStar's libraries work as before. The bugs still open are
in the list too.

## Build

```sh
make -C kernel KDIR=<infinity6c 5.10.61 kernel> CHIPARCH=infinity6c \
     ARCH=arm CROSS_COMPILE=arm-openipc-linux-musleabihf-
```

The kernel tree must have SigmaStar's `drivers/sstar`, as OpenIPC's has.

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

## On a camera

Tested on one SSC377D camera (IMX335, 2592x1944, OpenIPC, kernel 5.10.61). The
module was loaded in place of SigmaStar's; the libraries, the sensor driver and
the streaming program stayed as they were. The streaming tests also ran with
SigmaStar's module.

- **H.264, H.265, second stream, JPEG:** same frame counts and sizes. The
  bitrate, the snapshot size and the mean brightness and colour are close to
  SigmaStar's in the same light.
- **Sound input (Opus), on-screen text, flip and mirror, motion detection,
  constant bitrate:** they work.
- **Hard kill:** the streaming program was killed ten times while streaming and
  started again. No crash, and no memory was lost.
- **Unload and load again:** works. After SigmaStar's module is unloaded, the
  next load crashes the kernel, on the camera and in qemu-bench.

- **Copy engine:** calling the API directly showed two calls that hang the engine
  for good, a fill of zero size and an address outside the memory. Both are now
  refused or skipped. The fix is checked in qemu-bench only, not yet on a camera.

Not tested on hardware: sound output, the IPU, LDC, HDR, other sensors, and
suspend and resume.
