# mi_gfx (infinity2m)

`open_mi_gfx.ko`, the 2D engine module (fill, copy, blending, colour keys,
mirror, rotation, scaling), is built from `kernel/infinity2m/mi_gfx`. It does
what the module of the 2020-03 NVR SDK does: the same ioctls, exports,
parameters and `/proc/mi_modules/mi_gfx` file. The GE driver below it
(`MApi_GFX_*`) is in `open_mhal.ko`.

## How it was checked

- Before the bugs below were fixed: compiled with SigmaStar's compiler (GCC
  8.2.1) and options, all 39 functions
  give the same machine code as the SDK's module; the ioctl table, the device
  descriptor and the other 17 data objects have the same content.
- Exports (8), imports and parameters (3) are the same sets.
- In QEMU, with the release compiler, 295 results of fills, copies between ten
  formats, all blend factors, colour keys, mirror, rotation and scaling (return
  value and checksum of source and destination) are the same with both modules.
  So are the values written to each register of the engine (bank 0x1409), apart
  from the number of interrupt clears, which also varies between two runs of the
  SDK's module.
- With the fixes, the other functions still give the same machine code, and the
  tests in QEMU the same results.

## Bugs of the original

Worth fixing:

- `mi_gfx_impl.c`, `MI_GFX_IMPL_WaitAllDone`: waits 20 ms at most and returns
  success whether the engine has finished or not. Reached with a large or
  scaled copy, or a long queue: the caller reads or overwrites the buffer while
  the engine still works on it. **Fixed**: it waits until the work is
  done. `MI_ERR_GFX_DEV_BUSY` means that the engine hangs: no operation has ended
  for 500 ms. The largest one takes about 80 ms, by the clock.
- `mi_gfx_impl.c`, `MI_GFX_IMPL_Close`: the command queue buffer is freed while
  the engine still uses it (the queue is not switched off). One `MI_GFX_Close`
  more than `MI_GFX_Open` is enough, from any process: the count is shared.
  **Fixed**: the interrupt and the queue are switched off first, after the engine
  has become idle.
- `mi_gfx_impl.c`, `MI_GFX_IMPL_QuickFill`, `MI_GFX_IMPL_BitBlit`: rectangles
  are not compared with the surface, and physical addresses are taken as given:
  a wrong rectangle draws over other memory. **Fixed** for the destination: the
  clip window ends with the surface, nothing is refused. Kept: copies turned by
  90, 180 or 270 degrees, because it is not known where the hardware cuts them,
  and source rectangles and addresses, because the module does not know the size
  of the memory behind an address.
- Module exit: the interrupt, the command queue, the mi_sys device and the
  functions given to mi_sys stayed behind. Loading the module again, or reading
  `/proc/interrupts`, stopped the kernel. **Fixed**: all is given back, however
  often the module is still open.
- `mi_gfx_impl.c`, `MI_Moduledev_RegisterDev`: when mi_sys had no memory for the
  device, the proc command was given to a device that did not exist: `BUG`.
  **Fixed**: the module works without its proc entry until it is loaded again.

Harmless in practice, kept unless marked:

- `MI_GFX_IMPL_Close`: the count is lowered before the "not initialized" check
  and wraps to 255 at zero; the mi_sys device is not unregistered, a later
  `MI_GFX_Open` registers it a second time. **Fixed**.
- `MI_GFX_IMPL_QuickFill`: the clip window ends at width and height, not one
  before. **Fixed**.
- `MI_GFX_IMPL_BitBlit`: without a clip rectangle the clip window is the larger
  of source and destination, so it does not protect a smaller destination.
  **Fixed**, see above.
- `_MI_GFX_SetBitBlitOption`: `u32GlobalDstConstColor` is never used; with both
  blend factors at `MAX` the settings of the previous operation stay.
- `MI_GFX_IMPL_Open`: goes on without a command queue buffer, and a failed
  `request_irq` leaves the module waiting for an interrupt that never comes.
