# Ifado (SSC373, SSC375)

`CHIPARCH=ifado`. SigmaStar's SDK name for the family is Ifado, in file names
also `i6dc`. Kernel: Linux 5.10.117, OpenIPC/linux branch `sigmastar-ifado`.

| SoC | Board | Memory | Tested with |
|-----|-------|--------|-------------|
| SSC373 | `ssc032a`, QFN68 | 64 MB DDR2 | SC2337P sensor |
| SSC375 | `ssc032b`, QFN88 | 64 MB DDR2 or 128 MB DDR3 | SC4336P sensor |

Most tests ran in QEMU. What has run on a camera is listed at the end of the tests.

## What is built

| Module | What it is |
|--------|------------|
| `mi.ko` | the whole media driver: system and memory, sensor framework, CSI, VIF, ISP, scaler, regions, H.264/H.265/JPEG encoder, audio in and out, image engine (IVE), command queue |
| `mi_ipu.ko` | neural network unit; load it after `mi.ko`, only when needed |
| `mi_debug.ko` | optional: fills the status files in `/proc/mi_modules` |

All of it is source, in `kernel/ifado/`; no SigmaStar object is linked. Data
from SigmaStar's module is listed [below](#sigmastars-data).

| Directory | What it is |
|-----------|------------|
| `impl/` | the MI modules, each with its hardware layer in `hal_common/` or `hal/` |
| `interface/` | the ioctl layer that the libraries call, and internal headers |
| `linux/` | module entry, platform drivers, interrupts, exports |

Drivers for single sensors are not part of `mi.ko`. They use its exports
`DRV_SENSOR_IF_*`, the ones SigmaStar's module has.

The public headers are in `include/ifado/`. They keep SigmaStar's names, values
and structure layouts.

## Where the source comes from

It is rebuilt from SigmaStar's binary, `sstar_mi.ko` from the firmware of an
SSC373 camera ("project_commit.b588d4f sdk_commit.10ed65c", 2025-05-09, gcc
9.1), checked against the module of an SSC375 camera. It is not SigmaStar's
source, and it is not an independent design: file names, function names, types
and behaviour are SigmaStar's.

That module has no debug information. File names, types and local variables come
from the debug information of SigmaStar's module for a sister chip, Iford, and
part of the code started from `kernel/infinity6c`. Where the chips differ, the
machine code of the Ifado module decided: this chip has for example one input
and three output ports for each channel, four command queue engines and 1110
entries in a tuning file.

`impl/common/cjson.c` is cJSON (MIT) and keeps its licence text.

## The interface is SigmaStar's

Devices, ioctls, structures, `/proc` names and exports are those of the vendor's
module, so SigmaStar's `libmi_*.so` work on it. Four exports are new for
programs that detect the sensor: `DRV_SENSOR_IF_SetSensorMCLK` and
`HalSnrSet{IoPad,Pdwn,Rst}`. `MI_DEVICE_RegisterOwner` is new for `mi_ipu.ko`.

Parameters that all parts of `mi.ko` share carry the name of the source file, as
in SigmaStar's module: `insmod mi.ko common_init.g_ModParamPath=/etc/modparam.json`.

## Tuning with SigmaStar's tool

`libmi_iqserver` talks to the tuning tool over the network, USB or a serial port.
The application chooses with `MI_IQSERVER_SetProtocol` before `MI_IQSERVER_Open`;
without a choice it is the network. With USB (UVC) the application owns the USB
gadget: it passes the tool's data on with `MI_IQSERVER_SetCmdData` and fetches the
answers with `MI_IQSERVER_GetBuf` and `MI_IQSERVER_PutBuf`.

The camera mode answer has two bytes: HDR on or off, and the number of exposures.
Command 12807 reads the HDR fusion type.

## Linux beside an RTOS

SigmaStar can run an RTOS with the drivers next to Linux. Such a driver cannot read
the memory of a Linux process, so the libraries `libmi_ipu`, `libmi_isp`,
`libmi_rgn`, `libmi_sensor`, `libmi_vif` and `libmi_venc` ask `mi.ko` once where
it runs and then pass data through a physical buffer. `MI_IPU_CancelInvoke`
returns an error there. `libmi_isp` also leaves exposure, white balance and focus
to the driver then, with commands that our `mi.ko` does not have.

Our `mi.ko` runs on Linux alone and always says so. This part of the libraries is
only for a `mi.ko` that works with an RTOS, and it was tested only against a
simulated driver.

## Bugs fixed

SigmaStar's module has many bugs. [ifado-vendor-bugs.md](ifado-vendor-bugs.md)
lists what was found. 395 entries are fixed, five are open. Among the fixed
ones:

- wrong arguments from an application could write over kernel memory or stop
  the kernel
- `rmmod` shortly after a streaming process was killed stopped the kernel; the
  module now stays until the last user is gone
- a process that ended switched the sensor off under the one that had just
  started, and a process whose sensor delivered no frames could not end or be
  killed; both were seen on an SSC375A camera, the first fix
  was tested in QEMU only
- a program that stopped or destroyed an encoder channel while it still held a
  picture got no pictures from its next recordings
- a sensor that asks for a 12 MHz clock got 72 MHz
- a board without a sensor reset pin in its device tree had a data line of the
  second SD port switched instead
- the sensor clock of HDR sensors was not switched on

Open: the colour matrix calculation described in the
[README](../README.md#known-bugs), a detail of region alignment and one of the VIF
clock. These two need a camera to decide. The GPIO, I2C bus and I2C speed in
`sensor_v3.json` have no effect, as in SigmaStar's module; `mi.ko` prints a line
about it.

## Exposure and focus

`libispalgo` works out exposure, white balance and focus. SigmaStar's library for
this chip was not available as a file, so ours follows the one of Iford. The parts of
the exposure code that work out the HDR ratio are the same in a camera program for
Ifado that has the library linked in.

- **HDR ratio** (`MI_ISP_AE_SetHDRMLDynamicRatio`): how much longer the long
  exposure is than the short one, 16 times by default. In automatic mode it follows the picture. The
  older setting, API id 5137, now only describes the brightness range of the scene; it no
  longer sets the ratio.
- **Exposure table mode** (`MI_ISP_AE_SetExpoTableMode`): in automatic mode the table of
  the short exposure is made from the one of the long exposure and the ratio.
- **Fast mode** (`MI_ISP_AE_SetFastMode`): goes to the wanted exposure in one step, then waits
  until the sensor has applied it. Off by default. In Iford's library it is on.
- **Autofocus** is the newer algorithm of Iford: finer search steps, detection of flat
  scenes, focus on faces, a stored start position, offsets. The program that
  detects faces passes their position to the library. The camera program mentioned
  above has an older autofocus.

The settings of a third exposure (API ids 5153 to 5155) and `StabilizerEx` (5158) are
accepted and do nothing, as in Iford's library. Reading them gives zeros. The ratio
between the second and the third exposure (`MI_ISP_AE_SetHDRSMDynamicRatio`, 5148) is
stored and can be read back, but nothing uses it, there as here. Settings
that Iford's library refuses are refused here too: exposure for faces (5159 to 5161, 5173,
5174), scene detection (5220 to 5222, 6248 to 6250) and `CTWeight` (6149).

Checked in an emulator against Iford's library, with the same made-up statistics: the
exposure is the same with every new setting on and off, and so are the lens positions.
**Autofocus has not been tested with a real lens, and HDR not with a real sensor.**
One mistake is fixed: with focus on faces, Iford's library sets the
first focus window to an empty area. `libispalgo` for infinity6c is unchanged.

## SigmaStar's data

The source contains data taken from SigmaStar's module. Sizes are of the data in
the finished module.

**The encoder's program.** The H.264/H.265 encoder has a RISC-V processor of its
own, and it runs SigmaStar's program. The program is machine code. It is carried
as two arrays in
`impl/venc/hal_common/hal/ifado/venc/inc/hal_venc50_firmware.h`:
`g_riskBitCode` (20480 bytes) and `g_vencCtrlBitCode` (1888 bytes). This is not
source code of ours, and there is no source for it here. Without it the encoder
does not work.

**Tables.** The rest are numbers that the code reads:

| Part | About | What |
|------|-------|------|
| ISP | 29 KB | names, addresses and sizes of the 1110 tuning entries (11100 bytes), start values of the registers (8880), register lists, default filter curves |
| Encoder | 3.7 KB | bitrate control curves, level limits, quantiser and scaling tables (most of them from the H.264, H.265 and JPEG standards) |
| Regions | 2.9 KB | sine and arctangent |
| Sensor, CSI | 1.8 KB | logarithm, pad and clock lists |
| Scaler | 1 KB | filter coefficients |
| Other | 1.5 KB | audio gains, clock rates, formats, command queue events |

## Building

```sh
make -C kernel KDIR=<built 5.10.117 kernel> CHIPARCH=ifado \
     ARCH=arm CROSS_COMPILE=arm-openipc-linux-musleabihf-
make -C userspace CHIPARCH=ifado CROSS_COMPILE=arm-openipc-linux-musleabihf-
```

The kernel tree must have SigmaStar's `drivers/sstar`. `mi.ko` for `ssc032a` and
`ssc032b` is the same file.

`make -C userspace CHIPARCH=ifado … tests` builds small programs for streams,
regions, sound, IVE and IPU.

## mi_debug.ko

SigmaStar's module of this name fills the files below `/proc/mi_modules`.
`mi.ko` creates them and works without it. Ours has every file and command of
SigmaStar's: the state of all parts (buffers, channels, bindings, tasks), the
debug commands, and the hardware files in `debug_hal`.

`echo help > /proc/mi_modules/mi_isp/mi_isp0` prints the commands of a part to the
kernel log. A command is one line with up to 20 words. The numbers are checked:
a device, channel or port that does not exist is refused, and so is a path that is
too long. All files are read-only for users; root can write.

SigmaStar's own `mi_debug.ko` also works on our `mi.ko`. With SigmaStar's
`sstar_mi.ko`, reading `mi_vif/debug_hal/vif0/vif_info` before the VIF was opened
stops the kernel.

The output is the same as SigmaStar's, with these exceptions: values that
SigmaStar's module prints wrong
([list](ifado-vendor-bugs.md#debug-module)), kernel addresses, which are not
printed, and pixel formats, which have one name in all files.

## How it was checked

- **Exports and parameters:** every export and module parameter of the vendor's
  modules is there with the same type.
- **Functions:** each function was compared with the vendor's machine code when it
  was written, before any bug fix. Many are the same instructions. The others ran next
  to the vendor's code in an emulator with the same random inputs, comparing calls,
  register accesses, memory and the return value. This does not reach every
  branch of every function.
- **Streams in QEMU (`ssc373` with SC2337P, `ssc375` with SC4336P, kernel
  `sigmastar-ifado`):** 16 test runs on both machines and 15 on SSC373 with the
  camera's own kernel: up to three H.264, H.265, JPEG and raw streams, starting and
  stopping, regions, sound at 8 to 48 kHz, IVE, IPU, wrong arguments. The frame
  counts are the same as with SigmaStar's module, the stream sizes too, within
  0.01 %, and there are no new error messages. Only tests that change something
  while a stream runs, such as regions, differ by up to 2.3 %: the size depends on
  the picture in which the change arrives. SigmaStar's module shows the same steps
  when the change comes 10 ms earlier or later.
- **Encoder settings:** 12 more runs on both machines change bitrate control,
  quantiser, regions of interest, cropping, reference structure and JPEG tables while
  pictures go through. Every returned value and every stream is the same as with
  SigmaStar's module, except where a bug was fixed (JPEG at 30000/1001 pictures a
  second, new JPEG tables, one value of `GetRcParam`).
- **SigmaStar's `libmi_sys` and `libmi_ipu`** on our module: streams, sound,
  regions and IPU give the same results as ours.
- **`libmi_iqserver` over USB:** 60,000 random commands, also split, too short and too
  long, give the same answers as SigmaStar's library for Iford. No real USB port and no
  tuning tool was used.
- **Unloading:** load, stream, unload five times; `kill -9` of a streaming process
  with `rmmod` right after it; an encoder that never finishes. The module refuses
  with "busy" or unloads, nothing is left in `/dev` and `/proc`, and the next load
  works.
- **Status files:** two readers go through every file below `/proc/mi_modules` while
  streams start, stop and are killed, on a kernel that checks its memory.
- **A late picture:** a test build held a picture back after the VIF port was
  switched off. The call returns "busy", can be repeated, and the port, the stream,
  `kill -9` and `rmmod` work afterwards.
- **Memory:** the three modules and the sensor driver need about 2.4 MB, 0.1 MB
  more than SigmaStar's (the picture memory is separate). Six rounds of loading,
  streaming and unloading leave nothing behind: this was counted for memory, locks,
  clocks and mappings.

- **On a camera with an SSC375A** (SC431HAI sensor, kernel `sigmastar-ifado`): H.265
  and H.264 at 2560x1440 together with a second, smaller H.264 stream. With the
  sensor stopped over I2C during a stream, the process can be killed and the next
  stream is complete.
- **On a camera with an SSC373** (CV2003 sensor, 1920x1080 at 30 fps): H.264, H.265
  and JPEG, three streams at once, and H.265 through a hardware ring. Every frame
  arrives, and stopping the encoder behind the ring does not wait for a timeout.

QEMU does not show picture quality, real exposure, sound or real timing. Sound,
regions, IVE and IPU have not run on a camera. Not tested at all: sensors with
several exposures (HDR), 14-bit and parallel sensors, real neural networks, suspend
and resume, and picture output of the second ISP port.
