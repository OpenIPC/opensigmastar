# Infinity2m: mi_vdisp from source

`open_mi_vdisp.ko` and `libmi_vdisp` put up to 16 pictures, and up to 4 pictures over them, into one picture: a
"virtual display" that a program or another module takes as the output of one channel. The decoder or the scaler writes
straight into its part of the output picture, so the 16 parts are not copied. A part whose input is late is filled from
the picture before, one without an input with the background colour.

SigmaStar's SDKs of 2020-03 and 2020-12 for infinity2m have no `mi_vdisp`; it first comes with SigmaStar's modules of
2022. There is no library for it among them, so `libmi_vdisp` was made from the calls and the command table of that
module. The interface is `include/infinity2m/mi_vdisp.h`.

The module is optional. A system that does not load it behaves as before, and no other module has changed for it.

## Use

Load it after `mi_sys`. Its device is `/dev/mi_vdisp`: the major number of "mi" in `/proc/devices`, and as the minor the
number of MI modules that were loaded before it.

1. `MI_VDISP_Init`, `MI_VDISP_OpenDevice(0)` (devices 0 to 3).
2. `MI_VDISP_SetOutputPortAttr`: size, `YUV420SP` or `YUYV`, background colour, pictures a second.
3. For each input (0 to 15, over the others 16 to 19) `MI_VDISP_SetInputChannelAttr` with its place, then
   `MI_VDISP_EnableInputChannel`.
4. Bind the module in front to the input port (`E_MI_MODULE_ID_VDISP`, device, input, 0), or fill it with
   `MI_SYS_ChnInputPortGetBuf`. Take the picture from output port (device, channel 0, port 0).
5. `MI_VDISP_StartDev`. Inputs can be switched off and on while it runs.

Things to know:

- x and the width of an input are even, with `YUV420SP` y and the height too. Inputs 0 to 15 do not overlap.
- The size of the picture an input sends is the size of its place: nothing is scaled.
- `MI_SYS_ChnInputPortGetBuf` fails at once with "no buffer", whatever waiting time is given, while no output picture
  waits for that input. Try again.
- `MI_VDISP_GetOutputPortAttr` returns 0 as the rate. A rate of 0 means 30.
- `MI_VDISP_CloseDevice` wants the device stopped, all inputs switched off and unbound.

## How it was checked

**Machine code.** Built with SigmaStar's compiler (GCC 8.2.1), before the fixes below: 98 of 126 functions are the same
instructions as in SigmaStar's module of 2022. Three that nothing uses are left out. The other 25 differ in registers,
in the order of blocks or in the offsets of structures of `mi_sys`, which are those of 2020-03 here; they were compared
by reading, not in a function emulator. The source of infinity6e's module was the start.

**Running**, in an emulated SSR621Q, SigmaStar's module and then this one. Six offsets of structures were changed in
SigmaStar's module so that it runs on this `mi_sys`.

- 1, 4 and 9 inputs, 320x240 to 1920x1080, both formats, inputs of different sizes down to 2x2, one picture after the
  other: all output pictures are the same.
- 44 calls with good and bad arguments and in a wrong order: the same results.
- Pictures over the others; 4 and 9 threads that send at once, an input that stops sending, inputs switched off and on
  while they send, stop and start: in no output picture was an input torn or in the place of another, with both modules.
  How many pictures come in a second depends on the computer that emulates, so it was not compared. On a busy one both
  sometimes gave none for a second.
- Input 0 bound to `mi_divp`.
- Unload and load again.

Nothing was tried on a real recorder, and the speed was not measured.

## SigmaStar's bugs

"QEMU": seen with SigmaStar's module and gone with this one. "read": found and fixed by reading.

### Fixed

| Where | Problem in SigmaStar's module | Now | Evidence |
|---|---|---|---|
| last close of the device | nothing is closed when a program is killed: the next one cannot initialise the module or open the device, and `rmmod` then crashes the kernel | the devices are closed, `mi_sys` takes back the pictures that the program held and undoes its binds | QEMU; the kill with held pictures and with a bound input only with this module |
| unloading | possible while a device is open | an open device keeps the module | read |
| `MI_VDISP_CloseDevice` | the description of the last output picture is lost at each close | freed | read |
| `MI_VDISP_CloseDevice` | waits for ever, with all locks, for an input picture that a program still holds | `mi_sys` takes it back; a picture that another module writes to is waited for, two seconds at most, then the call fails | QEMU, this module |
| `MI_VDISP_StopDev` | changes the state and the queue without the lock | with the lock | read |
| binding an input | after a failure one allocator too many is counted: `BUG` at the next close | counted right | read |
| picture for a program | `mm_populate` with `mmap_sem` held: a program that used `mlockall` hangs | not called, the pages are there | QEMU |
| picture for a program | the address of a picture that a killed program held is kept; a new program with the same `mm_struct` would get it | compared with the mapping; the rest is freed when the module is closed | read |
| kernel address of a picture | not cleared in a new one, so an old address can come back | cleared | read |
| input buffer that is not a picture | unlocks a mutex that is not locked | refused before | read |
| picture over the others that has to wait | a few bytes are lost at each try | taken when there is room | read |
| `dump_out`, `dump_in` with a directory that cannot be written | kernel crash | an error | QEMU |
| `dump_out` | the height is stored as the width, lines overlap with `YUYV`: no usable picture in the file | the same picture as at the output port | QEMU |
| `dump_in` | the file stays empty; the number of the input is not checked | the pictures of the input | QEMU |
| both dumps | one kernel mapping lost with every picture, always device 0, stop and start without new settings writes to a closed file | fixed | read |

To save pictures: `echo dump_out 0 0 /tmp 1 > /proc/mi_modules/mi_vdisp/mi_vdisp0` (device, port, directory, 1 to begin,
0 to end), and `dump_in` with the number of the input. The files hold one picture after the other, without gaps
between the lines.

### Kept

- A rate that was set is not returned, see above.
- `MI_SYS_ChnInputPortGetBuf` does not wait, see above: `mi_sys` asks the module once.
- A picture over the others goes onto every output picture until the next one comes; the module holds it that long.
