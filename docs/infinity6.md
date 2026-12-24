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
when the thread wakes. Unloading the modules built here has not been tested.

Sensor drivers, `config_tool` and the sensor tuning files are not part of this
repository.

## The libraries and the modules

The fixed modules work with SigmaStar's libraries. One fixed library call needs
the fixed module: `MI_VPE_Free_IspDataBuf` now sends the whole buffer address,
and with SigmaStar's `mi_vpe.ko` that leads into a use after free in the driver.
Use `libmi_vpe.so` from here only with `mi_vpe.ko` from here.

## Headers

`include/infinity6/` is SigmaStar's SDK header set, keeping SigmaStar's notices,
with the per-chip ISP headers for Macaron. The copy it comes from is not an
official release, and it is from a later SDK (`mi_sys` 2.18, 2021) than the
binaries (2020), so it was corrected:

- **Types whose size or layout differs.** Each has a comment starting
  "infinity6:" that says what the change rests on. They are the SYS frame data,
  the sensor pad and plane information, the audio frame, the AI VQE
  configuration, the encoder pack information and rate control parameters, the
  VPE channel attributes, and in the ISP the CUS3A, AWB, LSC and WDR types. Where
  only the size is known, the comment says which members were taken to be
  missing.
- **Types whose layout is not known.** `MI_ISP_IQ_DEFOG_TYPE_t`,
  `FPN`, `PFC`, `EFFECT` and `NR3D_P1` have the size the library passes, with
  `bEnable` and reserved words. The SDK headers declare only the enable flag, so
  a call would have overrun the caller's variable. `mhal` stores and returns
  `DEFOG`, `FPN`, `PFC` and `NR3D_P1` and uses nothing in them past `bEnable`.
- **Field layouts of the other corrected ISP types** agree with the offsets
  `mhal` reads and writes. The names come from SigmaStar's headers.
- **Prototypes** of functions that the infinity6 libraries do not export are
  removed.
- Missing `#include` lines are added, so that each header compiles on its own.

Checked: every header compiles alone as C and as C++; member offsets and enum
values agree with the types the libraries are built from, apart from two sets
in `libmi_iqserver`: the AWB hardware statistics, which leave out the two block
counts as its network reply does, and the encoder pack types, the larger SDK
ones, which is harmless as it asks for one pack and reads only its address and
length. Every ISP size agrees with the one `libmi_isp` sends.
Types that neither a library nor a module sizes are as SigmaStar wrote them, and
`mi_shadow.h` was not checked against `mi_shadow`. The headers have not been
used by an application on a camera.

The libraries export 33 functions the SDK headers never declared:
`MI_AI_Init`/`DeInit`, `MI_AO_Init`/`DeInit`/`GetAoStartPts`/`LseekAoData`/`ReadAoData`,
16 of `MI_IQSERVER_*`, `MI_ISP_API_{CRC32,DUMP_PARAM,EXCUTE_CMD}`,
`MI_ISP_IQ_{Get,Set}{Effect,EnSysMcnrMemory,FastMode}` and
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
