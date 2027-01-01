# mhal: encoders (infinity2m)

The encoder part of `open_mhal.ko` (`MHAL_JPE_*`, `MHAL_MFE_*`, `MHAL_MHE_*`,
below `mi_venc`) is built from `kernel/infinity2m/mhal/venc`. It does what the
venc directory of the 2020-03 NVR SDK's `mhal.ko` does.

**The chip has one encoder: JPEG** (jpe, up to 2688 pixels wide and 2688x2688
pixels in all). The H.264 (mfe) and H.265 (mhe) files are there because
`mi_venc` calls them: each of their 16 functions prints "not support" and
returns `E_MHAL_ERR_NOT_SUPPORT`. There is no register access for them, and the
device tree match of the driver names only `sstar,cedric-jpe`.

- `mhal_jpe.c`: the MHAL calls, checks of the settings, statistics
- `drv_jpe_*.c`: device, instances, clocks, `/proc/jpe`, `/sys/jpeg/jpe_clock`
- `hal_jpe_ops.c`: settings of a picture, quality control at a constant bit rate
- `jpegenc_marker.c`: the JPEG header
- `hal_jpe_ios.c`: the registers and the interrupt
- `venc_drv_neon.c`: `MHAL_NEON_VENC_ACCMAP`, sum of a QP map

## How it was checked

- Before the bugs below were fixed: compiled with SigmaStar's compiler (GCC
  8.2.1) and options, 140 of the 150
  functions give the same machine code as the SDK's module. The other ten differ
  in registers or the order of operands and blocks: `fPow64`, `fPow64_int`,
  `JpeCtxAcquire`, `MHAL_JPE_SetParam`, `MHAL_JPE_EncodeOneFrame`,
  `JpeProcShowCtxInfo`, `JpeProcShowHisEncParam`, `JpegFitBitWithQFactor`,
  `_EncBuff`, `_EncFire`. They gave the same results, memory and register
  accesses in a CPU emulator with random inputs, `MHAL_JPE_SetParam` once for
  each setting. The part of `JpeProcShowHisEncParam` that prints a history was
  not reached there and rests on reading.
- The tables and initial values have the same content; the 50 exports and the
  parameter `clk_gating` are the same.
- In QEMU the JPEG test (several sizes, formats and qualities) gives the same
  pictures and register values with both modules, with this source built by the
  release compiler and by GCC 8.2.1.
- The driver's two initcalls are left out: in the SDK's module nothing runs
  them, `camdriver_init` calls `drv_venc_init` itself.
- With the fixes, the other functions still give the same machine code, and the
  tests in QEMU the same results.

## Bugs of the original

Worth fixing:

- `hal_jpe_ios.c`, `_IsrFunc`: with partial notification, whether another piece
  still fits is asked by comparing the end address of the buffer with an offset
  in it. The answer is always yes, and a picture larger than its buffer is
  written on behind it. Reached with `E_MHAL_VENC_PARTIAL_NOTIFY` and a small
  buffer. **Fixed**: the encoder stops at the end of the buffer and the picture
  ends as "buffer full".
- `drv_jpe_dev.c`, `JpeDevLockAndFire`: takes the encoder's semaphore and, when
  the start fails (quantisation table not accepted), returns without giving it
  back or switching the clock off. The next picture of any channel waits
  forever. **Fixed**.
- `mhal_jpe.c`, `MHAL_JPE_EncodeOneFrame`: refused settings and a failed start
  are printed, then success is returned; the caller waits for an interrupt that
  does not come. **Fixed**: an error is returned and nothing is started after
  refused settings.
- `mhal_jpe.c`, `MHAL_JPE_EncodeFrameDone`: a failed picture (buffer full) is
  returned as success with size 0. **Fixed**: `E_MHAL_ERR_BUF_FULL` or
  `E_MHAL_ERR_ILLEGAL_PARAM`.
- `hal_jpe_ops.c`, `_EncBuff`: the frame rate is a whole number, numerator
  divided by denominator. Below one picture a second it is 0, and the bit rate
  is divided by it. A denominator of 0 is not refused either.
  The processor's division gives 0 here, so the result was the lowest quality.
  **Fixed** below one picture a second; from one on nothing changes.
- `jpegenc_marker.c`, `drv_jpegenc_encoder_HwJpegMarkerInit`: when the output
  buffer is smaller than the header it returns without resetting the place in
  the 1 KB header memory. The next header does not fit any more,
  `drv_jpegenc_marker_create_app_n` returns a null pointer, and it is written
  through. **Fixed**.
- `drv_jpe_module.c`, `jpe_probe` and `jpe_remove`: `JpeDevClkDeinit` is called
  with the device `MHAL_JPE_DestroyDevice` has just freed; `jpe_remove` also
  reads the character device's number from the freed device. Reached when the
  probe fails or the module is unloaded. **Fixed**, shown by reading only: the
  freed memory still held the old values when the driver was unbound in QEMU.
- `hal_jpe_ios.c`, `_EncCancel`: except with the IMI ring it does nothing, so a
  picture that is given up after a timeout runs on, writes to memory that is
  given back, and its interrupt comes later. `_IsrFunc` takes every interrupt
  as the running picture's and adds to its size. **Fixed**: cancelling masks the
  interrupt, resets the encoder as `_EncFire` does and clears it; the same when
  a picture is given up without a cancel, before its clock may go off, and when
  the device is closed (`JpeDevQuiet`). An interrupt outside of a picture, from
  its real start to its end, is cleared and nothing else.

  The register writes of a normal picture are the same as before: 14130 writes
  of the JPEG test in the same order with the same values, and two more at the
  close (clear, mask).

Seen only in the emulator, or not known:

- `_EncFire` writes start, reset, start. With the emulator's default JPEG model
  the first start survives the reset: a second picture runs with registers that
  are half new, and its interrupt comes too early or too late. That gave the
  kernel panics in `mi_venc`. With a model in which the reset ends the picture
  (`reset-drops=on`) they do not happen with the old driver either. What the
  chip does is not known, so the order of the writes was left alone.
- Interrupts before the second start are recognised. One of an older picture
  that is raised after it cannot be told from the new picture's; only the reset
  in between prevents it.
- The model keeps its registers and its interrupt with the clock off. A late
  interrupt with the clock off is cleared by a register write that the chip may
  not take; the new stop before the clock goes off is there to prevent the case.

Harmless in practice, kept unless marked:

- `drv_jpe_module.c`, `jpe_probe`: missing registers or clocks end in the error
  path with the return value of the step before, 0: the driver counts as
  bound. **Fixed** with the above.
- `drv_jpe_clk.c`, `JpeDevClkOn`: clock 0 is enabled twice and disabled once, so
  it never goes off.
- `mhal_jpe.c`, `MHAL_JPE_EncodeOneFrame`, `MHAL_JPE_EncodeFrameDone`,
  `MHAL_JPE_EncodeCancel`: the instance is used before it is compared with
  null, and again after that. The same in `JpeDevLockAndFire` and
  `_JpeCtxRelease` with the settings object.
- `hal_jpe_ops.c`, `JpeOpsAcquire`: no check of the header memory's allocation.
  **Fixed**.
- `hal_jpe_ios.c`, `_HalJpeSetQTable`: a table entry that still reads back wrong
  after ten tries is accepted.
- `drv_jpe_sys.c`, `jpe_clock_get`: uses the device before it asks whether there
  is one. `jpe_clock_set` and `JpeDevClkRate` do not check for a missing parent
  clock.
- `mhal_jpe.c`, `MHAL_JPE_SetParam`: the text for a refused crop size prints the
  old size. `jpegenc_marker.c` passes the function name to texts that have no
  place for it, so the printed sizes are wrong. `MHAL_MFE_EncodeCancel` prints
  another function's name.

## Newer SigmaStar versions

The JPEG part was compared with the SDK of December 2020 and with SigmaStar's `mhal.ko` of 2022.

- **Taken, 2020-12:** the parameter number for `MI_VENC_SetSmartDetInfo` (0x8003001b). The JPEG encoder
  accepts it without effect, as there.
- **Not taken, 2020-12:** two more rate control values, which move the numbers behind them. They are for
  H.264 and H.265 and are only used between `mhal` and `mi_venc`.
- **Not taken, 2022:** nothing there is newer. It lacks `E_MHAL_VENC_EXTRA_CAPABILITY`, copies names without
  a length, and one added log text prints arguments that were not passed.
