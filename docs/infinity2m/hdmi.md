# infinity2m: HDMI

| Folder | Result | Content |
|---|---|---|
| `kernel/hdmitx` | `open_hdmitx.ko` | the transmitter driver: PHY, PLL, timing generator, InfoFrames, EDID, HDCP, hot plug task. Exports `MhalHdmitx*` |
| `kernel/hdmi` | `open_hdmi.ko` | switches the output on from `/sys/kernel/open_hdmi`, through `MhalHdmitx*` |
| `kernel/infinity2m/mi_hdmi` | `open_mi_hdmi.ko` | `/dev/mi_hdmi` with SigmaStar's `MI_HDMI_*` calls, through `MhalHdmitx*` |
| `userspace/infinity2m/libmi_hdmi` | `libmi_hdmi.so`, `.a` | the library of `mi_hdmi`: calls, hot plug thread, EDID parser |

`open_mi_hdmi.ko` and `libmi_hdmi` are optional. Nothing loads or needs them;
they are for programs written for SigmaStar's SDK. Without them everything
works as before.

## What runs

There is one HDMI driver. The HDMI part of `mhal.ko` in SigmaStar's modules of
2022/2023 is a later state of the source in `kernel/hdmitx`; there is no second,
older driver beside it.

- `mi_hdmi` has no register access. It calls eleven `MhalHdmitx*` functions.
- `mi_disp` calls only `MHAL_DISP_DeviceSetHdmiParam` (colour matrix in front of
  the output), which belongs to the display part of `mhal`. `mi_panel`, `mi_ao`
  and `fbdev` call nothing of HDMI.
- The path of the clock and of the sound to the transmitter is set by the
  display and audio parts of `mhal`.

## Using both modules

Both may be loaded. They share one instance of the transmitter, and the last one
to let go of it switches it off. Use one of them at a time: each sets the output
without asking the other, so the last call counts, and `mi_hdmi` does not
notice what `open_hdmi` has changed (and the other way round).
A program that ends without `MI_HDMI_Stop` switches the output off, also one
that `open_hdmi` had switched on.

## open_mi_hdmi

The device node is `/dev/mi_hdmi`, made like those of the other `mi_*` modules.
All 14 ioctls, structures and error codes are SigmaStar's. The drive current
call takes the 12 bytes of the header here and the 16 bytes of SigmaStar's
newer one, which adds the power-down bits of the termination and of two LDOs.

`/proc/mi_modules/mi_hdmi/mi_hdmi0`: read it for the state, `echo help` into it
for the commands. They work only while a program has the device open.

What to know:

- The monitor decides between HDMI and DVI, and the colour: YCbCr 4:4:4 if the
  monitor has YCbCr, 4:2:0 if it has only that, else RGB; DVI is always RGB. The
  colour of `MI_HDMI_SetAttr` counts only without an EDID.
- The interlaced timings give the progressive one of the same size and rate.
- `MI_HDMI_Start` after `MI_HDMI_Start` is an error, `Stop` after `Stop` is not.

## Newer SigmaStar versions

Compared: SigmaStar's SDK of December 2020 (headers only) and SigmaStar's
modules of 2022/2023, `mi_hdmi.ko`, the HDMI part of `mhal.ko` and the library.
The public headers did not change.

Taken into `kernel/hdmitx`:

| What | Why |
|---|---|
| DDC pins are inputs while no monitor is connected | they fed an unpowered monitor |
| TMDS output stays on when hot plug detect drops | a monitor in standby may watch the cable for a signal |
| empty EDID data blocks are skipped | the parser lost its place |
| 2560x1440 at 30 Hz | new timing, appended |
| three power-down fields of the drive current | new fields, appended |
| `forcecfg` in sysfs: `echo '1 dvi'`, `echo '0 hdmi'` | for a monitor with a wrong EDID |
| colorimetry of 1600x1200 | the table was one entry short |

`open_mi_hdmi.ko` is new here, built after `mi_hdmi.ko` of 2022. The library was
there for other SigmaStar chips; the newer one has the same tables, ioctls and
messages.

Not taken:

| What | Why |
|---|---|
| 64-bit register addresses | compiler detail of their tree; the chip has 32 |
| `hdmitxtest` in sysfs | factory test of the eye pattern; it leaves the output in a test mode |
| limit of 32 bytes on EDID block copies | a block has at most 31; the overflows were elsewhere, see below |
| no check of the clock's parent, of sysfs arguments, of unknown output modes | ours checks |
| VSI InfoFrame length | had it already |

The same as before: PHY and PLL tables, drive current defaults, scrambling,
deep colour, audio N and CTS, HDCP. An old slip is in both: the pixel clock of
4096x2160 at 60 Hz reads 94 MHz in one table; the transmitter does not do that
timing.

Everything looks like SigmaStar's work; nothing in it points to a maker of a
recorder.

`kernel/hdmitx` contains a key table for HDCP since it was published by
SigmaStar, and the newer `mhal.ko` contains the same one. Nothing about it was
changed.

## How it was checked

- **Machine code**, SigmaStar's compiler (GCC 8.2.1):
  - `hdmitx`, built with 64-bit register addresses as SigmaStar's is: 599 of
    674 functions are the same but for source line numbers in messages, and all
    data tables are. The others are the fixes and checks listed here, the clock
    and sysfs checks, GPIO function names and compiler noise.
  - `mi_hdmi`, before the bugs were fixed: 23 of 48 functions are identical.
    The other 25 differ in how structures are copied, in how the helpers get the
    device and in the path of the source file in messages; they have the same
    calls, messages and constants, apart from helpers that are inlined on one
    side. The next point covers them.
  - `libmi_hdmi`: timing tables, ioctl numbers, structure sizes, messages and
    their line numbers are the same.
- **QEMU**: the transmitter is plain register storage there, so what counts is
  the list of register writes. Hot plug detect and EDID do not work in it.
  - SigmaStar's own `mhal.ko` and `mi_hdmi.ko` of 2022, and ours, in the same
    machine: all 22 timings of the driver, as HDMI in RGB 24 bit, YCbCr 4:4:4
    30 bit, 4:2:2 36 bit and 4:2:0, with 32, 44.1, 48 and 192 kHz and all three
    InfoFrames, and as DVI. Every value written to every register is the same.
    The driver before this work differed in 2560x1440 and in the power-down bits.
  - `mi_hdmi.ko` of SigmaStar and ours before the fixes: the 18 timings it
    offers and all error paths, the same registers.
  - The same pair with every `/proc` command, also with wrong arguments: the
    same texts and registers.
  - `open_hdmi` with the driver before and after: every output, every audio
    rate and off, no register differs.
  - Both modules together: outputs set in turn, programs ended without `Stop`,
    `/proc` read while programs come and go, loaded and unloaded twice.
- **On the host**: `mi_hdmi_impl.c` against a model of the driver with different
  monitors (none, DVI, HDMI with and without YCbCr, 4:2:0 only), once as
  SigmaStar has it and once fixed; the library's and the driver's EDID parsers
  with right, short and random EDIDs under an address checker.

**Only a monitor can prove**: a picture and sound in any mode; that the DDC pins
still read an EDID after they were inputs; that a monitor wakes up with TMDS
left on; 2560x1440 at 30 Hz; the effect of the power-down bits; RGB and YCbCr
with the right colours; forced DVI; HDCP. None of this was tried on a recorder.

## Bugs of SigmaStar's code

### Fixed in `kernel/hdmitx`

| Problem | Effect |
|---|---|
| unknown output mode returned with the mutex and the semaphore held | the next caller hangs |
| more than 32 short video descriptors; block offset or length past the 128 bytes; short 3D block | writes and reads outside the EDID buffers, from data of the monitor |
| state after a failed HDCP authentication, state after receiver bypass, 3D flags of the previous monitor | wrong output state |
| no `i2c_scl_gpio` in the device tree cleared the SDA pin | no DDC |
| a second instance set the running output up anew, the first one to go switched it off | now one shared instance |
| an instance whose set-up failed stayed in use | after two, none left |
| InfoFrame with an unknown timing or sample rate: used as a table index | kernel crash, seen in QEMU through `mi_hdmi` |

### Fixed in `mi_hdmi`

| Problem | Effect |
|---|---|
| output mode stored only if it differed from what the monitor wants | once DVI, always DVI: no sound on an HDMI monitor plugged in later; HDMI with HDCP never taken |
| no readable EDID means DVI | no sound when the monitor is switched on after the recorder |
| YCbCr support read from a byte of the EDID that is always 0xff; DVI not kept at RGB; 4K at 30 Hz always YCbCr | wrong colours on monitors with RGB only |
| a timing that the transmitter does not have is accepted | `Start` says success, no picture |
| a read of the `/proc` file sets the attributes | changes the output mode of the next start |
| `/proc` runs beside the ioctls | race with `Stop` and with the end of the program; now one lock, and "busy" if it is taken |
| `ForceGetEdid`, `GetInfoFrame` | 256 and up to 28 bytes of kernel stack to the program; length 256 for an EDID of 128; type of the frame not set |
| no instance of the driver left | success, then calls without one |
| `/proc`: `setInfoFrame spd` | never worked: too few arguments allowed, description ignored, last character of the name refused |
| `/proc`: `setHdmiMode` | an unknown word and a stopped output were ignored |

### Fixed in `libmi_hdmi`

| Problem | Effect |
|---|---|
| second vendor block of an HDMI 2.0 monitor | `bSupportHdmi` false |
| extension without data blocks, or not CEA-861 | `MI_HDMI_GetSinkInfo` fails |
| data blocks too short or past their area | wrong data |
| 1366x768 not in the list of timings | never reported |
| `DeInit` and `Init` within half a second | one hot plug thread more, each event reported again |
| unset first state, NULL pointers, monitor name without an end, support call repeated with an old timing | wrong event, crash, wrong text, useless calls |

Bugs of the library that other chips' copy had fixed before are fixed here too
(see `docs/mercury6-vendor-bugs.md`).

### Kept

| Problem | Kept, because |
|---|---|
| `MHal_HDMITx_InitSeq`: `(read(0x38) && 0x00FF) == 0` writes the default 0x1A only if the whole register is 0, not if its low byte is | see below |
| the colour the program asks for is not used if the monitor has YCbCr | SigmaStar's rule; programs may count on it |
| interlaced timings give progressive ones, without a word | programs may count on it |
| `MI_HDMI_ForceGetEdid` reports each failure as `MI_ERR_HDMI_EDID_DATA_ERR` | error codes stay |

**Register 0x38 of bank 0x1126.** The driver sets three registers of the analog
part at start if they are 0: 0x19 and 0x1A, which a comment calls trim values
from the fuses, and the low byte of 0x38. SigmaStar's newer driver compares the
whole register with 0 in machine code, as ours does, and the driver of mercury6
too; the SDKs of 2020 have no HDMI driver. The boot loader of the boot release
runs the same lines when it shows a logo on HDMI. No source names the bits; by
its place beside the trim values it is probably one, not the drive current,
which is elsewhere. The two readings differ only if the high byte is not 0 and
the low byte is. Nothing here tells what the register holds after reset: the
emulator starts it at 0, where both give 0x1A. To find out, read 0x1F224CE0 on a
board before `open_hdmitx.ko` starts the output, without a boot logo. Until then
the line stays as SigmaStar has it.
