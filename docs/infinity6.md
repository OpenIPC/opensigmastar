# Infinity6 (SSC323, SSC325 and the rest of the family)

`CHIPARCH=infinity6`. SigmaStar's name for the family is Macaron.
Kernel: OpenIPC/linux [`sigmastar-infinity6`](https://github.com/OpenIPC/linux/tree/sigmastar-infinity6)
(4.9.84) with `infinity6-ssc009a.config`.

## What is built

| Part | Source | What it is |
|------|--------|------------|
| `mhal.ko` | `kernel/infinity6/mhal.c` | the hardware layer |
| `mi_common.ko`, `mi_sys.ko`, `mi_sensor.ko`, `mi_vif.ko`, `mi_vpe.ko`, `mi_divp.ko`, `mi_venc.ko`, `mi_rgn.ko`, `mi_shadow.ko`, `mi_ai.ko`, `mi_ao.ko` | `kernel/infinity6/<module>.c` | the MI modules |
| `libmi_{ai,ao,divp,iqserver,isp,rgn,sensor,sys,venc,vif,vpe}.so` | `userspace/infinity6/` | the user-space libraries applications link |
| `mi_*.h` | `include/infinity6/` | the public headers |

The modules and libraries are rebuilt from SigmaStar's binaries, those OpenIPC
firmware ships in `sigmastar-osdrv-infinity6`, so that they can be fixed. They
are drop-ins: the same names, exports and ioctls. Each module is one C file.
The code is reconstructed, not SigmaStar's source: struct and field names are
inferred from use, many structures are reached by offset, and "stock" in a
comment means SigmaStar's binary.

SigmaStar's bugs found on the way are listed in
[infinity6-vendor-bugs.md](infinity6-vendor-bugs.md), with what became of each.

## Build

The modules, against a built kernel tree:

```sh
make -C kernel KDIR=<kernel> CHIPARCH=infinity6 \
     ARCH=arm CROSS_COMPILE=arm-openipc-linux-musleabihf-
```

The `CFLAGS_*` options in `kernel/infinity6.kbuild` are needed: without them
gcc drops calls and reorders data that the code depends on.

The libraries, with the toolchain alone (GCC 12 or newer), into `userspace/out/`:

```sh
make -C userspace CHIPARCH=infinity6 CROSS_COMPILE=arm-openipc-linux-musleabihf-
```

Both were built with GCC 13.3.

## Loading

The order is that of OpenIPC firmware's `load_sigmastar`:

```sh
insmod mhal.ko
insmod mi_common.ko
insmod mi_sys.ko logBufSize=256 default_config_path=/usr/bin
for m in mi_rgn mi_ai mi_ao mi_sensor mi_shadow mi_divp mi_vif mi_vpe mi_venc; do
	insmod $m.ko
done
```

and then the sensor driver. `mi_sys` runs `config_tool` from
`default_config_path` while it loads; firmware builds it in
`sigmastar-osdrv-infinity6`.

Load them on a boot where none of SigmaStar's modules was loaded. SigmaStar's
`mi_sys` leaves a thread running when it is removed, and the kernel crashes
when the thread wakes. The modules built here can be removed, in the reverse
order of loading, and loaded again. `mhal` may also stay loaded while the MI
modules are reloaded. Stop whatever uses the pipeline first.

SigmaStar's sensor drivers, and those in `OpenIPC/sensors`, do not give their
registration back when they are removed. The `mhal` built here drops it, so a
sensor driver can be reloaded.

Sensor drivers, `config_tool` and the sensor tuning files are not part of this
repository.

## The libraries and the modules

The fixed modules work with SigmaStar's libraries. One fixed library call needs
the fixed module: `MI_VPE_Free_IspDataBuf` now sends the whole buffer address,
and with SigmaStar's `mi_vpe.ko` that leads into a use after free in the driver.
Use `libmi_vpe.so` from here only with `mi_vpe.ko` from here.

## Headers

`include/infinity6/` is SigmaStar's SDK header set, keeping SigmaStar's notices,
with the per-chip ISP headers for Macaron. Most of it comes from a later SDK
(`mi_sys` 2.18, 2021) than the binaries (2020), so it was corrected, and then
compared with the headers and the debug information of the SDK the binaries were
built from, `develop_i6_ipc_Macaron-ALPHA023-0531`, whose modules and libraries
have the same code as the ones OpenIPC ships:

- **Types, enum values and limits** are those of that SDK. A comment starting
  "infinity6:" marks a struct that is shorter than in the later SDK.
- **One type differs on purpose.** `MI_ISP_AWB_HW_STATISTICS_TYPE_t` has 34568
  bytes, with the two block counts, because `mhal` writes them. The SDK's type
  leaves them out, and the call overruns it by 8 bytes.
- **Prototypes** of functions that the infinity6 libraries do not export are
  removed.
- Missing `#include` lines are added, so that each header compiles on its own.

Every header compiles alone as C and as C++. In `libmi_iqserver`'s own headers
the AWB hardware statistics leave out the two block counts, as its network reply
does, and the encoder pack types are the larger ones of the later SDK, which is
harmless as it asks for one pack and reads only its address and length. The
headers in `userspace/infinity6` have some enum values of the later SDK, which
the code does not use.

The libraries export 27 functions that have no prototype here:
`MI_AI_Init`/`DeInit`, `MI_AO_Init`/`DeInit`/`GetAoStartPts`/`LseekAoData`/`ReadAoData`,
16 of `MI_IQSERVER_*`, `MI_ISP_API_{CRC32,DUMP_PARAM,EXCUTE_CMD}` and
`MI_SYS_GetChnOutputPortDepth`.

## What was tested

On an SSC323 camera with a GC2053 sensor, all twelve modules ran with
SigmaStar's libraries and with the libraries built here: video, JPEG snapshots
and audio capture over repeated restarts of the pipeline, and invalid ioctl
input, without a kernel oops. SSC325 and the other parts of the family have not
been tried, and most of the fixed failure paths were never reached. DIVP,
regions, shadow and several library calls are not used by that setup.

`libmi_isp` and `libmi_iqserver` were changed after that run (ISP parameter
types and the AWB statistics calls).

In QEMU (SSC325 with an IMX307), a test program built with `include/infinity6`
ran on SigmaStar's modules and libraries, on the modules built here with
SigmaStar's libraries, and on both built here. H.264, H.265 and JPEG streams
encoded from the same frames are identical in all three, except H.264 at a
constant bitrate. QEMU does not count the QPs of a picture, and SigmaStar's
`lambda_rc_enc_done` then divides by zero and lowers the QP of frames that are
already too large. With that one fix taken out, this stream is identical too.
The pipeline from the sensor through VIF and VPE to H.264, H.265 and JPEG, audio
output, the ISP calls, killing the program while it encodes, and removing and
loading the nine upper modules again ran without a kernel oops. QEMU does not
show picture quality.
